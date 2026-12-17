#include "web.h"

#include <ArduinoJson.h>
#include <LittleFS.h>
#include <WebServer.h>
#include <WiFi.h>

#include "board_pins.h"
#include "camera.h"
#include "catalog.h"
#include "config.h"
#include "display.h"
#include "engine.h"
#include "generated/web_index.h"
#include "ha.h"
#include "net.h"
#include "ota.h"
#include "power.h"
#include "store.h"

namespace web {

namespace {

WebServer server(80);
bool s_upload_ok = false;
String s_upload_error;

bool authorized() {
  power::touch();
  if (g_config.admin_password.isEmpty()) return true;
  if (server.authenticate("admin", g_config.admin_password.c_str())) return true;
  server.requestAuthentication(BASIC_AUTH, "reef-colorimeter");
  return false;
}

void send_json(int code, const JsonDocument &doc) {
  String body;
  serializeJson(doc, body);
  server.sendHeader("Cache-Control", "no-store");
  server.send(code, "application/json", body);
}

void send_error(int code, const String &message) {
  JsonDocument doc;
  doc["error"] = message;
  send_json(code, doc);
}

void send_ok(JsonDocument &doc, bool ok, const String &error) {
  if (!ok) {
    doc["error"] = error;
    send_json(422, doc);
  } else {
    send_json(200, doc);
  }
}

bool body_json(JsonDocument &doc) {
  if (deserializeJson(doc, server.arg("plain")) != DeserializationError::Ok) {
    send_error(400, "invalid JSON body");
    return false;
  }
  return true;
}

void send_buffer(const uint8_t *data, size_t len, const char *type) {
  server.sendHeader("Cache-Control", "no-store");
  server.setContentLength(len);
  server.send(200, type, "");
  server.client().write(data, len);
}

void send_file(const String &path, const char *type) {
  File f = LittleFS.open(path, "r");
  if (!f) {
    send_error(404, "not found");
    return;
  }
  server.sendHeader("Cache-Control", "no-store");
  server.streamFile(f, type);
  f.close();
}

// Wraps a handler with the authentication check
template <class F>
std::function<void()> guarded(F f) {
  return [f]() {
    if (authorized()) f();
  };
}

bool s_measure_requested = false;

// ------------------------------------------------------------------ handlers

void handle_index() {
  if (!authorized()) return;
  server.sendHeader("Content-Encoding", "gzip");
  server.sendHeader("Cache-Control", "no-cache");
  server.send_P(200, "text/html", reinterpret_cast<const char *>(WEB_INDEX_GZ), WEB_INDEX_GZ_LEN);
}

void handle_captive() {
  // Phones probing for a captive portal land on the page
  if (net::portal_active()) {
    server.sendHeader("Location", String("http://") + WiFi.softAPIP().toString() + "/", true);
    server.send(302, "text/plain", "");
  } else {
    server.send(204, "text/plain", "");
  }
}

void handle_not_found() {
  if (net::portal_active() && server.hostHeader() != WiFi.softAPIP().toString()) {
    handle_captive();
    return;
  }
  send_error(404, "not found");
}

void handle_status() {
  JsonDocument doc;
  doc["device_name"] = g_config.device_name;
  doc["firmware"] = FW_VERSION;
  doc["board"] = BOARD_ID;
  doc["sensor"] = camera::sensor_name();
  doc["camera_ok"] = camera::ready();
  doc["uptime_s"] = millis() / 1000;
  doc["time"] = net::now();
  doc["busy"] = engine::busy();
  doc["light"] = camera::light_is_on();
  JsonObject n = doc["network"].to<JsonObject>();
  n["connected"] = net::connected();
  n["ip"] = net::ip();
  n["rssi"] = net::rssi();
  n["portal"] = net::portal_active();
  n["ap_name"] = net::ap_name();
  n["ssid"] = g_config.wifi_ssid;
  JsonObject m = doc["memory"].to<JsonObject>();
  m["heap_free"] = ESP.getFreeHeap();
  m["psram_free"] = ESP.getFreePsram();
  m["fs_used"] = store::fs_used();
  m["fs_total"] = store::fs_total();
  if (power::on_battery()) {
    doc["battery"]["volts"] = power::battery_volts();
    doc["battery"]["percent"] = power::battery_percent();
  }
  const Station &st = engine::station();
  JsonObject s = doc["station"].to<JsonObject>();
  s["valid"] = st.valid();
  s["exposure_set"] = st.exposure.set;
  s["patches"] = st.patches.size();
  JsonObject cat = doc["catalog"].to<JsonObject>();
  cat["version"] = catalog::version();
  cat["tests"] = catalog::tests().size();
  cat["last_sync"] = catalog::last_sync();
  JsonArray cal = doc["calibrated"].to<JsonArray>();
  for (const auto &id : store::calibrated_tests()) cal.add(id);
  JsonObject h = doc["home_assistant"].to<JsonObject>();
  h["configured"] = ha::configured();
  h["aquarium"] = g_config.ha_aquarium;
  ota::status(doc["ota"].to<JsonObject>());
  send_json(200, doc);
}

void handle_get_config() {
  JsonDocument doc;
  g_config.to_json(doc.to<JsonObject>());
  doc["defaults"]["board"] = BOARD_ID;
  send_json(200, doc);
}

void handle_post_config() {
  JsonDocument in;
  if (!body_json(in)) return;
  const String old_ssid = g_config.wifi_ssid, old_pass = g_config.wifi_password;
  const String old_camera = g_config.frame_size + g_config.jpeg_quality + g_config.vflip + g_config.hmirror;
  const String old_io = String(g_config.led_gpio) + g_config.button_gpio + g_config.display + g_config.i2c_sda +
                        g_config.i2c_scl + g_config.battery_gpio;
  g_config.from_json(in.as<JsonObjectConst>());
  g_config.save();
  JsonDocument doc;
  doc["saved"] = true;
  const String new_camera = g_config.frame_size + g_config.jpeg_quality + g_config.vflip + g_config.hmirror;
  const String new_io = String(g_config.led_gpio) + g_config.button_gpio + g_config.display + g_config.i2c_sda +
                        g_config.i2c_scl + g_config.battery_gpio;
  doc["restart_needed"] = old_camera != new_camera || old_io != new_io;
  const bool wifi_changed = old_ssid != g_config.wifi_ssid || old_pass != g_config.wifi_password;
  doc["wifi_changed"] = wifi_changed;
  send_json(200, doc);
  if (wifi_changed) {
    delay(200);
    net::reconnect();
  }
}

void handle_scan() {
  const int n = WiFi.scanNetworks();
  JsonDocument doc;
  JsonArray arr = doc.to<JsonArray>();
  for (int i = 0; i < n; ++i) {
    JsonObject o = arr.add<JsonObject>();
    o["ssid"] = WiFi.SSID(i);
    o["rssi"] = WiFi.RSSI(i);
    o["secure"] = WiFi.encryptionType(i) != WIFI_AUTH_OPEN;
  }
  WiFi.scanDelete();
  send_json(200, doc);
}

void handle_snapshot() {
  JsonDocument doc;
  String err;
  const bool ok = engine::snapshot(err);
  if (ok) {
    doc["width"] = engine::last_frame().width;
    doc["height"] = engine::last_frame().height;
    doc["locked"] = engine::station().exposure.set;
  }
  send_ok(doc, ok, err);
}

void handle_photo_last() {
  const Jpeg &j = engine::last_frame();
  if (!j.data) {
    send_error(404, "no picture yet");
    return;
  }
  send_buffer(j.data, j.len, "image/jpeg");
}

void handle_photo_card() { send_file(store::card_photo_path(server.arg("test")), "image/jpeg"); }
void handle_photo_plate() { send_file(store::plate_photo_path(server.arg("test")), "image/jpeg"); }

void handle_sample() {
  JsonDocument in;
  if (!body_json(in)) return;
  JsonDocument doc;
  String err;
  const bool ok = engine::sample(in["source"] | "last", in["rois"].as<JsonArrayConst>(), in["refine"] | false,
                                 doc["samples"].to<JsonArray>(), err);
  send_ok(doc, ok, err);
}

void handle_get_station() {
  JsonDocument doc;
  engine::station().to_json(doc.to<JsonObject>());
  doc["valid"] = engine::station().valid();
  send_json(200, doc);
}

void handle_post_station() {
  JsonDocument in;
  if (!body_json(in)) return;
  JsonDocument doc;
  String err;
  const bool ok = engine::save_station(in.as<JsonObjectConst>(), doc.to<JsonObject>(), err);
  send_ok(doc, ok, err);
}

void handle_expose() {
  JsonDocument in;
  if (!body_json(in)) return;
  JsonDocument doc;
  String err;
  const bool ok = engine::auto_expose(in["white"], doc.to<JsonObject>(), err);
  send_ok(doc, ok, err);
}

void handle_tests() {
  JsonDocument doc;
  JsonArray arr = doc["tests"].to<JsonArray>();
  for (const auto &t : catalog::tests()) {
    JsonObject o = arr.add<JsonObject>();
    t.to_json(o);
    Calibration c;
    if (store::load_calibration(t.id, c)) {
      JsonObject cal = o["calibration"].to<JsonObject>();
      cal["complete"] = c.complete;
      cal["created"] = c.created;
      cal["min_step"] = c.min_step;
      cal["scale_source"] = c.scale_source();
      cal["vial_points"] = c.vial_points.size();
    }
  }
  doc["catalog_version"] = catalog::version();
  send_json(200, doc);
}

void handle_get_calibration() {
  Calibration c;
  if (!store::load_calibration(server.arg("test"), c)) {
    send_error(404, "no calibration");
    return;
  }
  JsonDocument doc;
  c.to_json(doc.to<JsonObject>());
  doc["has_card_photo"] = LittleFS.exists(store::card_photo_path(c.test_id));
  send_json(200, doc);
}

void handle_delete_calibration() {
  JsonDocument doc;
  doc["deleted"] = store::delete_calibration(server.arg("test"));
  send_json(200, doc);
}

void handle_cal_card() {
  JsonDocument doc;
  String err;
  const bool ok = engine::cal_capture_card(server.arg("test"), doc.to<JsonObject>(), err);
  send_ok(doc, ok, err);
}

void handle_cal_swatches() {
  JsonDocument in;
  if (!body_json(in)) return;
  JsonDocument doc;
  String err;
  const bool ok = engine::cal_save_card(server.arg("test"), in.as<JsonObjectConst>(), doc.to<JsonObject>(), err);
  send_ok(doc, ok, err);
}

void handle_cal_plate() {
  JsonDocument doc;
  String err;
  const bool ok = engine::cal_capture_plate(server.arg("test"), doc.to<JsonObject>(), err);
  send_ok(doc, ok, err);
}

void handle_cal_vial_point() {
  if (!server.hasArg("value")) {
    send_error(400, "value missing");
    return;
  }
  JsonDocument doc;
  String err;
  const bool ok =
      engine::cal_add_vial_point(server.arg("test"), server.arg("value").toFloat(), doc.to<JsonObject>(), err);
  send_ok(doc, ok, err);
}

void handle_cal_clear_points() {
  JsonDocument doc;
  String err;
  const bool ok = engine::cal_clear_vial_points(server.arg("test"), err);
  send_ok(doc, ok, err);
}

void handle_measure() {
  JsonDocument doc;
  String err;
  const String test = server.hasArg("test") ? server.arg("test") : String("auto");
  const bool send = !server.hasArg("send") || server.arg("send") != "0";
  const bool ok = engine::measure(test, send, doc.to<JsonObject>(), err);
  send_ok(doc, ok, err);
}

void handle_results() {
  JsonDocument doc;
  store::results(doc["results"].to<JsonArray>());
  send_json(200, doc);
}

void handle_debug_list() {
  JsonDocument doc;
  store::debug_list(doc["entries"].to<JsonArray>());
  doc["keep"] = g_config.debug_keep;
  send_json(200, doc);
}

void handle_debug_trace() { send_file("/debug/" + String(server.arg("seq").toInt()) + ".json", "application/json"); }
void handle_debug_photo() { send_file("/debug/" + String(server.arg("seq").toInt()) + ".jpg", "image/jpeg"); }

void handle_debug_clear() {
  store::debug_clear();
  JsonDocument doc;
  doc["cleared"] = true;
  send_json(200, doc);
}

void handle_catalog_sync() {
  JsonDocument doc;
  String report;
  const bool ok = catalog::sync(report);
  doc["report"] = report;
  doc["version"] = catalog::version();
  send_ok(doc, ok, report);
}

void handle_ota_status() {
  JsonDocument doc;
  ota::status(doc.to<JsonObject>());
  send_json(200, doc);
}

void handle_ota_check() {
  JsonDocument doc;
  ota::Available a;
  String err;
  const bool ok = ota::check(a, err);
  if (ok) {
    doc["current"] = FW_VERSION;
    doc["available"] = a.version;
    doc["newer"] = a.newer;
    doc["notes"] = a.notes;
  }
  send_ok(doc, ok, err);
}

void handle_ota_install() {
  JsonDocument doc;
  ota::Available a;
  String err;
  if (!ota::check(a, err)) {
    send_ok(doc, false, err);
    return;
  }
  if (!a.newer && server.arg("force") != "1") {
    send_ok(doc, false, "already up to date (" + String(FW_VERSION) + ")");
    return;
  }
  // The answer goes first: the device restarts at the end of the download
  doc["installing"] = a.version;
  send_json(202, doc);
  delay(100);
  if (!ota::install(a, err)) log_e("OTA failed: %s", err.c_str());
}

void handle_upload_done() {
  if (!authorized()) return;
  JsonDocument doc;
  if (s_upload_ok) {
    doc["restarting"] = true;
    send_json(200, doc);
    delay(500);
    ESP.restart();
  } else {
    send_ok(doc, false, s_upload_error.length() ? s_upload_error : String("upload failed"));
  }
}

void handle_upload_chunk() {
  HTTPUpload &up = server.upload();
  if (up.status == UPLOAD_FILE_START) {
    s_upload_ok = false;
    s_upload_error = "";
    if (!g_config.admin_password.isEmpty() && !server.authenticate("admin", g_config.admin_password.c_str())) {
      s_upload_error = "not authorised";
      return;
    }
    s_upload_ok = ota::upload_begin(0, s_upload_error);
  } else if (up.status == UPLOAD_FILE_WRITE) {
    if (s_upload_ok && !ota::upload_write(up.buf, up.currentSize)) {
      s_upload_ok = false;
      s_upload_error = "write failed";
      ota::upload_abort();
    }
  } else if (up.status == UPLOAD_FILE_END) {
    if (s_upload_ok) s_upload_ok = ota::upload_end(s_upload_error);
  } else if (up.status == UPLOAD_FILE_ABORTED) {
    if (s_upload_ok) ota::upload_abort();
    s_upload_ok = false;
    s_upload_error = "upload aborted";
  }
}

void handle_ha_check() {
  JsonDocument doc;
  String message;
  const int code = ha::check(message);
  doc["http"] = code;
  doc["message"] = message;
  send_ok(doc, code == 200, message);
}

void handle_light() {
  if (server.arg("on") == "1") {
    camera::light_on(false);
    camera::light_off_later();
  }
  JsonDocument doc;
  doc["light"] = camera::light_is_on();
  send_json(200, doc);
}

void handle_restart() {
  JsonDocument doc;
  doc["restarting"] = true;
  send_json(200, doc);
  delay(300);
  ESP.restart();
}

}  // namespace

void request_measure() { s_measure_requested = true; }

void begin() {
  server.on("/", HTTP_GET, handle_index);
  for (const char *probe : {"/generate_204", "/gen_204", "/hotspot-detect.html", "/connecttest.txt", "/ncsi.txt", "/fwlink"}) {
    server.on(probe, HTTP_GET, handle_captive);
  }
  server.on("/api/status", HTTP_GET, guarded(handle_status));
  server.on("/api/config", HTTP_GET, guarded(handle_get_config));
  server.on("/api/config", HTTP_POST, guarded(handle_post_config));
  server.on("/api/wifi/scan", HTTP_GET, guarded(handle_scan));
  server.on("/api/snapshot", HTTP_POST, guarded(handle_snapshot));
  server.on("/api/photo/last", HTTP_GET, guarded(handle_photo_last));
  server.on("/api/photo/card", HTTP_GET, guarded(handle_photo_card));
  server.on("/api/photo/plate", HTTP_GET, guarded(handle_photo_plate));
  server.on("/api/sample", HTTP_POST, guarded(handle_sample));
  server.on("/api/station", HTTP_GET, guarded(handle_get_station));
  server.on("/api/station", HTTP_POST, guarded(handle_post_station));
  server.on("/api/station/expose", HTTP_POST, guarded(handle_expose));
  server.on("/api/tests", HTTP_GET, guarded(handle_tests));
  server.on("/api/calibration", HTTP_GET, guarded(handle_get_calibration));
  server.on("/api/calibration", HTTP_DELETE, guarded(handle_delete_calibration));
  server.on("/api/calibration/card", HTTP_POST, guarded(handle_cal_card));
  server.on("/api/calibration/swatches", HTTP_POST, guarded(handle_cal_swatches));
  server.on("/api/calibration/plate", HTTP_POST, guarded(handle_cal_plate));
  server.on("/api/calibration/vial_point", HTTP_POST, guarded(handle_cal_vial_point));
  server.on("/api/calibration/vial_points", HTTP_DELETE, guarded(handle_cal_clear_points));
  server.on("/api/measure", HTTP_POST, guarded(handle_measure));
  server.on("/api/results", HTTP_GET, guarded(handle_results));
  server.on("/api/debug", HTTP_GET, guarded(handle_debug_list));
  server.on("/api/debug", HTTP_DELETE, guarded(handle_debug_clear));
  server.on("/api/debug/trace", HTTP_GET, guarded(handle_debug_trace));
  server.on("/api/debug/photo", HTTP_GET, guarded(handle_debug_photo));
  server.on("/api/catalog/sync", HTTP_POST, guarded(handle_catalog_sync));
  server.on("/api/ota", HTTP_GET, guarded(handle_ota_status));
  server.on("/api/ota/check", HTTP_POST, guarded(handle_ota_check));
  server.on("/api/ota/install", HTTP_POST, guarded(handle_ota_install));
  server.on("/api/ota/upload", HTTP_POST, handle_upload_done, handle_upload_chunk);
  server.on("/api/ha/check", HTTP_POST, guarded(handle_ha_check));
  server.on("/api/light", HTTP_POST, guarded(handle_light));
  server.on("/api/restart", HTTP_POST, guarded(handle_restart));
  server.onNotFound(handle_not_found);
  const char *headers[] = {"Authorization"};
  server.collectHeaders(headers, 1);
  server.begin();
}

void loop() {
  server.handleClient();
  if (s_measure_requested && !engine::busy()) {
    s_measure_requested = false;
    JsonDocument doc;
    String err;
    if (!engine::measure("auto", true, doc.to<JsonObject>(), err)) {
      log_w("measure: %s", err.c_str());
      display::status(err);
    }
  }
}

}  // namespace web
