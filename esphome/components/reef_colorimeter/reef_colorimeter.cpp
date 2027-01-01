#include "reef_colorimeter.h"

#include <algorithm>
#include <cmath>
#include <cstring>

#include <esp_camera.h>
#include <esp_spiffs.h>
#include <esp_task_wdt.h>

#include "esphome/core/application.h"
#include "esphome/core/hal.h"
#include "esphome/core/log.h"
#include "esphome/core/macros.h"
#include "esphome/core/version.h"
#include "esphome/components/network/util.h"
#ifdef USE_WIFI
#include "esphome/components/wifi/wifi_component.h"
#endif

#ifdef USE_API
#include "esphome/components/api/api_server.h"
#ifdef USE_API_HOMEASSISTANT_SERVICES
#include "esphome/components/api/custom_api_device.h"
#include "esphome/components/api/homeassistant_service.h"
#endif
#endif

#ifdef USE_REEF_COLORIMETER_SD
#include <driver/sdmmc_host.h>
#include <driver/sdspi_host.h>
#include <driver/spi_common.h>
#include <esp_vfs_fat.h>
#include <sdmmc_cmd.h>
#endif

#include "rc_archive.h"
#include "rc_platform.h"

namespace esphome::reef_colorimeter {

static const char *const TAG = "reef_colorimeter";
static const char *const QUEUE_FILE = "queue.json";
// Values kept while Home Assistant cannot be reached
static const size_t QUEUE_MAX = 50;
// How long Home Assistant has to answer about a value, and to set a dose on a
// pump (reeftank itself gives the pump 30 s)
static const uint32_t REPORT_TIMEOUT_MS = 25000;
static const uint32_t APPLY_TIMEOUT_MS = 40000;

using colorcore::UiAction;
using colorcore::UiInput;
using colorcore::UiState;

// ===================================================================== setup

void ReefColorimeter::setup() {
  this->engine_lock_ = xSemaphoreCreateMutex();
  this->queue_lock_ = xSemaphoreCreateMutex();
  this->frame_lock_ = xSemaphoreCreateMutex();
  this->frame_ready_ = xSemaphoreCreateBinary();
  this->sync_done_ = xSemaphoreCreateBinary();
  this->http_done_ = xSemaphoreCreateBinary();

  esp_vfs_spiffs_conf_t conf = {};
  conf.base_path = "/storage";
  conf.partition_label = "storage";
  conf.max_files = 6;
  conf.format_if_mount_failed = false;
  this->storage_ok_ = esp_vfs_spiffs_register(&conf) == ESP_OK;
  if (!this->storage_ok_) {
    // First start (or a damaged partition): formatting erases the whole
    // partition, 2 MB take about 20 s, far longer than the task watchdog
    // (5 s) allows the loop task. It is taken off the watchdog meanwhile,
    // else the device restarts during the format, then formats again.
    ESP_LOGW(TAG, "Storage partition empty or damaged: formatting it (about 20 s, once)");
    const bool watched = esp_task_wdt_status(nullptr) == ESP_OK;
    if (watched)
      esp_task_wdt_delete(nullptr);
    conf.format_if_mount_failed = true;
    this->storage_ok_ = esp_vfs_spiffs_register(&conf) == ESP_OK;
    if (watched)
      esp_task_wdt_add(nullptr);
    if (this->storage_ok_)
      ESP_LOGI(TAG, "Storage partition formatted");
  }
  if (!this->storage_ok_) {
    ESP_LOGE(TAG, "Storage partition cannot be mounted");
    this->mark_failed();
    return;
  }

  // Files of an interrupted write
  for (const auto &n : rc::store::list_files("", "~"))
    rc::store::remove_file(n);

  // Memory card, when one is wired and present: photos of the calibrations
  // and last measurements of each test. Nothing depends on it.
  this->card_ok_ = this->mount_card_();

  this->settings_.aquarium = this->default_aquarium_;
  rc::store::load_settings(this->settings_);
  this->main_settings_ = this->settings_;
  this->catalog_.begin();
  this->engine_.begin();
  this->engine_.set_ready_tests([this]() { return this->ready_snapshot_; });
  this->engine_.set_on_result(
      [this](JsonObjectConst result, JsonObject sent) { this->on_engine_result_(result, sent); });

  // Values that were waiting for Home Assistant before the restart
  JsonDocument queue;
  if (rc::store::load_json(QUEUE_FILE, queue)) {
    for (JsonObjectConst o : queue.as<JsonArrayConst>()) {
      Queued q;
      q.parameter = o["parameter"] | "";
      q.value = o["value"] | 0.0f;
      q.time = o["time"] | 0u;
      if (!q.parameter.empty())
        this->queue_.push_back(q);
    }
  }

  this->timers_.set_reminder(this->settings_.reminder_s, this->settings_.reminder_count);
  this->ui_.set_timers(&this->timers_);
  this->ui_.set_menu(true);
  this->station_ok_ = this->engine_.station().valid();
  this->refresh_tests_();
  this->run_main_jobs_();

#ifdef USE_BINARY_SENSOR
  if (this->sled_ != nullptr) {
    if (this->sled_->has_state()) {
      this->sled_known_ = true;
      this->sled_closed_ = this->sled_->state;
    }
    this->sled_->add_on_state_callback([this](bool closed) { this->on_sled_(closed); });
  }
#endif

  this->camera_->add_listener(this);
  this->base_->init();
  this->base_->add_handler(this);

  xTaskCreate(&ReefColorimeter::worker_task_, "colorimeter", 16384, this, 1, &this->worker_);
  this->emit_state_();
}

void ReefColorimeter::dump_config() {
  size_t total = 0, used = 0;
  rc::platform::storage_info(used, total);
  ESP_LOGCONFIG(TAG,
                "Reef colorimeter %s:\n"
                "  Page: %u bytes (gzip)\n"
                "  Storage: %s, %u / %u bytes used\n"
                "  Catalog: %s, %u tests with a chart\n"
                "  Station: %s\n"
                "  Calibrated tests: %u\n"
                "  Memory card: %s\n"
                "  Sled switch: %s\n"
                "  Values waiting for Home Assistant: %u",
                this->version_.c_str(), static_cast<unsigned>(this->page_len_),
                this->storage_ok_ ? "mounted" : "FAILED", static_cast<unsigned>(used), static_cast<unsigned>(total),
                this->catalog_.version().c_str(), static_cast<unsigned>(this->catalog_.tests().size()),
                this->station_ok_ ? "set up" : "not set up",
                static_cast<unsigned>(std::count_if(this->tests_.begin(), this->tests_.end(),
                                                    [](const TestInfo &t) { return t.calibrated; })),
                this->card_mode_ == 0 ? "none" : (this->card_ok_ ? "mounted" : "not found"),
                this->sled_known_ ? (this->sled_closed_ ? "closed" : "open") : "none",
                static_cast<unsigned>(this->queue_.size()));
}

// ===================================================================== memory card, sled

bool ReefColorimeter::mount_card_() {
#ifdef USE_REEF_COLORIMETER_SD
  if (this->card_mode_ == 0)
    return false;
  esp_vfs_fat_sdmmc_mount_config_t mount = {};
  mount.format_if_mount_failed = false;
  mount.max_files = 4;
  mount.allocation_unit_size = 16 * 1024;
  sdmmc_card_t *card = nullptr;
  esp_err_t err;
  if (this->card_mode_ == 1) {
    sdmmc_host_t host = SDMMC_HOST_DEFAULT();
    host.flags = SDMMC_HOST_FLAG_1BIT;
    sdmmc_slot_config_t slot = SDMMC_SLOT_CONFIG_DEFAULT();
    slot.width = 1;
    slot.clk = static_cast<gpio_num_t>(this->card_pins_[0]);
    slot.cmd = static_cast<gpio_num_t>(this->card_pins_[1]);
    slot.d0 = static_cast<gpio_num_t>(this->card_pins_[2]);
    slot.flags |= SDMMC_SLOT_FLAG_INTERNAL_PULLUP;
    err = esp_vfs_fat_sdmmc_mount("/sdcard", &host, &slot, &mount, &card);
  } else {
    spi_bus_config_t bus = {};
    bus.sclk_io_num = this->card_pins_[0];
    bus.mosi_io_num = this->card_pins_[1];
    bus.miso_io_num = this->card_pins_[2];
    bus.quadwp_io_num = -1;
    bus.quadhd_io_num = -1;
    bus.max_transfer_sz = 4000;
    err = spi_bus_initialize(SPI3_HOST, &bus, SDSPI_DEFAULT_DMA);
    if (err == ESP_OK) {
      sdmmc_host_t host = SDSPI_HOST_DEFAULT();
      host.slot = SPI3_HOST;
      sdspi_device_config_t slot = SDSPI_DEVICE_CONFIG_DEFAULT();
      slot.gpio_cs = static_cast<gpio_num_t>(this->card_pins_[3]);
      slot.host_id = SPI3_HOST;
      err = esp_vfs_fat_sdspi_mount("/sdcard", &host, &slot, &mount, &card);
    }
  }
  if (err != ESP_OK) {
    ESP_LOGW(TAG, "No memory card (%s): calibrations and measurements are not archived", esp_err_to_name(err));
    return false;
  }
  rc::archive::set_root("/sdcard/reef-colorimeter");
  return true;
#else
  return false;
#endif
}

bool ReefColorimeter::card_info_(uint64_t &total, uint64_t &free_bytes) const {
#ifdef USE_REEF_COLORIMETER_SD
  return this->card_ok_ && esp_vfs_fat_info("/sdcard", &total, &free_bytes) == ESP_OK;
#else
  return false;
#endif
}

// The sled was closed or opened (main loop)
void ReefColorimeter::on_sled_(bool closed) {
  this->touch_();
  this->sled_known_ = true;
  this->sled_closed_ = closed;
  ++this->revision_;
  if (!closed || this->busy_.load() || this->ui_.state() == UiState::kMeasuring || this->ui_.state() == UiState::kChoose)
    return;
  // 0: never by itself, 1: when a vial was waiting for its reading, 2: each time
  const int mode = this->main_settings_.auto_measure;
  const std::vector<std::string> ready = this->timers_.ready();
  if (mode == 0 || (ready.empty() && mode != 2))
    return;
  if (ready.size() == 1) {
    this->measure(ready.front());
  } else if (ready.size() > 1) {
    this->measure("auto");  // the colour tells which of the waiting vials it is
  } else {
    this->measure("");
  }
}

// ===================================================================== tasks

void ReefColorimeter::worker_task_(void *arg) {
  auto *self = static_cast<ReefColorimeter *>(arg);
  while (true) {
    ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
    while (true) {
      Job job;
      xSemaphoreTake(self->queue_lock_, portMAX_DELAY);
      if (!self->worker_jobs_.empty()) {
        job = std::move(self->worker_jobs_.front());
        self->worker_jobs_.pop_front();
      }
      xSemaphoreGive(self->queue_lock_);
      if (!job)
        break;
      xSemaphoreTake(self->engine_lock_, portMAX_DELAY);
      job();
      xSemaphoreGive(self->engine_lock_);
    }
  }
}

void ReefColorimeter::post_(Job job) {
  // Called by an automation before setup(): nothing is there yet
  if (this->queue_lock_ == nullptr) {
    ESP_LOGW(TAG, "Not ready yet, request ignored");
    return;
  }
  xSemaphoreTake(this->queue_lock_, portMAX_DELAY);
  this->worker_jobs_.push_back(std::move(job));
  xSemaphoreGive(this->queue_lock_);
  if (this->worker_ != nullptr)
    xTaskNotifyGive(this->worker_);
}

void ReefColorimeter::defer_main_(Job job) {
  if (this->queue_lock_ == nullptr)
    return;
  xSemaphoreTake(this->queue_lock_, portMAX_DELAY);
  this->main_jobs_.push_back(std::move(job));
  xSemaphoreGive(this->queue_lock_);
  App.wake_loop_threadsafe();
}

void ReefColorimeter::sync_main_(Job job) {
  this->defer_main_([this, &job]() {
    job();
    xSemaphoreGive(this->sync_done_);
  });
  xSemaphoreTake(this->sync_done_, portMAX_DELAY);
}

void ReefColorimeter::run_main_jobs_() {
  std::vector<Job> jobs;
  xSemaphoreTake(this->queue_lock_, portMAX_DELAY);
  jobs.swap(this->main_jobs_);
  xSemaphoreGive(this->queue_lock_);
  for (auto &job : jobs)
    job();
}

// ===================================================================== main loop

void ReefColorimeter::loop() {
  this->run_main_jobs_();
  const uint32_t now = millis();

  // The light goes off some time after the last capture
  const uint32_t off_at = this->light_off_at_.load();
  if (off_at != 0 && static_cast<int32_t>(now - off_at) >= 0) {
    this->light_off_at_ = 0;
    if (!this->busy_.load())
      this->set_light_(false);
  }

  if (now - this->last_tick_ >= 250) {
    this->last_tick_ = now;
    const uint64_t now64 = rc::platform::millis64();
    this->tick_timers_(now64);
    const UiState before = this->ui_.state();
    this->ui_.tick(now64);
    if (this->ui_.state() != before)
      this->emit_state_();
    this->publish_timers_(now64, false);
    this->update_ui_info_();
  }

  if (now - this->last_sleep_check_ >= 1000) {
    this->last_sleep_check_ = now;
    this->check_sleep_();
  }

  if (now - this->last_flush_ >= 5000) {
    this->last_flush_ = now;
    this->flush_queue_();
  }
  this->advice_timeouts_(now);

  // Catalog: checked once a day when the network is there
  const int interval_h = this->main_settings_.catalog_interval_h;
  if (interval_h > 0 && now - this->last_catalog_check_ >= 60000 && !this->busy_.load()) {
    this->last_catalog_check_ = now;
    const uint32_t epoch = rc::platform::epoch();
    this->post_([this, epoch, interval_h]() {
      if (epoch == 0 || epoch - this->catalog_.last_sync() < static_cast<uint32_t>(interval_h) * 3600u)
        return;
      std::string report;
      this->catalog_.sync(this->settings_, report);
      ESP_LOGI(TAG, "%s", report.c_str());
      this->refresh_tests_();
    });
  }
}

const TestInfo *ReefColorimeter::test_(const std::string &id) const {
  for (const auto &t : this->tests_) {
    if (t.id == id)
      return &t;
  }
  return nullptr;
}

std::string ReefColorimeter::label_(const std::string &id) const {
  const TestInfo *t = this->test_(id);
  return t != nullptr ? t->label : id;
}

void ReefColorimeter::emit_(const Event &e) {
  for (auto &cb : this->listeners_)
    cb(e);
}

std::string ReefColorimeter::state_name() const {
  // Last state sent before the deep sleep: Home Assistant keeps it until the
  // device is back, and the status LED goes off (an RGB LED keeps its colour asleep)
  if (this->sleep_sent_)
    return "sleeping";
  switch (this->ui_.state()) {
    case UiState::kMeasuring:
      return "measuring";
    case UiState::kChoose:
      return "choose";
    case UiState::kConfirm:
      return "confirm";
    case UiState::kResult:
      return this->last_error_.empty() && this->has_result_ ? this->last_result_.status : "error";
    case UiState::kIdle:
    default:
      return this->timers_.ready().empty() ? "idle" : "ready";
  }
}

void ReefColorimeter::emit_state_() {
  ++this->revision_;
  const std::string state = this->state_name();
#ifdef USE_TEXT_SENSOR
  if (this->status_sensor_ != nullptr && (!this->status_sensor_->has_state() || this->status_sensor_->state != state))
    this->status_sensor_->publish_state(state);
#endif
  if (state == this->last_state_)
    return;
  this->last_state_ = state;
  Event e{Event::kState};
  e.text = state;
  this->emit_(e);
}

void ReefColorimeter::tick_timers_(uint64_t now) {
  const auto events = this->timers_.tick(now);
  if (events.empty())
    return;
  for (const auto &ev : events) {
    Event e{ev.kind == colorcore::TimerEvent::kFinished ? Event::kTimerFinished : Event::kTimerReminder};
    e.test = ev.test;
    e.label = this->label_(ev.test);
    const TestInfo *t = this->test_(ev.test);
    if (ev.kind == colorcore::TimerEvent::kFinished) {
      this->ui_.on_timer_finished(ev.test);
      ESP_LOGI(TAG, "Reaction finished: %s is ready to be read", e.label.c_str());
    }
    this->fire_ha_event_("esphome.reef_colorimeter_timer",
                         {{"event", ev.kind == colorcore::TimerEvent::kFinished ? "finished" : "reminder"},
                          {"test", ev.test},
                          {"label", e.label},
                          {"name", t != nullptr ? t->name : ev.test}});
    this->emit_(e);
  }
  this->touch_();
  this->emit_state_();
  this->publish_timers_(now, true);
}

void ReefColorimeter::publish_timers_(uint64_t now, bool force) {
#ifdef USE_TEXT_SENSOR
  if (this->timers_sensor_ == nullptr)
    return;
  // A countdown every 15 s is enough for a dashboard; the card counts by itself
  if (!force && millis() - this->last_timers_publish_ < 15000)
    return;
  this->last_timers_publish_ = millis();
  std::string text;
  for (const auto &id : this->timers_.ready())
    text += (text.empty() ? "" : ", ") + this->label_(id) + " ready";
  for (const auto &t : this->timers_.running())
    text += (text.empty() ? "" : ", ") + this->label_(t.test) + " " +
            colorcore::format_duration(this->timers_.remaining_s(t.test, now));
  if (!this->timers_sensor_->has_state() || this->timers_sensor_->state != text)
    this->timers_sensor_->publish_state(text);
#endif
}

uint32_t ReefColorimeter::idle_seconds() const { return (millis() - this->last_activity_ms_) / 1000; }

bool ReefColorimeter::can_sleep() const {
  // Not while a question is on the screen or an answer of Home Assistant is awaited
  return !this->busy_.load() && this->timers_.empty() && this->ui_.state() != UiState::kMeasuring &&
         this->ui_.state() != UiState::kChoose && this->ui_.state() != UiState::kConfirm &&
         this->report_call_ == 0 && this->apply_id_.empty();
}

uint32_t ReefColorimeter::sleep_after() const {
  const int s = this->main_settings_.sleep_after_s;
  return s >= 0 ? static_cast<uint32_t>(s) : this->sleep_after_default_s_;
}

// Once a second: the device goes to sleep after the idle time of the settings
void ReefColorimeter::check_sleep_() {
  const uint32_t after = this->sleep_after();
  if (!this->sleep_capable_ || this->sleep_sent_ || after == 0 || !this->can_sleep() ||
      this->ui_.state() == UiState::kMenu || this->idle_seconds() < after)
    return;
  this->power_off("idle");
}

void ReefColorimeter::power_off(const std::string &reason) {
  if (this->sleep_sent_)
    return;
  if (!this->sleep_capable_) {
    ESP_LOGW(TAG, "Power off asked (%s) but no on_sleep automation is set (package sleep.yaml)", reason.c_str());
    return;
  }
  this->sleep_sent_ = true;
  ESP_LOGI(TAG, "Going to sleep (%s)", reason.c_str());
  this->set_light_(false);
  // Shown until the screen goes off (the on_sleep automation waits a little)
  this->ui_.on_notice("SLEEP", "zzz", "press to wake", rc::platform::millis64());
  this->emit_state_();
  Event e{Event::kSleep};
  e.text = reason;
  this->emit_(e);
}

void ReefColorimeter::on_powerdown() {
#ifdef USE_SWITCH
  if (this->sleep_sent_ && this->power_hold_ != nullptr)
    this->power_hold_->turn_off();
#endif
}

void ReefColorimeter::on_shutdown() {
  if (!this->sleep_sent_)
    return;  // a restart: the camera is started again at once
  sensor_t *s = esp_camera_sensor_get();
  if (s == nullptr)
    return;
  int error = -1;
  switch (s->id.PID) {
    case OV2640_PID:
      error = s->set_reg(s, 0x109, 0x10, 0x10);  // sensor bank, COM2: standby
      break;
    case OV3660_PID:
    case OV5640_PID:
      error = s->set_reg(s, 0x3008, 0xFF, 0x42);  // SYSTEM_CTROL0: power down
      break;
    default:
      break;
  }
  // The reset made by esp_camera_init() at the next start wakes it up
  if (error < 0) {
    ESP_LOGW(TAG, "The camera (0x%04X) stays on during the sleep", s->id.PID);
  } else {
    ESP_LOGI(TAG, "Camera in standby");
  }
}

void ReefColorimeter::change_settings_(std::function<void(rc::Settings &)> fn) {
  // Before setup() the saved settings are not read yet: they would be overwritten
  if (this->queue_lock_ == nullptr)
    return;
  // At once for the main loop, then saved by the worker, which owns the settings
  fn(this->main_settings_);
  this->post_([this, fn]() {
    fn(this->settings_);
    if (!rc::store::save_settings(this->settings_))
      ESP_LOGW(TAG, "Settings cannot be written");
    this->refresh_tests_();
  });
}

void ReefColorimeter::set_test_shown(const std::string &test, bool shown) {
  this->touch_();
  this->change_settings_([test, shown](rc::Settings &s) {
    auto &h = s.hidden_tests;
    h.erase(std::remove(h.begin(), h.end(), test), h.end());
    if (!shown)
      h.push_back(test);
  });
}

void ReefColorimeter::set_sound(bool on) {
  this->touch_();
  this->change_settings_([on](rc::Settings &s) { s.sound = on; });
}

void ReefColorimeter::set_sleep_after_setting(int seconds) {
  this->touch_();
  this->change_settings_([seconds](rc::Settings &s) { s.sleep_after_s = std::max(seconds, -1); });
}

void ReefColorimeter::set_battery(float volts) {
  if (std::isnan(volts) || volts < 0.5f)
    return;
  const bool usb = this->on_usb();
  const int before = this->has_battery() ? this->battery_percent() : -1;
  this->battery_v_ = volts;
  if (usb != this->on_usb() || before != this->battery_percent())
    this->revision_++;
}

// What the menu shows besides the tests
void ReefColorimeter::update_ui_info_() {
  colorcore::UiInfo info;
  info.queued = this->queue_.size();
  info.sound = this->main_settings_.sound;
  info.can_power_off = this->sleep_capable_;
  info.sleep_after_s = static_cast<int>(this->sleep_after());
  info.ha = this->ha_connected_();
  info.version = this->version_;
  if (this->has_battery()) {
    info.usb = this->on_usb();
    info.battery = info.usb ? -1 : this->battery_percent();
    info.battery_v = this->battery_v_;
  }
  info.now = rc::platform::epoch();
  char ip[network::IP_ADDRESS_BUFFER_SIZE] = "";
  if (network::is_connected()) {
    for (auto &addr : network::get_ip_addresses()) {
      if (addr.is_set()) {
        addr.str_to(ip);
        break;
      }
    }
  }
  info.ip = ip;
#ifdef USE_WIFI
  if (wifi::global_wifi_component != nullptr) {
    char ssid[wifi::SSID_BUFFER_SIZE] = "";
    const char *name = wifi::global_wifi_component->wifi_ssid_to(ssid);
    if (name != nullptr && name[0] != '\0') {
      info.network = name;
    } else if (wifi::global_wifi_component->is_ap_active()) {
      info.network = "hotspot";
    }
  }
#endif
  this->ui_.set_info(info);
}

// ===================================================================== actions

void ReefColorimeter::measure(const std::string &test) {
  this->touch_();
  if (this->busy_.load() || this->ui_.state() == UiState::kMeasuring)
    return;
  if (this->sled_open_()) {
    this->after_measure_(false, false, {}, "the sled is open");
    return;
  }
  const std::string which = test.empty() ? this->ui_.selected() : test;
  this->ui_.on_measure_started();
  this->emit_state_();
  this->post_([this, which]() {
    JsonDocument doc;
    std::string error;
    this->do_measure_(which, doc.to<JsonObject>(), error);
  });
}

void ReefColorimeter::choose(const std::string &test) {
  this->touch_();
  this->post_([this, test]() {
    JsonDocument doc;
    std::string error;
    this->do_choose_(test, doc.to<JsonObject>(), error);
  });
}

void ReefColorimeter::discard() {
  this->touch_();
  this->candidates_.clear();
  this->ui_.on_choose({});
  this->emit_state_();
  this->post_([this]() { this->engine_.discard(); });
}

bool ReefColorimeter::select_test(const std::string &test) {
  this->touch_();
  const bool ok = this->ui_.select(test);
  this->emit_state_();
  return ok;
}

void ReefColorimeter::start_timer(const std::string &test, uint32_t seconds) {
  this->touch_();
  const std::string id = test.empty() ? this->ui_.selected() : test;
  const TestInfo *t = this->test_(id);
  if (t == nullptr) {
    ESP_LOGW(TAG, "Timer: unknown test '%s'", id.c_str());
    return;
  }
  const uint32_t duration = seconds > 0 ? seconds : t->wait_s;
  if (duration == 0) {
    Event e{Event::kError};
    e.text = "no reaction time known for " + t->label;
    this->emit_(e);
    this->ui_.on_message("no time for " + t->label, rc::platform::millis64());
    this->emit_state_();
    return;
  }
  const uint64_t now = rc::platform::millis64();
  this->timers_.start(id, duration, now);
  ESP_LOGI(TAG, "Reaction timer started: %s, %s", t->label.c_str(), colorcore::format_duration(duration).c_str());
  Event e{Event::kTimerStarted};
  e.test = id;
  e.label = t->label;
  e.seconds = duration;
  this->emit_(e);
  this->fire_ha_event_("esphome.reef_colorimeter_timer", {{"event", "started"},
                                                         {"test", id},
                                                         {"label", t->label},
                                                         {"name", t->name},
                                                         {"seconds", std::to_string(duration)}});
  this->emit_state_();
  this->publish_timers_(now, true);
}

void ReefColorimeter::cancel_timer(const std::string &test) {
  this->touch_();
  const std::string id = test.empty() ? this->ui_.selected() : test;
  if (this->timers_.cancel(id)) {
    this->emit_state_();
    this->publish_timers_(rc::platform::millis64(), true);
  }
}

void ReefColorimeter::input(const std::string &name) {
  if (name == "next") {
    this->input(UiInput::kNext);
  } else if (name == "previous") {
    this->input(UiInput::kPrevious);
  } else if (name == "down") {
    this->input(UiInput::kNext, true);
  } else if (name == "up") {
    this->input(UiInput::kPrevious, true);
  } else if (name == "ok") {
    this->input(UiInput::kOk);
  } else if (name == "timer") {
    this->input(UiInput::kTimer);
  } else if (name == "back") {
    this->input(UiInput::kBack);
  } else {
    ESP_LOGW(TAG, "Unknown input '%s'", name.c_str());
  }
}

void ReefColorimeter::input(UiInput in, bool stop) {
  this->touch_();
#ifdef USE_SWITCH
  // The press that switched the device on is still going on: not a command
  if (this->power_hold_ != nullptr && rc::platform::millis64() < 3000)
    return;
#endif
  const UiAction action = this->ui_.input(in, rc::platform::millis64(), stop);
  switch (action.kind) {
    case UiAction::kMeasure:
      this->measure(action.test);
      break;
    case UiAction::kStartTimer:
      this->start_timer(action.test, 0);
      break;
    case UiAction::kCancelTimer:
      this->cancel_timer(action.test);
      break;
    case UiAction::kChoose:
      this->choose(action.test);
      break;
    case UiAction::kDiscard:
      this->discard();
      break;
    case UiAction::kApplyDose:
      this->answer_dose(action.test, true);
      break;
    case UiAction::kDeclineDose:
      this->answer_dose(action.test, false);
      break;
    case UiAction::kSendQueue:
      this->send_queue();
      break;
    case UiAction::kSetShown:
      this->set_test_shown(action.test, action.value != 0);
      break;
    case UiAction::kSetSound:
      this->set_sound(action.value != 0);
      break;
    case UiAction::kSetSleep:
      this->set_sleep_after_setting(action.value);
      break;
    case UiAction::kRestart:
      ESP_LOGI(TAG, "Restart from the menu");
      this->set_light_(false);
      App.safe_reboot();
      break;
    case UiAction::kPowerOff:
      this->power_off("menu");
      break;
    case UiAction::kNone:
    default:
      break;
  }
  this->emit_state_();
}

void ReefColorimeter::send_queue() {
  this->last_flush_ = millis();
  this->flush_queue_();
}

// ===================================================================== measurement (worker)

bool ReefColorimeter::do_measure_(const std::string &test, JsonObject out, std::string &error) {
  bool open = false;
  this->sync_main_([this, &open]() { open = this->sled_open_(); });
  if (open) {
    error = "the sled is open";
    this->sync_main_([this, &error]() { this->after_measure_(false, false, {}, error); });
    return false;
  }
  this->busy_ = true;
  this->sync_main_([this]() {
    this->ready_snapshot_ = this->timers_.ready();
    this->candidates_.clear();
    this->last_error_.clear();
    if (this->ui_.state() != UiState::kMeasuring)
      this->ui_.on_measure_started();
    this->emit_state_();
  });
  const bool ok = this->engine_.measure(test, out, error);
  this->busy_ = false;

  const bool choose = ok && (out["choose"] | false);
  std::vector<Candidate> candidates;
  if (choose) {
    const JsonArrayConst list = out["candidates"];
    for (JsonObjectConst c : list) {
      if (!(c["possible"] | false))
        continue;
      const rc::TestDef *def = this->catalog_.find(c["test"] | "");
      Candidate cand;
      cand.test = c["test"] | "";
      cand.label = def != nullptr ? def->label : cand.test;
      cand.unit = c["unit"] | "";
      cand.value = strtof(c["value"].as<std::string>().c_str(), nullptr);
      candidates.push_back(cand);
    }
  }
  if (!ok)
    ESP_LOGW(TAG, "Measurement failed: %s", error.c_str());
  this->sync_main_([this, ok, choose, &candidates, &error]() {
    this->candidates_ = candidates;
    std::vector<std::string> ids;
    for (const auto &c : candidates)
      ids.push_back(c.test);
    this->after_measure_(ok, choose, ids, error);
  });
  return ok;
}

bool ReefColorimeter::do_choose_(const std::string &test, JsonObject out, std::string &error) {
  const bool ok = this->engine_.choose(test, out, error);
  this->sync_main_([this, ok, &error]() {
    if (ok) {
      this->candidates_.clear();
    } else {
      this->after_measure_(false, false, {}, error);
    }
  });
  return ok;
}

// Called by the engine with every final result: decides where the value goes
void ReefColorimeter::on_engine_result_(JsonObjectConst result, JsonObject sent) {
  ResultInfo r;
  r.test = result["test"] | "";
  r.label = result["label"] | "";
  r.name = result["name"] | "";
  r.parameter = result["parameter"] | "";
  r.unit = result["unit"] | "";
  r.status = result["status"] | "error";
  r.chosen_by = result["chosen_by"] | "";
  r.value = strtof(result["value"].as<std::string>().c_str(), nullptr);
  r.time = result["time"] | 0u;
  r.ms = result["uptime_ms"] | static_cast<uint64_t>(0);
  // Against the value this device kept before; Home Assistant's own history
  // replaces it when it answers
  const JsonObjectConst before = result["previous"];
  if (!before.isNull()) {
    r.trend = rc::local_trend(r.value, strtof(before["value"].as<std::string>().c_str(), nullptr),
                              before["time"] | 0u, rc::shown_decimals(r.value));
  }

  const bool allowed = r.status == "ok" || (r.status == "warning" && this->settings_.send_warnings);
  if (!this->settings_.auto_send) {
    r.note = "automatic sending is off";
  } else if (!allowed) {
    r.note = "status " + r.status;
  } else if (this->settings_.aquarium.empty()) {
    r.note = "no aquarium set";
  } else if (!this->ha_connected_()) {
    r.route = ResultInfo::kQueue;
    r.note = "Home Assistant not connected: kept for later";
  } else {
    r.route = ResultInfo::kSend;
  }
  sent["done"] = r.route == ResultInfo::kSend;
  sent["queued"] = r.route == ResultInfo::kQueue;
  if (!r.note.empty())
    sent["why"] = r.note;
  this->defer_main_([this, r]() { this->deliver_result_(r); });
}

// ===================================================================== results (main loop)

void ReefColorimeter::deliver_result_(const ResultInfo &r) {
  this->touch_();
  // The vial has been read: its timer is over
  this->timers_.cancel(r.test);
  this->last_result_ = r;
  this->has_result_ = true;
  this->last_error_.clear();
  this->candidates_.clear();
  // What Home Assistant said was about the value before
  this->advice_.clear();
  this->report_call_ = 0;

  const int decimals = rc::shown_decimals(r.value);
  const std::string value = rc::fixed(r.value, decimals);
  colorcore::UiResult shown;
  shown.label = r.label;
  shown.value = value;
  shown.unit = r.unit;
  shown.status = r.status;
  shown.note = r.route == ResultInfo::kSend ? "sent" : (r.route == ResultInfo::kQueue ? "queued" : "");
  if (r.trend.known)
    shown.trend = rc::format_delta(r.trend.delta, decimals) + " (" + rc::trimmed(r.trend.previous, decimals) + ")";
  this->ui_.on_result(shown, rc::platform::millis64());
  if (r.status != "error") {
    // Results > Last values; the menu gets the list again from refresh_tests_()
    for (auto &t : this->tests_) {
      if (t.id == r.test) {
        t.last = value + (r.unit.empty() ? "" : " " + r.unit);
        t.last_at = r.time;
      }
    }
    this->post_([this]() { this->refresh_tests_(); });
  }

  ESP_LOGI(TAG, "%s: %s %s (%s, found by %s)%s%s", r.label.c_str(), value.c_str(), r.unit.c_str(), r.status.c_str(),
           r.chosen_by.c_str(), r.note.empty() ? "" : " - ", r.note.c_str());
#ifdef USE_SENSOR
  if (this->value_sensor_ != nullptr && r.status != "error")
    this->value_sensor_->publish_state(r.value);
#endif
#ifdef USE_TEXT_SENSOR
  if (this->result_sensor_ != nullptr)
    this->result_sensor_->publish_state(r.label + " " + value + " " + r.unit + " (" + r.status + ")");
#endif

  Queued q;
  q.parameter = r.parameter;
  q.value = r.value;
  q.time = r.time;
  q.ms = r.ms;
  q.this_boot = true;
  // Recorded in reeftank, which answers with the trend and the doses proposed
  if (r.route == ResultInfo::kSend && !this->send_to_ha_(q, true)) {
    this->last_result_.route = ResultInfo::kQueue;
    this->queue_.push_back(q);
  } else if (r.route == ResultInfo::kQueue) {
    this->queue_.push_back(q);
  }
  if (this->last_result_.route == ResultInfo::kQueue) {
    if (this->queue_.size() > QUEUE_MAX)
      this->queue_.erase(this->queue_.begin());
    this->post_([this]() { this->save_queue_(); });
  }
#ifdef USE_SENSOR
  if (this->queue_sensor_ != nullptr)
    this->queue_sensor_->publish_state(this->queue_.size());
#endif

  // For any other destination: an event in Home Assistant and the on_result trigger
  this->fire_ha_event_("esphome.reef_colorimeter_measurement", {{"test", r.test},
                                                               {"parameter", r.parameter},
                                                               {"value", rc::fixed(r.value)},
                                                               {"unit", r.unit},
                                                               {"status", r.status},
                                                               {"time", std::to_string(r.time)}});
  Event e{Event::kResult};
  e.test = r.test;
  e.label = r.label;
  e.parameter = r.parameter;
  e.unit = r.unit;
  e.status = r.status;
  e.value = r.value;
  this->emit_(e);
  this->emit_state_();
  this->publish_timers_(rc::platform::millis64(), true);
}

void ReefColorimeter::after_measure_(bool ok, bool choose, const std::vector<std::string> &candidates,
                                     const std::string &error) {
  this->touch_();
  if (!ok) {
    this->last_error_ = error;
    this->ui_.on_message(error, rc::platform::millis64());
    Event e{Event::kError};
    e.text = error;
    this->emit_(e);
  } else if (choose) {
    this->ui_.on_choose(candidates);
    Event e{Event::kChoose};
    for (const auto &id : candidates)
      e.text += (e.text.empty() ? "" : " / ") + this->label_(id);
    ESP_LOGI(TAG, "The colour fits several tests: %s", e.text.c_str());
    this->emit_(e);
  }
  this->emit_state_();
}

// Tests of the catalog as the main loop needs them (worker)
void ReefColorimeter::refresh_tests_() {
  std::vector<TestInfo> tests;
  const std::vector<std::string> calibrated = rc::store::calibrated_tests();
  // Last value of each test, newest first in the file
  JsonDocument results;
  rc::store::results(results.to<JsonArray>());
  const auto &hidden = this->settings_.hidden_tests;
  for (const auto &def : this->catalog_.tests()) {
    TestInfo t;
    t.id = def.id;
    t.label = def.label;
    t.name = def.brand + " " + def.name;
    t.short_name = def.name;  // for the small screen
    t.brand = def.brand;
    t.parameter = def.parameter;
    t.unit = def.unit;
    const auto it = this->settings_.wait_s.find(def.id);
    t.wait_s = it != this->settings_.wait_s.end() ? it->second : def.reaction_s;
    t.calibrated = std::find(calibrated.begin(), calibrated.end(), def.id) != calibrated.end();
    t.shown = std::find(hidden.begin(), hidden.end(), def.id) == hidden.end();
    if (t.calibrated) {
      rc::Calibration cal;
      if (rc::store::load_calibration(def.id, cal))
        t.calibrated_at = cal.created;
    }
    for (JsonObjectConst r : results.as<JsonArrayConst>()) {
      const std::string status = r["status"] | "";
      if ((r["test"] | "") != def.id || (status != "ok" && status != "warning"))
        continue;
      // A number, or a number as text once read back from the file
      const float v = r["value"].is<const char *>() ? strtof(r["value"].as<const char *>(), nullptr)
                                                    : r["value"].as<float>();
      t.last = rc::trimmed(v, rc::shown_decimals(v)) + (t.unit.empty() ? "" : " " + t.unit);
      t.last_at = r["time"] | 0u;
      break;
    }
    tests.push_back(t);
  }
  const rc::Settings settings = this->settings_;
  const bool station_ok = this->engine_.station().valid();
  this->defer_main_([this, tests, settings, station_ok]() {
    this->tests_ = tests;
    this->main_settings_ = settings;
    this->station_ok_ = station_ok;
    this->timers_.set_reminder(settings.reminder_s, settings.reminder_count);
    std::vector<colorcore::UiTest> ui;
    for (const auto &t : tests) {
      colorcore::UiTest u;
      u.id = t.id;
      u.label = t.label;
      u.name = t.short_name;
      u.wait_s = t.wait_s;
      u.brand = t.brand;
      u.calibrated = t.calibrated;
      u.shown = t.shown;
      u.calibrated_at = t.calibrated_at;
      u.last = t.last;
      u.last_at = t.last_at;
      ui.push_back(u);
    }
    this->ui_.set_tests(ui);
    this->update_ui_info_();
    this->emit_state_();
  });
}

// ===================================================================== Home Assistant

bool ReefColorimeter::ha_connected_() const {
#ifdef USE_API
  return api::global_api_server != nullptr && api::global_api_server->is_connected();
#else
  return false;
#endif
}

void ReefColorimeter::fire_ha_event_(const char *name, const std::vector<std::pair<std::string, std::string>> &data) {
#if defined(USE_API) && defined(USE_API_HOMEASSISTANT_SERVICES)
  if (!this->ha_connected_())
    return;
  std::map<std::string, std::string> fields(data.begin(), data.end());
  fields["device"] = App.get_name();
  api::CustomAPIDevice dev;
  dev.fire_homeassistant_event(name, fields);
#endif
}

// An action of Home Assistant, with its answer when one is asked for
bool ReefColorimeter::call_ha_(const std::string &service, const std::map<std::string, std::string> &data,
                               HaAnswer answer, uint32_t *call_id) {
  if (call_id != nullptr)
    *call_id = 0;
#if defined(USE_API) && defined(USE_API_HOMEASSISTANT_SERVICES)
  if (!this->ha_connected_())
    return false;
  api::HomeassistantActionRequest req;
  req.service = ProgmemStringRef(StringRef(service));
  req.data.init(data.size());
  for (const auto &it : data) {
    auto &kv = req.data.emplace_back();
    kv.key = ProgmemStringRef(StringRef(it.first));
    kv.value = ProgmemStringRef(StringRef(it.second));  // the map lives until the request is sent
  }
#ifdef USE_API_HOMEASSISTANT_ACTION_RESPONSES_JSON
  uint32_t id = 0;
  if (answer) {
    id = ++this->ha_call_id_;
    req.call_id = id;
    req.wants_response = true;
    if (call_id != nullptr)
      *call_id = id;
  }
  // Called from the main loop when Home Assistant answers; an answer that
  // never comes is given up by advice_timeouts_()
  auto on_answer = [answer, id](const api::ActionResponse &r) {
    answer(id, r.is_success(), r.get_error_message().str(), r.get_json());
  };
#endif
#if ESPHOME_VERSION_CODE >= VERSION_CODE(2026, 12, 0)
  // Since 2026.12 the callback is registered after sending, with whether the
  // action left: one that did not is answered as failed on the next loop
  const bool sent = api::global_api_server->send_homeassistant_action(req);
#ifdef USE_API_HOMEASSISTANT_ACTION_RESPONSES_JSON
  if (answer)
    api::global_api_server->register_action_response_callback(id, sent, std::move(on_answer));
#endif
  return sent;
#else
#ifdef USE_API_HOMEASSISTANT_ACTION_RESPONSES_JSON
  if (answer)
    api::global_api_server->register_action_response_callback(id, std::move(on_answer));
#endif
  api::global_api_server->send_homeassistant_action(req);
  return true;
#endif
#else
  return false;
#endif
}

// Records the value in the reeftank integration: the chemistry sensor of the
// aquarium is where every other integration (assisted dosing of redsea...)
// reads the last test
bool ReefColorimeter::send_to_ha_(const Queued &q, bool want_report) {
#if defined(USE_API) && defined(USE_API_HOMEASSISTANT_SERVICES)
  if (!this->ha_connected_() || this->main_settings_.aquarium.empty())
    return false;
  std::map<std::string, std::string> data;
  data["aquarium"] = this->main_settings_.aquarium;
  data["parameter"] = q.parameter;
  data["value"] = rc::fixed(q.value);
  uint32_t at = q.time;
  if (at == 0 && q.this_boot) {
    // Measured before the clock was known: the age of the measurement gives its date
    const uint32_t now = rc::platform::epoch();
    if (now != 0)
      at = now - static_cast<uint32_t>((rc::platform::millis64() - q.ms) / 1000);
  }
  if (at != 0) {
    const time_t t = at;
    struct tm tm {};
    gmtime_r(&t, &tm);
    char buf[32];
    strftime(buf, sizeof buf, "%Y-%m-%dT%H:%M:%S+00:00", &tm);
    data["at"] = buf;
  }
  HaAnswer answer;
  if (want_report) {
    answer = [this, q](uint32_t call, bool ok, const std::string &error, JsonObjectConst response) {
      this->on_report_(call, ok, error, response, q, true);
    };
  }
  uint32_t call = 0;
  if (!this->call_ha_("reeftank.water_test", data, answer, &call))
    return false;
  if (call != 0) {
    this->report_call_ = call;
    this->report_asked_ms_ = millis();
  }
  ESP_LOGI(TAG, "Sent to Home Assistant: %s = %s (%s)", q.parameter.c_str(), data["value"].c_str(),
           this->main_settings_.aquarium.c_str());
  return true;
#else
  return false;
#endif
}

// ===================================================================== trend and doses (main loop)

// Home Assistant answered about a value: its trend, the doses proposed.
// `resend`: the value itself was part of the call (reeftank.water_test).
void ReefColorimeter::on_report_(uint32_t call, bool ok, const std::string &error, JsonObjectConst response,
                                 const Queued &q, bool resend) {
  if (call != this->report_call_)
    return;  // a newer value took its place, or the answer came too late
  this->report_call_ = 0;
  if (!this->has_result_ || this->last_result_.parameter != q.parameter)
    return;
  if (!ok) {
    ESP_LOGW(TAG, "No answer from reeftank about %s: %s", q.parameter.c_str(), error.c_str());
    this->last_result_.ha_note = error;
    // A reeftank that cannot answer (older version) refused the whole call
    // and recorded nothing: the value goes again, the plain way. Recorded
    // twice at the same date, a value counts once.
    if (resend)
      this->send_to_ha_(q, false);
    ++this->revision_;
    return;
  }
  const JsonObjectConst report = response["response"];
  rc::Trend trend;
  if (!this->advice_.set_report(report, q.parameter, trend)) {
    ESP_LOGD(TAG, "reeftank recorded %s without telling more", q.parameter.c_str());
    ++this->revision_;
    return;
  }
  // The answer must be about this very value (a newer test may have been
  // typed in Home Assistant meanwhile)
  const float told = report["value"] | q.value;
  const float scale = std::max(std::fabs(q.value), 1.0f);
  if (std::fabs(told - q.value) > 0.002f * scale) {
    ESP_LOGI(TAG, "reeftank has a newer %s (%.3f): no dose shown for %.3f", q.parameter.c_str(), told, q.value);
    this->advice_.clear();
    ++this->revision_;
    return;
  }
  if (trend.known)
    this->last_result_.trend = trend;
  this->last_result_.ha_note.clear();
  for (const auto &a : this->advice_.items()) {
    ESP_LOGI(TAG, "%s: %s, dose %s -> %s %s", a.who().c_str(), a.status.c_str(), rc::trimmed(a.current, 2).c_str(),
             a.status == "suspect" ? "?" : rc::trimmed(a.proposed, 2).c_str(), a.unit.c_str());
    this->emit_dose_(a, a.status);
  }
  this->touch_();
  this->show_advice_();
  this->emit_state_();
}

void ReefColorimeter::refresh_advice() {
  if (!this->has_result_ || this->last_result_.status == "error" || this->main_settings_.aquarium.empty())
    return;
  Queued q;
  q.parameter = this->last_result_.parameter;
  q.value = this->last_result_.value;
  uint32_t call = 0;
  const bool sent = this->call_ha_(
      "reeftank.dose_advice", {{"aquarium", this->main_settings_.aquarium}, {"parameter", q.parameter}},
      [this, q](uint32_t id, bool ok, const std::string &error, JsonObjectConst response) {
        this->on_report_(id, ok, error, response, q, false);
      },
      &call);
  if (sent && call != 0) {
    this->report_call_ = call;
    this->report_asked_ms_ = millis();
  }
}

// What the screen says about the trend and the doses
void ReefColorimeter::show_advice_() {
  const int decimals = rc::shown_decimals(this->last_result_.value);
  const rc::Trend &trend = this->last_result_.trend;
  if (trend.known)
    this->ui_.on_trend(rc::format_delta(trend.delta, decimals) + " (" + rc::trimmed(trend.previous, decimals) + ")");
  std::vector<colorcore::UiDose> doses;
  for (const rc::DoseAdvice *a : this->advice_.open()) {
    doses.push_back({a->id, rc::screen_text(a->who()), rc::trimmed(a->current, 2), rc::trimmed(a->proposed, 2),
                     rc::screen_text(a->unit)});
  }
  std::string hint, short_hint;
  if (doses.size() == 1) {
    hint = "OK: dose " + doses[0].from + ">" + doses[0].to;
    short_hint = "OK:" + doses[0].from + ">" + doses[0].to;
  } else if (doses.size() > 1) {
    hint = "OK: " + std::to_string(doses.size()) + " doses";
    short_hint = hint;
  } else if (!this->advice_.empty()) {
    // Nothing to answer: what the pump made of the value
    const rc::DoseAdvice &a = this->advice_.items().front();
    if (a.status == "suspect") {
      hint = "suspect: test again";
      short_hint = "test again";
    } else if (a.status == "confirmed" || a.outcome == "confirmed") {
      hint = "dose " + rc::trimmed(a.current, 2) + " confirmed";
      short_hint = "dose ok";
    } else if (a.outcome == "applied") {
      hint = "dose " + rc::trimmed(a.proposed, 2) + " applied";
      short_hint = "dose set";
    } else if (a.outcome == "stale" || a.outcome == "failed" || a.outcome == "unknown") {
      hint = "dose not applied";
      short_hint = hint;
    }
  }
  this->ui_.on_doses(doses, hint, short_hint);
}

void ReefColorimeter::emit_dose_(const rc::DoseAdvice &a, const std::string &status) {
  Event e{Event::kDose};
  e.test = this->last_result_.test;
  e.label = this->last_result_.label;
  e.parameter = this->last_result_.parameter;
  e.text = a.who();
  e.status = status;
  e.unit = a.unit;
  e.from = a.current;
  e.value = a.status == "suspect" ? a.current : a.proposed;
  this->emit_(e);
}

void ReefColorimeter::answer_dose(const std::string &id, bool apply) {
  this->touch_();
  const rc::DoseAdvice *found = this->advice_.find(id);
  if (found == nullptr) {
    ESP_LOGW(TAG, "No such dose proposal: %s", id.c_str());
    return;
  }
  const rc::DoseAdvice a = *found;
  const bool screen_free = this->ui_.state() != UiState::kMeasuring && this->ui_.state() != UiState::kChoose;
  if (!apply) {
    if (this->advice_.decline(id)) {
      ESP_LOGI(TAG, "%s: dose %s declined, it stays pending in Home Assistant", a.who().c_str(),
               rc::trimmed(a.proposed, 2).c_str());
      this->emit_dose_(a, "declined");
    }
  } else if (!this->ha_connected_()) {
    // Nothing was decided: the question stays open
    ESP_LOGW(TAG, "Home Assistant is not connected: the dose cannot be applied");
    if (screen_free)
      this->ui_.on_message("no Home Assistant", rc::platform::millis64());
  } else if (this->advice_.begin_apply(id)) {
    uint32_t call = 0;
    const bool sent = this->call_ha_(
        "reeftank.dose_apply", {{"advice", id}},
        [this, id](uint32_t, bool ok, const std::string &error, JsonObjectConst response) {
          this->on_applied_(id, ok, error, response);
        },
        &call);
    if (!sent || call == 0) {
      this->advice_.apply_lost(id, "Home Assistant cannot answer");
      if (screen_free)
        this->ui_.on_message("dose not applied", rc::platform::millis64());
    } else {
      this->apply_id_ = id;
      this->apply_asked_ms_ = millis();
      ESP_LOGI(TAG, "%s: applying dose %s %s", a.who().c_str(), rc::trimmed(a.proposed, 2).c_str(), a.unit.c_str());
      if (screen_free)
        this->ui_.on_notice("DOSE", rc::trimmed(a.proposed, 2), "applying...", rc::platform::millis64());
    }
  }
  this->show_advice_();
  this->emit_state_();
}

// The answer of reeftank.dose_apply
void ReefColorimeter::on_applied_(const std::string &id, bool ok, const std::string &error,
                                  JsonObjectConst response) {
  if (this->apply_id_ == id)
    this->apply_id_.clear();
  this->advice_.applied(id, ok, error, response["response"]);
  const rc::DoseAdvice *found = this->advice_.find(id);
  if (found == nullptr)
    return;  // a newer value came meanwhile: the answer is about the past
  const rc::DoseAdvice a = *found;
  ESP_LOGI(TAG, "%s: dose %s %s%s%s", a.who().c_str(), rc::trimmed(a.proposed, 2).c_str(), a.outcome.c_str(),
           a.message.empty() ? "" : " - ", a.message.c_str());
  this->emit_dose_(a, a.outcome);
  this->touch_();
  if (this->ui_.state() != UiState::kMeasuring && this->ui_.state() != UiState::kChoose) {
    const uint64_t now = rc::platform::millis64();
    if (a.outcome == "applied") {
      this->ui_.on_notice("DOSE", rc::trimmed(a.proposed, 2), a.unit + " applied", now);
    } else if (a.outcome == "confirmed") {
      this->ui_.on_notice("DOSE", rc::trimmed(a.current, 2), "kept as it is", now);
    } else if (a.outcome == "stale") {
      this->ui_.on_message("outdated: test again", now);
    } else {
      this->ui_.on_message("dose not applied", now);
    }
  }
  this->show_advice_();
  this->emit_state_();
}

// Answers of Home Assistant that never came
void ReefColorimeter::advice_timeouts_(uint32_t now) {
  if (this->report_call_ != 0 && now - this->report_asked_ms_ >= REPORT_TIMEOUT_MS) {
    this->report_call_ = 0;
    if (this->has_result_)
      this->last_result_.ha_note = "no answer about the dose";
    ESP_LOGW(TAG, "Home Assistant did not answer about the last value");
    ++this->revision_;
  }
  if (!this->apply_id_.empty() && now - this->apply_asked_ms_ >= APPLY_TIMEOUT_MS) {
    const std::string id = this->apply_id_;
    this->apply_id_.clear();
    ESP_LOGW(TAG, "Home Assistant did not answer about the dose: check it on the pump");
    // Still about the last value (a newer one closes the matter on the screen)
    if (this->advice_.find(id) != nullptr) {
      this->advice_.apply_lost(id, "no answer from Home Assistant");
      if (this->ui_.state() != UiState::kMeasuring && this->ui_.state() != UiState::kChoose)
        this->ui_.on_message("dose: no answer", rc::platform::millis64());
      this->show_advice_();
      this->emit_state_();
    }
  }
}

void ReefColorimeter::flush_queue_() {
  if (this->queue_.empty() || !this->ha_connected_() || this->main_settings_.aquarium.empty())
    return;
  // A device that just woke up has no clock for a few seconds: wait for it,
  // so that the values keep their date
  if (rc::platform::epoch() == 0 && millis() < 60000)
    return;
  size_t sent = 0;
  for (const auto &q : this->queue_) {
    if (!this->send_to_ha_(q, false))
      break;
    ++sent;
  }
  if (sent == 0)
    return;
  this->queue_.erase(this->queue_.begin(), this->queue_.begin() + sent);
  ESP_LOGI(TAG, "%u waiting value(s) sent to Home Assistant", static_cast<unsigned>(sent));
  // The last result was among them: it is recorded now, and Home Assistant
  // can tell what it leads to
  if (this->queue_.empty() && this->has_result_ && this->last_result_.route == ResultInfo::kQueue) {
    this->last_result_.route = ResultInfo::kSend;
    this->last_result_.note.clear();
    this->refresh_advice();
  }
#ifdef USE_SENSOR
  if (this->queue_sensor_ != nullptr)
    this->queue_sensor_->publish_state(this->queue_.size());
#endif
  ++this->revision_;
  this->post_([this]() { this->save_queue_(); });
}

// Worker: the queue is copied on the main loop, then written
void ReefColorimeter::save_queue_() {
  std::vector<Queued> queue;
  this->sync_main_([this, &queue]() { queue = this->queue_; });
  JsonDocument doc;
  JsonArray arr = doc.to<JsonArray>();
  const uint32_t now = rc::platform::epoch();
  for (const auto &q : queue) {
    JsonObject o = arr.add<JsonObject>();
    o["parameter"] = q.parameter;
    o["value"] = q.value;
    uint32_t t = q.time;
    if (t == 0 && q.this_boot && now != 0)
      t = now - static_cast<uint32_t>((rc::platform::millis64() - q.ms) / 1000);
    o["time"] = t;
  }
  if (queue.empty()) {
    rc::store::remove_file(QUEUE_FILE);
  } else {
    rc::store::save_json(QUEUE_FILE, doc);
  }
}

// ===================================================================== state

void ReefColorimeter::state_to_json(JsonObject root, bool compact) {
  const uint64_t now = rc::platform::millis64();
  root["state"] = this->state_name();
  root["revision"] = this->revision_;
  root["version"] = this->version_;
  root["selected"] = this->ui_.selected();
  root["busy"] = this->busy_.load();
  root["station"] = this->station_ok_;
  root["ha"] = this->ha_connected_();
  root["aquarium"] = this->main_settings_.aquarium;
  root["queue"] = this->queue_.size();
  root["clock"] = rc::platform::epoch();
  if (this->sled_known_)
    root["sled"] = this->sled_closed_ ? "closed" : "open";
  if (this->has_battery()) {
    root["usb"] = this->on_usb();
    if (!this->on_usb())
      root["battery"] = this->battery_percent();
  }
  root["card"] = this->card_ok_;
  root["can_power_off"] = this->sleep_capable_;
  root["sleep_after_s"] = this->sleep_after();
  if (!this->last_error_.empty())
    root["error"] = this->last_error_;
  JsonArray tests = root["tests"].to<JsonArray>();
  for (const auto &t : this->tests_) {
    if (compact && !t.calibrated)
      continue;
    JsonObject o = tests.add<JsonObject>();
    o["id"] = t.id;
    o["label"] = t.label;
    o["name"] = t.name;
    o["unit"] = t.unit;
    o["wait_s"] = t.wait_s;
    o["calibrated"] = t.calibrated;
    o["brand"] = t.brand;
    o["shown"] = t.shown;
  }
  JsonArray timers = root["timers"].to<JsonArray>();
  for (const auto &t : this->timers_.all()) {
    JsonObject o = timers.add<JsonObject>();
    o["test"] = t.test;
    o["label"] = this->label_(t.test);
    o["duration_s"] = t.duration_s;
    o["remaining_s"] = this->timers_.remaining_s(t.test, now);
    o["ready"] = t.ready;
  }
  if (this->has_result_) {
    JsonObject r = root["result"].to<JsonObject>();
    r["test"] = this->last_result_.test;
    r["label"] = this->last_result_.label;
    r["name"] = this->last_result_.name;
    r["parameter"] = this->last_result_.parameter;
    r["value"] = serialized(rc::fixed(this->last_result_.value));
    r["unit"] = this->last_result_.unit;
    r["status"] = this->last_result_.status;
    r["chosen_by"] = this->last_result_.chosen_by;
    r["time"] = this->last_result_.time;
    r["age_s"] = static_cast<uint32_t>((now - this->last_result_.ms) / 1000);
    r["sent"] = this->last_result_.route == ResultInfo::kSend;
    r["queued"] = this->last_result_.route == ResultInfo::kQueue;
    if (!this->last_result_.note.empty())
      r["note"] = this->last_result_.note;
    if (!this->last_result_.ha_note.empty())
      r["ha_note"] = this->last_result_.ha_note;
    if (this->last_result_.trend.known)
      this->last_result_.trend.to_json(r["trend"].to<JsonObject>());
    // Home Assistant is being asked what the value leads to
    r["asking"] = this->report_call_ != 0;
  }
  // Doses the dosing pumps propose from the last result
  this->advice_.to_json(root["advice"].to<JsonArray>());
  JsonArray cands = root["candidates"].to<JsonArray>();
  for (const auto &c : this->candidates_) {
    JsonObject o = cands.add<JsonObject>();
    o["test"] = c.test;
    o["label"] = c.label;
    o["value"] = serialized(rc::fixed(c.value));
    o["unit"] = c.unit;
  }
  if (compact)
    return;
  const colorcore::UiScreen s = this->ui_.screen(now);
  JsonObject screen = root["screen"].to<JsonObject>();
  screen["header"] = s.header;
  screen["big"] = s.big;
  screen["line"] = s.line;
  screen["footer"] = s.footer;
  screen["side1"] = s.side1;
  screen["side2"] = s.side2;
  screen["alert"] = s.alert;
}

#ifdef USE_DISPLAY
namespace {

// Text cut to the width it has on the screen
std::string fit(display::BaseFont *font, std::string text, int max_width) {
  int width = 0, x_offset = 0, baseline = 0, height = 0;
  while (!text.empty()) {
    font->measure(text.c_str(), &width, &x_offset, &baseline, &height);
    if (width <= max_width)
      break;
    text.pop_back();
  }
  return text;
}

}  // namespace

int ReefColorimeter::draw_battery_(display::Display &it, int x, int y, Color color) {
  if (!this->has_battery())
    return 0;
  const int w = 14, h = 8, x0 = x - w - 2;
  const int pct = this->on_usb() ? 100 : this->battery_percent();
  // Nearly empty: the whole icon blinks
  if (pct <= 15 && (millis() / 500) % 2 == 0)
    return w + 2;
  it.rectangle(x0, y, w, h, color);
  it.filled_rectangle(x0 + w, y + 2, 2, h - 4, color);
  if (this->on_usb()) {
    // A lightning bolt
    it.line(x0 + 8, y + 1, x0 + 5, y + 4, color);
    it.line(x0 + 5, y + 4, x0 + 8, y + 4, color);
    it.line(x0 + 8, y + 4, x0 + 5, y + 7, color);
  } else {
    it.filled_rectangle(x0 + 2, y + 2, std::max(1, (w - 4) * pct / 100), h - 4, color);
  }
  return w + 2;
}

// A page of the menu: title, then the lines around the cursor, the one under
// the cursor in reverse video, values on the right
void ReefColorimeter::draw_menu_(display::Display &it, display::BaseFont *small, const colorcore::UiScreen &s) {
  const int w = it.get_width(), h = it.get_height();
  const int row_h = 12;
  int y0 = 0;
  if (h >= 48) {
    const int icon = this->draw_battery_(it, w, 1);
    const int right = icon > 0 ? w - icon - 4 : w;
    it.print(0, 0, small, fit(small, s.header, right - 28).c_str());
    it.print(right, 0, small, display::TextAlign::TOP_RIGHT, s.footer.c_str());
    it.horizontal_line(0, row_h - 1, w);
    y0 = row_h + 1;
  }
  const int rows = std::max(1, (h - y0) / row_h);
  const int n = static_cast<int>(s.menu.size());
  const int cursor = std::max(0, s.cursor);
  const int first = std::clamp(cursor - rows + 2, 0, std::max(0, n - rows));
  for (int r = 0; r < rows && first + r < n; ++r) {
    const colorcore::UiMenuLine &line = s.menu[first + r];
    const int y = y0 + r * row_h;
    const bool selected = first + r == cursor;
    const Color c = selected ? display::COLOR_OFF : display::COLOR_ON;
    if (selected)
      it.filled_rectangle(0, y, w, row_h);
    // The value takes what the text leaves (an IP address), at least half the width
    int vw = 0, xo = 0, bl = 0, vh = 0, tw = 0;
    small->measure(line.text.c_str(), &tw, &xo, &bl, &vh);
    std::string value = fit(small, line.value, std::max(w / 2, w - tw - 10));
    if (!value.empty()) {
      small->measure(value.c_str(), &vw, &xo, &bl, &vh);
      it.print(w - 2, y + 1, small, c, display::TextAlign::TOP_RIGHT, value.c_str());
    }
    // Lines that only inform are not indented like the ones that do something
    const int x = line.active ? 2 : 0;
    it.print(x, y + 1, small, c, fit(small, line.text, w - x - vw - 6).c_str());
  }
}

void ReefColorimeter::draw(display::Display &it, display::BaseFont *small, display::BaseFont *big) {
  this->drawn_revision_ = this->revision_;
  colorcore::UiScreen s = this->ui_.screen(rc::platform::millis64());
  if (!s.menu.empty()) {
    this->draw_menu_(it, small, s);
    return;
  }
  const int w = it.get_width(), h = it.get_height();
  s.big = fit(big, s.big, w);
  if (h >= 48) {
    // 128x64: header, large value, line, timers at the bottom
    const int icon = this->draw_battery_(it, w, 1);
    it.print(0, 0, small, fit(small, s.header, w - icon - 2).c_str());
    it.print(w / 2, 12, big, display::TextAlign::TOP_CENTER, s.big.c_str());
    it.print(w / 2, 40, small, display::TextAlign::TOP_CENTER, fit(small, s.line, w).c_str());
    s.footer = fit(small, s.footer, w - 2);
    if (!s.footer.empty()) {
      // A waiting vial blinks in reverse video
      const bool invert = s.alert && (millis() / 500) % 2 == 0;
      if (invert)
        it.filled_rectangle(0, h - 12, w, 12);
      it.print(w / 2, h - 11, small, invert ? display::COLOR_OFF : display::COLOR_ON, display::TextAlign::TOP_CENTER,
               s.footer.c_str());
    }
  } else {
    // 128x32: large value on the left, two short lines on the right
    it.print(0, 2, big, s.big.c_str());
    int bw = 0, xo = 0, bl = 0, bh = 0;
    big->measure(s.big.c_str(), &bw, &xo, &bl, &bh);
    const int x = std::min(bw + 6, w / 2 + 8);
    it.print(x, 2, small, fit(small, s.side1, w - x).c_str());
    const bool blink = s.alert && (millis() / 500) % 2 == 0;
    if (!blink)
      it.print(x, 18, small, fit(small, s.side2, w - x).c_str());
  }
}
#endif

// ===================================================================== camera and light

bool ReefColorimeter::ready() { return esp_camera_sensor_get() != nullptr; }

void ReefColorimeter::lock(const rc::Exposure &e) {
  sensor_t *s = esp_camera_sensor_get();
  if (s == nullptr)
    return;
  if (this->applied_any_ && !this->applied_auto_ && this->applied_.aec == e.aec && this->applied_.gain == e.gain)
    return;
  s->set_exposure_ctrl(s, 0);
  s->set_aec2(s, 0);
  s->set_gain_ctrl(s, 0);
  s->set_whitebal(s, 0);
  s->set_awb_gain(s, 0);
  s->set_aec_value(s, e.aec);
  s->set_agc_gain(s, e.gain);
  this->applied_ = e;
  this->applied_auto_ = false;
  this->applied_any_ = true;
  this->camera_changed_ = true;
}

void ReefColorimeter::auto_mode() {
  sensor_t *s = esp_camera_sensor_get();
  if (s == nullptr || (this->applied_any_ && this->applied_auto_))
    return;
  s->set_exposure_ctrl(s, 1);
  s->set_aec2(s, 1);
  s->set_gain_ctrl(s, 1);
  s->set_whitebal(s, 1);
  s->set_awb_gain(s, 1);
  this->applied_auto_ = true;
  this->applied_any_ = true;
  this->camera_changed_ = true;
}

void ReefColorimeter::set_light_(bool on) {
#ifdef USE_LIGHT
  if (this->light_ != nullptr) {
    auto call = on ? this->light_->turn_on() : this->light_->turn_off();
    if (on)
      call.set_brightness_if_supported(this->main_settings_.light_level);
    call.set_transition_length_if_supported(0);
    call.perform();
  }
#endif
  this->light_is_on_ = on;
}

void ReefColorimeter::light_on(bool wait_warmup) {
  bool was_on = false;
  this->sync_main_([this, &was_on]() {
    was_on = this->light_is_on_.load();
#ifdef USE_LIGHT
    // Switched on from Home Assistant: already warm, but maybe not at our level
    if (this->light_ != nullptr)
      was_on = was_on && this->light_->remote_values.is_on();
#endif
    this->light_off_at_ = 0;
    this->set_light_(true);
  });
  if (!was_on) {
    this->camera_changed_ = true;
    if (wait_warmup)
      rc::platform::sleep_ms(this->settings_.warmup_ms);
  }
}

void ReefColorimeter::light_off_later() {
  uint32_t at = millis() + static_cast<uint32_t>(this->settings_.hold_s) * 1000u;
  if (at == 0)
    at = 1;
  this->light_off_at_ = at;
}

void ReefColorimeter::on_camera_image(const std::shared_ptr<camera::CameraImage> &image) {
  if (!this->frame_wanted_.load())
    return;
  xSemaphoreTake(this->frame_lock_, portMAX_DELAY);
  const bool ok = this->frame_.assign(image->get_data_buffer(), image->get_data_length(), 0, 0);
  xSemaphoreGive(this->frame_lock_);
  if (!ok)
    return;
  this->frame_wanted_ = false;
  xSemaphoreGive(this->frame_ready_);
}

// Worker. Frames come from the main loop: one is asked, then waited for.
bool ReefColorimeter::capture(int frames, const rc::FrameCallback &per_frame, rc::Jpeg *last) {
  // The frame that was waiting in the driver is older than the request, and
  // the sensor needs a few frames to follow a change of exposure or of light
  const int discard = this->camera_changed_ ? 4 : 2;
  this->camera_changed_ = false;
  for (int i = 0; i < discard + frames; ++i) {
    xSemaphoreTake(this->frame_ready_, 0);
    this->frame_wanted_ = true;
    bool got = false;
    // Asked again while waiting: a request is served once
    for (int attempt = 0; attempt < 20 && !got; ++attempt) {
      this->camera_->request_image(camera::WEB_REQUESTER);
      got = xSemaphoreTake(this->frame_ready_, pdMS_TO_TICKS(250)) == pdTRUE;
    }
    if (!got) {
      this->frame_wanted_ = false;
      ESP_LOGW(TAG, "No picture from the camera");
      return false;
    }
    if (i < discard)
      continue;
    xSemaphoreTake(this->frame_lock_, portMAX_DELAY);
    bool ok = this->frame_.data != nullptr && this->frame_.width > 0;
    if (ok && per_frame)
      ok = rc::decode(this->frame_.data, this->frame_.len, this->settings_.swap_rb, per_frame);
    if (ok && last != nullptr && i == discard + frames - 1)
      ok = last->assign(this->frame_.data, this->frame_.len, this->frame_.width, this->frame_.height);
    xSemaphoreGive(this->frame_lock_);
    if (!ok) {
      ESP_LOGW(TAG, "Picture cannot be decoded");
      return false;
    }
  }
  return true;
}

}  // namespace esphome::reef_colorimeter
