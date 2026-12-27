// The page of the device and its JSON API, on the web server of ESPHome.
//
// The web server task has a small stack and must not do the work: every
// request is passed to the worker task, which answers with a JSON text.
// Photos are the exception: they are sent from here, under the engine lock.
#include <algorithm>
#include <atomic>
#include <cstring>

#include <esp_heap_caps.h>

#include "esphome/core/application.h"
#include "esphome/core/hal.h"
#include "esphome/core/log.h"
#include "esphome/components/network/util.h"
#ifdef USE_WIFI
#include "esphome/components/wifi/wifi_component.h"
#endif

#include "rc_archive.h"
#include "rc_platform.h"
#include "reef_colorimeter.h"
#include "relay.h"

namespace esphome::reef_colorimeter {

static const char *const TAG = "reef_colorimeter.web";

struct ReefColorimeter::HttpCall {
  bool post = false;
  std::string url;
  std::string test, value, seq, on;  // query parameters
  std::string body;
  int code = 200;
  std::string answer;
};

// A request of the page that came through Home Assistant, and its answer.
// Written by the worker until `done`, then only read by the main loop.
struct ReefColorimeter::RelayCall {
  RelayCall() = default;
  RelayCall(const RelayCall &) = delete;
  RelayCall &operator=(const RelayCall &) = delete;
  ~RelayCall() { rc::platform::big_free(this->photo); }
  std::string id, path, body;
  bool post = false;
  bool complete = false;
  int code = 200;
  const char *type = "application/json";
  std::string text;
  uint8_t *photo = nullptr;
  const uint8_t *data = nullptr;
  size_t size = 0;
  std::atomic<bool> done{false};
};

namespace {

// Bytes per answer: ESPHome cuts the JSON answer of an action at 5119 bytes
// (JsonBuilder::serialize), base64 and the other fields included
constexpr size_t RELAY_CHUNK = 3600;
static_assert(RELAY_CHUNK / 3 * 4 + 200 < 5119, "the answers of page_read would be cut");
constexpr size_t RELAY_CALLS = 4;
constexpr size_t MAX_BODY = 65536;

bool starts_with(const std::string &s, const char *prefix) { return s.compare(0, strlen(prefix), prefix) == 0; }

void fail(JsonDocument &doc, int &code, int status, const std::string &error) {
  doc.clear();
  doc["error"] = error;
  code = status;
}

}  // namespace

bool ReefColorimeter::canHandle(AsyncWebServerRequest *request) const {
  char buf[AsyncWebServerRequest::URL_BUF_SIZE];
  const StringRef url = request->url_to(buf);
  return url == "/" || strncmp(url.c_str(), "/api/", 5) == 0;
}

void ReefColorimeter::handleBody(AsyncWebServerRequest *request, uint8_t *data, size_t len, size_t index,
                                 size_t total) {
  if (index == 0) {
    this->body_.clear();
    this->body_.reserve(std::min<size_t>(total, 65536));
  }
  if (this->body_.size() + len <= 65536)
    this->body_.append(reinterpret_cast<const char *>(data), len);
}

void ReefColorimeter::handleRequest(AsyncWebServerRequest *request) {
#ifdef USE_WEBSERVER_AUTH
  if (!this->username_.empty() && !request->authenticate(this->username_.c_str(), this->password_.c_str())) {
    request->requestAuthentication();
    return;
  }
#endif
  char buf[AsyncWebServerRequest::URL_BUF_SIZE];
  const StringRef ref = request->url_to(buf);
  const std::string url(ref.c_str(), ref.size());
  // Somebody is using the page: a battery device stays awake
  this->last_activity_ms_ = millis();

  if (url == "/") {
    auto *response = request->beginResponse(200, "text/html", this->page_, this->page_len_);
    response->addHeader("Content-Encoding", "gzip");
    response->addHeader("Cache-Control", "no-cache");
    request->send(response);
    return;
  }

  auto param = [&](const char *name) {
    AsyncWebParameter *p = request->getParam(name);
    return p != nullptr ? p->value() : std::string();
  };

  // Photos: a file or the last frame, sent as they are
  if (starts_with(url, "/api/photo/")) {
    const std::string kind = url.substr(11), test = param("test");
    size_t len = 0;
    xSemaphoreTake(this->engine_lock_, portMAX_DELAY);
    uint8_t *data = this->read_photo_(kind, test, param("seq"), len);
    xSemaphoreGive(this->engine_lock_);
    if (data == nullptr) {
      request->send(404, "application/json", "{\"error\":\"no picture\"}");
      return;
    }
    auto *response = request->beginResponse(200, "image/jpeg", data, len);
    response->addHeader("Cache-Control", "no-store");
    request->send(response);
    rc::platform::big_free(data);
    return;
  }

  // The state comes from the main loop: it is answered even while the worker
  // is busy with a long measurement
  if (url == "/api/state") {
    std::string answer;
    this->defer_main_([this, &answer]() {
      JsonDocument state;
      this->state_to_json(state.to<JsonObject>());
      serializeJson(state, answer);
      xSemaphoreGive(this->http_done_);
    });
    xSemaphoreTake(this->http_done_, portMAX_DELAY);
    auto *response = request->beginResponse(200, "application/json", answer);
    response->addHeader("Cache-Control", "no-store");
    request->send(response);
    return;
  }

  auto call = std::make_shared<HttpCall>();
  call->post = request->method() == HTTP_POST;
  call->url = url;
  call->test = param("test");
  call->value = param("value");
  call->seq = param("seq");
  call->on = param("on");
  if (call->post)
    call->body.swap(this->body_);
  this->body_.clear();
  this->post_([this, call]() {
    this->handle_api_(*call);
    xSemaphoreGive(this->http_done_);
  });
  xSemaphoreTake(this->http_done_, portMAX_DELAY);
  auto *response = request->beginResponse(call->code, "application/json", call->answer);
  response->addHeader("Cache-Control", "no-store");
  request->send(response);
}

// Under the engine lock
uint8_t *ReefColorimeter::read_photo_(const std::string &kind, const std::string &test, const std::string &seq,
                                      size_t &len) {
  uint8_t *data = nullptr;
  len = 0;
  if (kind == "last") {
    const rc::Jpeg &last = this->engine_.last_frame();
    if (last.data != nullptr && (data = rc::platform::big_alloc(last.len)) != nullptr) {
      memcpy(data, last.data, last.len);
      len = last.len;
    }
  } else if (kind == "card" && rc::store::safe_id(test)) {
    data = rc::store::read_file(rc::store::card_photo(test), len);
  } else if (kind == "plate" && rc::store::safe_id(test)) {
    data = rc::store::read_file(rc::store::plate_photo(test), len);
  } else if (kind == "debug") {
    data = rc::store::read_file(rc::store::debug_photo(atoi(seq.c_str())), len);
  } else if (rc::archive::available() && rc::store::safe_id(test)) {
    // Memory card: a measurement, or the card and plate photos of a calibration
    const int n = atoi(seq.c_str());
    if (kind == "archive") {
      data = rc::store::read_at(rc::archive::measurement_photo(test, n), len);
    } else if (kind == "archive-card") {
      data = rc::store::read_at(rc::archive::calibration_file(test, n, "card.jpg"), len);
    } else if (kind == "archive-plate") {
      data = rc::store::read_at(rc::archive::calibration_file(test, n, "plate.jpg"), len);
    }
  }
  return data;
}

// ===================================================================== page relayed by Home Assistant

void ReefColorimeter::page_request(const std::string &id, const std::string &path, bool post, const std::string &body,
                                   bool last) {
  this->touch_();
  std::shared_ptr<RelayCall> r;
  for (auto &x : this->relays_) {
    if (x->id == id)
      r = x;
  }
  if (r == nullptr) {
    // The answers of the oldest requests are forgotten (a job still running keeps its own)
    while (this->relays_.size() >= RELAY_CALLS)
      this->relays_.pop_front();
    r = std::make_shared<RelayCall>();
    r->id = id;
    r->path = path;
    r->post = post;
    this->relays_.push_back(r);
  }
  // Already given to the worker: the same call sent twice
  if (r->complete)
    return;
  if (r->body.size() + body.size() <= MAX_BODY)
    r->body += body;
  if (!last)
    return;
  r->complete = true;
  // The page itself needs nothing from the worker, that may be busy
  if (path == "/") {
    this->run_relay_(*r);
    r->done = true;
    return;
  }
  this->post_([this, r]() {
    this->run_relay_(*r);
    r->done = true;
  });
}

// Worker, under the engine lock (but for "/")
void ReefColorimeter::run_relay_(RelayCall &r) {
  const colorcore::RelayPath path = colorcore::parse_path(r.path);
  if (path.url == "/") {
    r.type = "text/html";
    r.data = this->page_;  // gzipped
    r.size = this->page_len_;
    return;
  }
  if (starts_with(path.url, "/api/photo/")) {
    r.photo = this->read_photo_(path.url.substr(11), path.param("test"), path.param("seq"), r.size);
    if (r.photo != nullptr) {
      r.type = "image/jpeg";
      r.data = r.photo;
      return;
    }
    r.code = 404;
    r.text = "{\"error\":\"no picture\"}";
  } else {
    HttpCall call;
    call.post = r.post;
    call.url = path.url;
    call.test = path.param("test");
    call.value = path.param("value");
    call.seq = path.param("seq");
    call.on = path.param("on");
    call.body.swap(r.body);
    this->handle_api_(call);
    r.code = call.code;
    r.text.swap(call.answer);
  }
  r.data = reinterpret_cast<const uint8_t *>(r.text.data());
  r.size = r.text.size();
}

void ReefColorimeter::page_read(const std::string &id, int offset, JsonObject out) {
  this->touch_();
  for (const auto &r : this->relays_) {
    if (r->id != id)
      continue;
    const bool done = r->done.load();
    out["done"] = done;
    if (!done)
      return;
    const size_t at = std::min<size_t>(offset > 0 ? offset : 0, r->size);
    out["code"] = r->code;
    out["type"] = r->type;
    out["size"] = r->size;
    out["data"] = colorcore::base64(r->data + at, std::min(RELAY_CHUNK, r->size - at));
    return;
  }
  out["unknown"] = true;  // restarted since, or replaced by newer requests
}

// Settings changed from the page (worker)
bool ReefColorimeter::api_settings_(JsonObjectConst in, JsonObject out) {
  rc::store::settings_from_json(this->settings_, in);
  const bool ok = rc::store::save_settings(this->settings_);
  rc::store::settings_to_json(this->settings_, out);
  this->refresh_tests_();
  return ok;
}

void ReefColorimeter::api_status_(JsonObject doc) {
  JsonDocument state;
  this->sync_main_([this, &state]() {
    this->state_to_json(state.to<JsonObject>());
    JsonObject n = state["network"].to<JsonObject>();
    n["connected"] = network::is_connected();
    char ip[network::IP_ADDRESS_BUFFER_SIZE] = "";
    for (auto &addr : network::get_ip_addresses()) {
      if (addr.is_set()) {
        addr.str_to(ip);
        break;
      }
    }
    n["ip"] = ip;
#ifdef USE_WIFI
    n["rssi"] = wifi::global_wifi_component->wifi_rssi();
    n["portal"] = wifi::global_wifi_component->is_ap_active();
    char ssid[wifi::SSID_BUFFER_SIZE] = "";
    n["ssid"] = wifi::global_wifi_component->wifi_ssid_to(ssid);
#endif
  });
  doc.set(state.as<JsonObjectConst>());
  doc["device_name"] = App.get_friendly_name().empty() ? App.get_name().c_str() : App.get_friendly_name().c_str();
  doc["firmware"] = this->version_;
  sensor_t *s = esp_camera_sensor_get();
  camera_sensor_info_t *info = s != nullptr ? esp_camera_sensor_get_info(&s->id) : nullptr;
  doc["sensor"] = info != nullptr ? info->name : "no camera";
  doc["camera_ok"] = s != nullptr;
  doc["uptime_s"] = millis() / 1000;
  doc["time"] = rc::platform::epoch();
  doc["light"] = this->light_is_on_.load();
  JsonObject m = doc["memory"].to<JsonObject>();
  m["heap_free"] = heap_caps_get_free_size(MALLOC_CAP_INTERNAL);
  m["psram_free"] = heap_caps_get_free_size(MALLOC_CAP_SPIRAM);
  size_t used = 0, total = 0;
  rc::platform::storage_info(used, total);
  m["fs_used"] = used;
  m["fs_total"] = total;
  const rc::Station &st = this->engine_.station();
  JsonObject so = doc["station_info"].to<JsonObject>();
  so["valid"] = st.valid();
  so["exposure_set"] = st.exposure.set;
  so["patches"] = st.patches.size();
  JsonObject cat = doc["catalog"].to<JsonObject>();
  cat["version"] = this->catalog_.version();
  cat["tests"] = this->catalog_.tests().size();
  cat["last_sync"] = this->catalog_.last_sync();
  doc["pending_choice"] = this->engine_.pending();
  JsonObject card = doc["card_info"].to<JsonObject>();
  card["wired"] = this->card_mode_ != 0;
  card["present"] = this->card_ok_;
  uint64_t card_total = 0, card_free = 0;
  if (this->card_info_(card_total, card_free)) {
    card["total_mb"] = static_cast<uint32_t>(card_total / (1024 * 1024));
    card["free_mb"] = static_cast<uint32_t>(card_free / (1024 * 1024));
  }
}

// One request (worker, under the engine lock)
void ReefColorimeter::handle_api_(HttpCall &call) {
  JsonDocument in, doc;
  JsonObject out = doc.to<JsonObject>();
  std::string error;
  int &code = call.code;
  const std::string &url = call.url;
  const bool post = call.post;
  if (post && !call.body.empty() && deserializeJson(in, call.body) != DeserializationError::Ok) {
    fail(doc, code, 400, "the request is not JSON");
    serializeJson(doc, call.answer);
    return;
  }
  JsonObjectConst body = in.as<JsonObjectConst>();
  const std::string test = !call.test.empty() ? call.test : std::string(body["test"] | "");
  // An operation that failed answers 409 with the reason
  auto done = [&](bool ok) {
    if (!ok)
      fail(doc, code, 409, error.empty() ? "failed" : error);
  };
  auto camera_job = [&](const std::function<bool()> &fn) {
    this->busy_ = true;
    const bool ok = fn();
    this->busy_ = false;
    done(ok);
  };

  if (url == "/api/status") {
    this->api_status_(out);
  } else if (url == "/api/state") {
    this->sync_main_([this, out]() { this->state_to_json(out); });
  } else if (url == "/api/config") {
    if (post) {
      if (!this->api_settings_(body, out))
        fail(doc, code, 500, "cannot write the settings");
    } else {
      rc::store::settings_to_json(this->settings_, out);
    }
  } else if (url == "/api/time" && post) {
    // The phone gives the time to a device that has no network and no clock
    const uint32_t epoch = body["epoch"] | 0u;
    if (rc::platform::epoch() == 0 && epoch > 1600000000u) {
      const timeval tv = {static_cast<time_t>(epoch), 0};
      settimeofday(&tv, nullptr);
    }
    out["time"] = rc::platform::epoch();
  } else if (url == "/api/tests") {
    JsonArray arr = out["tests"].to<JsonArray>();
    for (const auto &t : this->catalog_.tests()) {
      JsonObject o = arr.add<JsonObject>();
      t.to_json(o);
      const auto it = this->settings_.wait_s.find(t.id);
      o["wait_s"] = it != this->settings_.wait_s.end() ? it->second : t.reaction_s;
      rc::Calibration c;
      if (rc::store::load_calibration(t.id, c)) {
        JsonObject cal = o["calibration"].to<JsonObject>();
        cal["complete"] = c.complete;
        cal["created"] = c.created;
        cal["min_step"] = c.min_step;
        cal["scale_source"] = c.scale_source();
        cal["vial_points"] = c.vial_points.size();
      }
    }
    out["catalog_version"] = this->catalog_.version();
  } else if (url == "/api/snapshot" && post) {
    camera_job([&]() { return this->engine_.snapshot(error); });
  } else if (url == "/api/sample" && post) {
    const std::string source = body["source"] | "last";
    done(this->engine_.sample(source, body["rois"], body["refine"] | false, out["samples"].to<JsonArray>(), error));
  } else if (url == "/api/station") {
    if (post) {
      done(this->engine_.save_station(body, out, error));
      this->refresh_tests_();
    } else {
      this->engine_.station().to_json(out);
    }
  } else if (url == "/api/station/expose" && post) {
    camera_job([&]() { return this->engine_.auto_expose(body["white"], out, error); });
    this->refresh_tests_();
  } else if (url == "/api/station/expose/clear" && post) {
    done(this->engine_.clear_exposure(error));
    this->refresh_tests_();
  } else if (url == "/api/calibration" && !post) {
    rc::Calibration c;
    if (!rc::store::load_calibration(test, c)) {
      out["none"] = true;  // not an error: the test has not been calibrated yet
    } else {
      c.to_json(out);
      size_t len = 0;
      uint8_t *photo = rc::store::read_file(rc::store::card_photo(test), len);
      out["has_card_photo"] = photo != nullptr;
      rc::platform::big_free(photo);
    }
  } else if (url == "/api/calibration/delete" && post) {
    rc::store::delete_calibration(test);
    this->refresh_tests_();
  } else if (url == "/api/calibration/card" && post) {
    camera_job([&]() { return this->engine_.cal_capture_card(test, out, error); });
  } else if (url == "/api/calibration/swatches" && post) {
    done(this->engine_.cal_save_card(test, body, out, error));
    this->refresh_tests_();
  } else if (url == "/api/calibration/plate" && post) {
    camera_job([&]() { return this->engine_.cal_capture_plate(test, out, error); });
    this->refresh_tests_();
  } else if (url == "/api/calibration/vial_point" && post) {
    const float value = !call.value.empty() ? strtof(call.value.c_str(), nullptr) : (body["value"] | 0.0f);
    camera_job([&]() { return this->engine_.cal_add_vial_point(test, value, out, error); });
  } else if (url == "/api/calibration/vial_points/clear" && post) {
    done(this->engine_.cal_clear_vial_points(test, error));
  } else if (url == "/api/measure" && post) {
    done(this->do_measure_(test.empty() ? "auto" : test, out, error));
  } else if (url == "/api/choose" && post) {
    done(this->do_choose_(test, out, error));
  } else if (url == "/api/discard" && post) {
    this->engine_.discard();
    this->sync_main_([this]() {
      this->candidates_.clear();
      this->ui_.on_choose({});
      this->emit_state_();
    });
  } else if (url == "/api/timer/start" && post) {
    const uint32_t seconds = body["seconds"] | 0u;
    this->sync_main_([this, &test, seconds]() { this->start_timer(test, seconds); });
    this->sync_main_([this, out]() { this->state_to_json(out); });
  } else if (url == "/api/timer/cancel" && post) {
    this->sync_main_([this, &test]() { this->cancel_timer(test); });
    this->sync_main_([this, out]() { this->state_to_json(out); });
  } else if (url == "/api/input" && post) {
    // The buttons of the device, from the page (to try a wiring or without buttons)
    const std::string name = body["input"] | "";
    this->sync_main_([this, &name]() { this->input(name); });
  } else if (url == "/api/select" && post) {
    this->sync_main_([this, &test]() { this->select_test(test); });
  } else if (url == "/api/advice" && post) {
    // Yes or no to a dose proposed from the last value
    const std::string id = body["id"] | "";
    const bool apply = body["apply"] | false;
    bool known = false;
    this->sync_main_([this, &id, apply, &known]() {
      known = this->advice_.find(id) != nullptr;
      if (known)
        this->answer_dose(id, apply);
    });
    if (known) {
      this->sync_main_([this, out]() { this->state_to_json(out); });
    } else {
      fail(doc, code, 409, "this proposal is no longer the current one");
    }
  } else if (url == "/api/advice/refresh" && post) {
    this->sync_main_([this, out]() {
      this->refresh_advice();
      this->state_to_json(out);
    });
  } else if (url == "/api/queue/send" && post) {
    this->sync_main_([this, out]() {
      this->send_queue();
      out["queue"] = this->queue_.size();
    });
  } else if (url == "/api/results") {
    rc::store::results(out["results"].to<JsonArray>());
  } else if (url == "/api/debug") {
    rc::store::debug_list(out["traces"].to<JsonArray>());
  } else if (url == "/api/debug/clear" && post) {
    rc::store::debug_clear();
  } else if (url == "/api/debug/trace") {
    if (!rc::store::load_json(rc::store::debug_trace(atoi(call.seq.c_str())), doc))
      fail(doc, code, 404, "no trace");
  } else if (url == "/api/archive") {
    // Memory card: tests that have something, or what is kept for one test
    out["available"] = rc::archive::available();
    if (test.empty()) {
      JsonArray tests = out["tests"].to<JsonArray>();
      for (const auto &id : rc::archive::tests())
        tests.add(id);
    } else {
      rc::archive::list_measurements(test, out["measurements"].to<JsonArray>());
      rc::archive::list_calibrations(test, out["calibrations"].to<JsonArray>());
    }
  } else if (url == "/api/archive/trace") {
    if (!rc::store::safe_id(test) ||
        !rc::store::load_json_at(rc::archive::measurement_trace(test, atoi(call.seq.c_str())), doc))
      fail(doc, code, 404, "no trace");
  } else if (url == "/api/catalog/sync" && post) {
    std::string report;
    const bool ok = this->catalog_.sync(this->settings_, report);
    out["ok"] = ok;
    out["report"] = report;
    this->refresh_tests_();
  } else if (url == "/api/light" && post) {
    const bool on = call.on == "1" || (body["on"] | false);
    if (on) {
      this->light_on(false);
      this->light_off_later();
    } else {
      this->sync_main_([this]() {
        this->light_off_at_ = 0;
        this->set_light_(false);
      });
    }
    out["light"] = on;
  } else if (url == "/api/restart" && post) {
    this->defer_main_([]() { App.safe_reboot(); });
  } else {
    fail(doc, code, 404, "unknown request");
  }
  if (code >= 400)
    ESP_LOGD(TAG, "%s %s -> %d %s", post ? "POST" : "GET", url.c_str(), code, doc["error"] | "");
  serializeJson(doc, call.answer);
  if (call.answer.empty() || call.answer == "null")
    call.answer = "{}";
}

}  // namespace esphome::reef_colorimeter
