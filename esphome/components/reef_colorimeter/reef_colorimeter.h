// Reef colorimeter: reads colorimetric water tests in a closed chamber.
//
// The component owns what ESPHome does not know about: the station, the
// calibrations, the measurement, the reaction timers, the logic of the
// buttons and of the small screen, its own web page (calibration needs to
// draw on a picture) and the results waiting for Home Assistant. Everything
// that is wired (camera, light, screen, buttons, buzzer, LED, battery) is
// plain ESPHome YAML that calls the actions and listens to the triggers of
// this component.
//
// A value recorded in Home Assistant (reeftank integration) comes back with
// its trend and the dose each dosing pump proposes from it: the device shows
// them and asks yes or no before the dose is set on the pump (rc_advice.h).
//
// Three tasks are involved:
//  - the main loop of ESPHome: entities, timers, buttons, screen, API;
//  - a worker task: every operation that takes pictures or touches the files
//    (they last seconds, the main loop must keep running);
//  - the web server task: only passes requests to the worker and waits.
#pragma once

#include <atomic>
#include <deque>
#include <functional>
#include <map>
#include <memory>
#include <string>
#include <vector>

#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>
#include <freertos/task.h>

#include "esphome/components/esp32_camera/esp32_camera.h"
#include "esphome/components/web_server_base/web_server_base.h"
#include "esphome/core/automation.h"
#include "esphome/core/component.h"
#include "esphome/core/defines.h"

#ifdef USE_SENSOR
#include "esphome/components/sensor/sensor.h"
#endif
#ifdef USE_TEXT_SENSOR
#include "esphome/components/text_sensor/text_sensor.h"
#endif
#ifdef USE_LIGHT
#include "esphome/components/light/light_state.h"
#endif
#ifdef USE_DISPLAY
#include "esphome/components/display/display.h"
#endif
#ifdef USE_BINARY_SENSOR
#include "esphome/components/binary_sensor/binary_sensor.h"
#endif
#ifdef USE_SWITCH
#include "esphome/components/switch/switch.h"
#endif

#include "rc_advice.h"
#include "rc_catalog.h"
#include "rc_engine.h"
#include "rc_json.h"
#include "rc_store.h"
#include "rc_types.h"
#include "timers.h"
#include "ui.h"

extern const uint8_t REEF_COLORIMETER_PAGE_GZ[] PROGMEM;

namespace esphome::reef_colorimeter {

// What happens, for the automations (buzzer, LED, voice, other destinations)
struct Event {
  enum Kind {
    kResult,         // test, label, parameter, value, unit, status
    kError,          // text
    kChoose,         // text: "NO2 / NO3"
    kTimerStarted,   // test, label, seconds
    kTimerFinished,  // test, label
    kTimerReminder,  // test, label
    kState,          // text: idle, measuring, choose, confirm, ready, ok, warning, error
    // A dosing pump about the last value: label (of the test), text (the pump:
    // "ReefDose 4 #1"), status (proposal, confirmed, suspect, then what
    // became of a proposal: applied, declined, stale, failed), from (current
    // dose), value (proposed dose), unit
    kDose,
    // The device goes to sleep: text is why ("menu", "idle", "action")
    kSleep,
  } kind;
  std::string test, label, parameter, unit, status, text;
  float value = 0;
  float from = 0;
  uint32_t seconds = 0;
};

// A test as the main loop knows it
struct TestInfo {
  std::string id, label, name, short_name, brand, parameter, unit;
  uint32_t wait_s = 0;
  bool calibrated = false;
  bool shown = true;           // in the user's list (Settings > My tests)
  uint32_t calibrated_at = 0;  // UNIX time
  std::string last;            // last value read, with its unit
  uint32_t last_at = 0;
};

// A final result, on its way to the entities and to Home Assistant
struct ResultInfo {
  std::string test, label, name, parameter, unit, status, chosen_by;
  float value = 0;
  uint32_t time = 0;   // UNIX time, 0 when the clock was unknown
  uint64_t ms = 0;     // uptime of the measurement
  enum Route { kNone, kSend, kQueue } route = kNone;
  std::string note;    // why it was not sent
  rc::Trend trend;     // against the value before (Home Assistant's history, else the device's)
  std::string ha_note; // what Home Assistant said instead of answering about the dose
};

// A value waiting for Home Assistant
struct Queued {
  std::string parameter;
  float value = 0;
  uint32_t time = 0;
  uint64_t ms = 0;  // uptime, only meaningful when measured since this boot
  bool this_boot = false;
};

class ReefColorimeter : public Component,
                        public AsyncWebHandler,
                        public camera::CameraListener,
                        public rc::CameraPort {
 public:
  ReefColorimeter(web_server_base::WebServerBase *base, esp32_camera::ESP32Camera *camera)
      : base_(base), camera_(camera), engine_(this, &catalog_, &settings_) {}

  // ----------------------------------------------------------- configuration
  void set_page(const uint8_t *data, size_t len) {
    this->page_ = data;
    this->page_len_ = len;
  }
  void set_auth(const std::string &username, const std::string &password) {
    this->username_ = username;
    this->password_ = password;
  }
  void set_default_aquarium(const std::string &aquarium) { this->default_aquarium_ = aquarium; }
  void set_version(const std::string &version) { this->version_ = version; }
#ifdef USE_LIGHT
  void set_light(light::LightState *light) { this->light_ = light; }
#endif
#ifdef USE_SENSOR
  void set_value_sensor(sensor::Sensor *s) { this->value_sensor_ = s; }
  void set_queue_sensor(sensor::Sensor *s) { this->queue_sensor_ = s; }
#endif
#ifdef USE_TEXT_SENSOR
  void set_status_sensor(text_sensor::TextSensor *s) { this->status_sensor_ = s; }
  void set_result_sensor(text_sensor::TextSensor *s) { this->result_sensor_ = s; }
  void set_timers_sensor(text_sensor::TextSensor *s) { this->timers_sensor_ = s; }
#endif
#ifdef USE_BINARY_SENSOR
  // On while the sled is closed
  void set_sled(binary_sensor::BinarySensor *sled) { this->sled_ = sled; }
#endif
  // Memory card: SD/MMC with one data line, or SPI
  void set_card_sdmmc(int clk, int cmd, int d0) {
    this->card_mode_ = 1;
    this->card_pins_[0] = clk;
    this->card_pins_[1] = cmd;
    this->card_pins_[2] = d0;
  }
  void set_card_spi(int clk, int mosi, int miso, int cs) {
    this->card_mode_ = 2;
    this->card_pins_[0] = clk;
    this->card_pins_[1] = mosi;
    this->card_pins_[2] = miso;
    this->card_pins_[3] = cs;
  }
  void add_on_event(std::function<void(const Event &)> &&cb) { this->listeners_.push_back(std::move(cb)); }
  // An on_sleep automation exists (deep sleep is wired): the menu offers
  // "Power off" and the device sleeps by itself after `seconds` idle
  void set_sleep_capable(bool on) { this->sleep_capable_ = on; }
  void set_sleep_after(uint32_t seconds) { this->sleep_after_default_s_ = seconds; }

  // ----------------------------------------------------------- Component
  void setup() override;
  void loop() override;
  // Last thing before the deep sleep: the camera has its own supply and no
  // power-down pin, it would go on drawing 20 to 100 mA
  void on_shutdown() override;
  // Everything is stopped and saved: with the package power-latch, the supply
  // is cut here. On USB it is not, and the deep sleep takes over.
  void on_powerdown() override;
#ifdef USE_SWITCH
  void set_power_hold(switch_::Switch *hold) { this->power_hold_ = hold; }
#endif
  void dump_config() override;
  float get_setup_priority() const override { return setup_priority::LATE; }

  // ----------------------------------------------------------- actions (main loop)
  // Measures `test`: a test id, "auto" (recognised by its colour) or "" for
  // the test selected with the buttons
  void measure(const std::string &test);
  // A button, whatever the wiring: next, previous, ok, timer, back
  void input(colorcore::UiInput in, bool stop = false);
  void input(const std::string &name);
  bool select_test(const std::string &test);
  // Starts the reaction timer of a test ("" = the selected one);
  // seconds = 0 takes the reaction time of the test
  void start_timer(const std::string &test, uint32_t seconds);
  void cancel_timer(const std::string &test);
  // The colour fits several tests: tells which one it is, or drops the measurement
  void choose(const std::string &test);
  void discard();
  // Sends now the values waiting for Home Assistant
  void send_queue();
  // Yes or no to a dose proposed from the last value (`id` as the state gives
  // it). Yes sets it on the pump through Home Assistant; no sends nothing,
  // the proposal stays pending there.
  void answer_dose(const std::string &id, bool apply);
  // Asks Home Assistant again what the last value leads to
  void refresh_advice();
  // Deep sleep now: the on_sleep automations run (reason: "menu", "idle", "action")
  void power_off(const std::string &reason);
  // Settings of the menu, kept with the other settings
  void set_test_shown(const std::string &test, bool shown);
  void set_sound(bool on);
  void set_sleep_after_setting(int seconds);
  // Idle seconds before sleeping, 0 = never
  uint32_t sleep_after() const;

  // ----------------------------------------------------------- state (main loop)
  // `compact`: for the answer of an action, that ESPHome cuts at 5 KB; without
  // the tests that are not calibrated nor the small screen
  void state_to_json(JsonObject root, bool compact = false);
  std::string state_name() const;
  // Voltage of the cell (package battery.yaml). Above 4.4 V it is not a cell but
  // the USB supply, which takes its place on the main board of pcb/.
  void set_battery(float volts);
  bool has_battery() const { return this->battery_v_ > 0; }
  bool on_usb() const { return this->battery_v_ > 4.4f; }
  int battery_percent() const { return colorcore::battery_percent(this->battery_v_); }
  bool is_busy() const { return this->busy_.load(); }
  // Nothing running and nothing waiting: a battery device may go to sleep
  bool can_sleep() const;
  uint32_t idle_seconds() const;
  // Sounds can be switched off from the page
  bool sound_enabled() const { return this->main_settings_.sound; }
#ifdef USE_DISPLAY
  // To call from the lambda of a display: draws the current screen
  void draw(display::Display &it, display::BaseFont *small, display::BaseFont *big);
  // Something changed since the last draw(): the screen follows the knob at
  // once instead of waiting for its next periodic update
  bool needs_redraw() const { return this->drawn_revision_ != this->revision_; }
#endif

  // ----------------------------------------------------------- page relayed by Home Assistant (main loop)
  // The Lovelace card shows the station and the calibration of the page
  // without reaching the device: each request of the page comes through an
  // action, the answer is fetched by pieces with another one (a photo is
  // larger than a message of the API). `id` is chosen by the caller; the body
  // may come in several calls, `last` tells when it is complete.
  void page_request(const std::string &id, const std::string &path, bool post, const std::string &body, bool last);
  void page_read(const std::string &id, int offset, JsonObject out);

  // ----------------------------------------------------------- web server
  bool canHandle(AsyncWebServerRequest *request) const override;
  void handleRequest(AsyncWebServerRequest *request) override;
  void handleBody(AsyncWebServerRequest *request, uint8_t *data, size_t len, size_t index, size_t total) override;
  bool isRequestHandlerTrivial() const override { return false; }

  // ----------------------------------------------------------- camera
  void on_camera_image(const std::shared_ptr<camera::CameraImage> &image) override;
  bool ready() override;
  void lock(const rc::Exposure &e) override;
  void auto_mode() override;
  void light_on(bool wait_warmup) override;
  void light_off_later() override;
  bool capture(int frames, const rc::FrameCallback &per_frame, rc::Jpeg *last) override;

 protected:
  using Job = std::function<void()>;
  struct HttpCall;
  struct RelayCall;

  // Tasks
  static void worker_task_(void *arg);
  void post_(Job job);         // any task -> worker
  void defer_main_(Job job);   // any task -> main loop
  void sync_main_(Job job);    // worker -> main loop, waits until done
  void run_main_jobs_();

  // Operations (worker)
  bool do_measure_(const std::string &test, JsonObject out, std::string &error);
  bool do_choose_(const std::string &test, JsonObject out, std::string &error);
  void on_engine_result_(JsonObjectConst result, JsonObject sent);
  void refresh_tests_();
  void save_queue_();
  void handle_api_(HttpCall &call);
  void run_relay_(RelayCall &r);
  // A photo asked by the page, allocated with big_alloc; nullptr = none
  uint8_t *read_photo_(const std::string &kind, const std::string &test, const std::string &seq, size_t &len);
  void api_status_(JsonObject out);
  bool api_settings_(JsonObjectConst in, JsonObject out);

  // Main loop
  void deliver_result_(const ResultInfo &r);
  void after_measure_(bool ok, bool choose, const std::vector<std::string> &candidates, const std::string &error);
  void emit_(const Event &e);
  void emit_state_();
  void tick_timers_(uint64_t now);
  void publish_timers_(uint64_t now, bool force);
  void flush_queue_();
  // `want_report`: ask reeftank for the trend and the doses in the same call
  bool send_to_ha_(const Queued &q, bool want_report);
  // An action of Home Assistant. With `answer`, its response is asked for and
  // passed on (call id, success, error, response); `call_id` receives the id
  // of the call, 0 when no answer can be expected.
  using HaAnswer = std::function<void(uint32_t, bool, const std::string &, JsonObjectConst)>;
  bool call_ha_(const std::string &service, const std::map<std::string, std::string> &data, HaAnswer answer,
                uint32_t *call_id);
  void on_report_(uint32_t call, bool ok, const std::string &error, JsonObjectConst response, const Queued &q,
                  bool resend);
  void on_applied_(const std::string &id, bool ok, const std::string &error, JsonObjectConst response);
  void show_advice_();
  void emit_dose_(const rc::DoseAdvice &a, const std::string &status);
  void advice_timeouts_(uint32_t now);
  void fire_ha_event_(const char *name, const std::vector<std::pair<std::string, std::string>> &data);
  bool ha_connected_() const;
  const TestInfo *test_(const std::string &id) const;
  std::string label_(const std::string &id) const;
  void set_light_(bool on);
  void update_ui_info_();
  // Changes the settings (worker), saves them and refreshes what depends on them
  void change_settings_(std::function<void(rc::Settings &)> fn);
  void check_sleep_();
#ifdef USE_DISPLAY
  // Level of the cell, its right edge at x; returns the width taken (0 = not measured)
  int draw_battery_(display::Display &it, int x, int y, Color color = display::COLOR_ON);
  void draw_menu_(display::Display &it, display::BaseFont *small, const colorcore::UiScreen &s);
#endif
  void touch_() { this->last_activity_ms_ = millis(); }
  bool mount_card_();
  bool card_info_(uint64_t &total, uint64_t &free_bytes) const;
  void on_sled_(bool closed);
  float battery_v_{0};
  bool sled_open_() const { return this->sled_known_ && !this->sled_closed_; }

  web_server_base::WebServerBase *base_;
  esp32_camera::ESP32Camera *camera_;
  const uint8_t *page_{nullptr};
  size_t page_len_{0};
  std::string username_, password_, default_aquarium_, version_;
#ifdef USE_LIGHT
  light::LightState *light_{nullptr};
#ifdef USE_SWITCH
  switch_::Switch *power_hold_{nullptr};
#endif
#endif
#ifdef USE_SENSOR
  sensor::Sensor *value_sensor_{nullptr};
  sensor::Sensor *queue_sensor_{nullptr};
#endif
#ifdef USE_TEXT_SENSOR
  text_sensor::TextSensor *status_sensor_{nullptr};
  text_sensor::TextSensor *result_sensor_{nullptr};
  text_sensor::TextSensor *timers_sensor_{nullptr};
#endif
#ifdef USE_BINARY_SENSOR
  binary_sensor::BinarySensor *sled_{nullptr};
#endif
  bool sled_known_{false};
  bool sled_closed_{false};
  int card_mode_{0};  // 0 none, 1 SD/MMC, 2 SPI
  int card_pins_[4]{-1, -1, -1, -1};
  bool card_ok_{false};
  std::vector<std::function<void(const Event &)>> listeners_;

  // Worker side: one operation at a time, under engine_lock_
  rc::Settings settings_;
  rc::Catalog catalog_;
  rc::Engine engine_;
  SemaphoreHandle_t engine_lock_{nullptr};
  bool storage_ok_{false};
  std::vector<std::string> ready_snapshot_;  // tests whose vial waits, as of the start of the measurement

  // Queues between tasks
  SemaphoreHandle_t queue_lock_{nullptr};
  std::deque<Job> worker_jobs_;
  std::vector<Job> main_jobs_;
  TaskHandle_t worker_{nullptr};
  SemaphoreHandle_t sync_done_{nullptr};
  SemaphoreHandle_t http_done_{nullptr};
  std::string body_;
  std::atomic<bool> busy_{false};

  // Camera frames: asked by the worker, delivered by the main loop
  SemaphoreHandle_t frame_lock_{nullptr};
  SemaphoreHandle_t frame_ready_{nullptr};
  std::atomic<bool> frame_wanted_{false};
  rc::Jpeg frame_;
  bool camera_changed_{true};     // exposure or light changed: the next frames are discarded
  rc::Exposure applied_;
  bool applied_auto_{false};
  bool applied_any_{false};
  std::atomic<bool> light_is_on_{false};
  std::atomic<uint32_t> light_off_at_{0};  // millis, 0 = no pending switch-off

  // Main loop state
  uint32_t drawn_revision_ = 0;
  std::deque<std::shared_ptr<RelayCall>> relays_;  // latest requests of a relayed page
  colorcore::TimerQueue timers_;
  colorcore::Ui ui_;
  std::vector<TestInfo> tests_;
  rc::Settings main_settings_;  // copy of the settings the main loop needs
  bool station_ok_{false};
  ResultInfo last_result_;
  bool has_result_{false};
  struct Candidate {
    std::string test, label, unit;
    float value;
  };
  std::vector<Candidate> candidates_;
  std::vector<Queued> queue_;
  // What Home Assistant answered about the last result
  rc::Advice advice_;
  uint32_t ha_call_id_{0x52430000};  // ids of the calls with an answer, apart from the ones of the YAML
  uint32_t report_call_{0};          // the call whose answer is awaited, 0 = none
  uint32_t report_asked_ms_{0};
  std::string apply_id_;             // the proposal being applied
  uint32_t apply_asked_ms_{0};
  std::string last_error_;
  std::string last_state_;
  uint32_t last_tick_{0};
  uint32_t last_flush_{0};
  uint32_t last_timers_publish_{0};
  uint32_t last_activity_ms_{0};
  uint32_t last_catalog_check_{0};
  uint32_t revision_{0};
  bool sleep_capable_{false};
  uint32_t sleep_after_default_s_{0};
  bool sleep_sent_{false};
  uint32_t last_sleep_check_{0};
};

}  // namespace esphome::reef_colorimeter
