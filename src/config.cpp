#include "config.h"

#include <LittleFS.h>
#include <Preferences.h>

#include "board_pins.h"

AppConfig g_config;

namespace {

const char *kPath = "/config.json";
const char *kNvsNamespace = "colorimeter";

template <class T>
void get(JsonObjectConst o, const char *key, T &target) {
  if (!o[key].isNull()) target = o[key].as<T>();
}

void get_string(JsonObjectConst o, const char *key, String &target) {
  if (o[key].is<const char *>()) target = o[key].as<const char *>();
}

void get_secret(JsonObjectConst o, const char *key, String &target) {
  if (!o[key].is<const char *>()) return;
  const String v = o[key].as<const char *>();
  // "" leaves the secret unchanged (the UI never receives it back), except
  // with an explicit "<key>_clear": true
  String clear_key = String(key) + "_clear";
  if (v.length() || o[clear_key.c_str()].as<bool>()) target = v;
}

}  // namespace

void AppConfig::load() {
  led_gpio = DEFAULT_LED_GPIO;
  button_gpio = DEFAULT_BUTTON_GPIO;
  battery_gpio = DEFAULT_BATTERY_GPIO;
  i2c_sda = DEFAULT_I2C_SDA;
  i2c_scl = DEFAULT_I2C_SCL;

  File f = LittleFS.open(kPath, "r");
  if (f) {
    JsonDocument doc;
    if (deserializeJson(doc, f) == DeserializationError::Ok) from_json(doc.as<JsonObjectConst>());
    f.close();
  }

  Preferences prefs;
  prefs.begin(kNvsNamespace, true);
  wifi_ssid = prefs.getString("wifi_ssid", "");
  wifi_password = prefs.getString("wifi_pass", "");
  ha_token = prefs.getString("ha_token", "");
  admin_password = prefs.getString("admin_pass", "");
  prefs.end();
}

void AppConfig::save() const {
  JsonDocument doc;
  to_json(doc.to<JsonObject>());
  // Never on the filesystem
  doc.remove("wifi");
  doc["ha"].remove("token_set");
  doc.remove("admin_password_set");
  File f = LittleFS.open(kPath, "w");
  if (f) {
    serializeJsonPretty(doc, f);
    f.close();
  }
  save_secrets();
}

void AppConfig::save_secrets() const {
  Preferences prefs;
  prefs.begin(kNvsNamespace, false);
  prefs.putString("wifi_ssid", wifi_ssid);
  prefs.putString("wifi_pass", wifi_password);
  prefs.putString("ha_token", ha_token);
  prefs.putString("admin_pass", admin_password);
  prefs.end();
}

void AppConfig::to_json(JsonObject o) const {
  o["device_name"] = device_name;
  JsonObject ha = o["ha"].to<JsonObject>();
  ha["url"] = ha_url;
  ha["aquarium"] = ha_aquarium;
  ha["auto_send"] = ha_auto_send;
  ha["send_warnings"] = ha_send_warnings;
  ha["insecure_tls"] = ha_insecure_tls;
  ha["token_set"] = ha_token.length() > 0;
  JsonObject ota = o["ota"].to<JsonObject>();
  ota["manifest_url"] = ota_manifest_url;
  ota["auto_check"] = ota_auto_check;
  ota["auto_install"] = ota_auto_install;
  ota["interval_h"] = ota_interval_h;
  JsonObject cat = o["catalog"].to<JsonObject>();
  cat["manifest_url"] = catalog_manifest_url;
  cat["download_base"] = catalog_download_base;
  cat["interval_h"] = catalog_interval_h;
  JsonObject cam = o["camera"].to<JsonObject>();
  cam["frame_size"] = frame_size;
  cam["jpeg_quality"] = jpeg_quality;
  cam["frames"] = frames;
  cam["swap_rb"] = swap_rb;
  cam["vflip"] = vflip;
  cam["hmirror"] = hmirror;
  JsonObject led = o["led"].to<JsonObject>();
  led["gpio"] = led_gpio;
  led["active_high"] = led_active_high;
  led["level"] = led_level;
  led["warmup_ms"] = led_warmup_ms;
  led["hold_s"] = led_hold_s;
  JsonObject io = o["io"].to<JsonObject>();
  io["button_gpio"] = button_gpio;
  io["battery_gpio"] = battery_gpio;
  io["battery_divider"] = battery_divider;
  io["sleep_after_s"] = sleep_after_s;
  io["display"] = display;
  io["i2c_sda"] = i2c_sda;
  io["i2c_scl"] = i2c_scl;
  o["debug_keep"] = debug_keep;
  JsonObject th = o["thresholds"].to<JsonObject>();
  th["drift_warn"] = thresholds.drift_warn;
  th["drift_max"] = thresholds.drift_max;
  th["fit_max"] = thresholds.fit_max;
  th["residual_warn"] = thresholds.residual_warn;
  th["residual_max"] = thresholds.residual_max;
  th["spread_warn"] = thresholds.spread_warn;
  th["identify_margin"] = identify_margin;
  JsonObject wifi = o["wifi"].to<JsonObject>();
  wifi["ssid"] = wifi_ssid;
  wifi["password_set"] = wifi_password.length() > 0;
  o["admin_password_set"] = admin_password.length() > 0;
}

void AppConfig::from_json(JsonObjectConst o) {
  get_string(o, "device_name", device_name);
  if (o["ha"].is<JsonObjectConst>()) {
    JsonObjectConst ha = o["ha"];
    get_string(ha, "url", ha_url);
    get_string(ha, "aquarium", ha_aquarium);
    get(ha, "auto_send", ha_auto_send);
    get(ha, "send_warnings", ha_send_warnings);
    get(ha, "insecure_tls", ha_insecure_tls);
    get_secret(ha, "token", ha_token);
  }
  if (o["ota"].is<JsonObjectConst>()) {
    JsonObjectConst ota = o["ota"];
    get_string(ota, "manifest_url", ota_manifest_url);
    get(ota, "auto_check", ota_auto_check);
    get(ota, "auto_install", ota_auto_install);
    get(ota, "interval_h", ota_interval_h);
  }
  if (o["catalog"].is<JsonObjectConst>()) {
    JsonObjectConst cat = o["catalog"];
    get_string(cat, "manifest_url", catalog_manifest_url);
    get_string(cat, "download_base", catalog_download_base);
    get(cat, "interval_h", catalog_interval_h);
  }
  if (o["camera"].is<JsonObjectConst>()) {
    JsonObjectConst cam = o["camera"];
    get_string(cam, "frame_size", frame_size);
    get(cam, "jpeg_quality", jpeg_quality);
    get(cam, "frames", frames);
    get(cam, "swap_rb", swap_rb);
    get(cam, "vflip", vflip);
    get(cam, "hmirror", hmirror);
  }
  if (o["led"].is<JsonObjectConst>()) {
    JsonObjectConst led = o["led"];
    get(led, "gpio", led_gpio);
    get(led, "active_high", led_active_high);
    get(led, "level", led_level);
    get(led, "warmup_ms", led_warmup_ms);
    get(led, "hold_s", led_hold_s);
  }
  if (o["io"].is<JsonObjectConst>()) {
    JsonObjectConst io = o["io"];
    get(io, "button_gpio", button_gpio);
    get(io, "battery_gpio", battery_gpio);
    get(io, "battery_divider", battery_divider);
    get(io, "sleep_after_s", sleep_after_s);
    get_string(io, "display", display);
    get(io, "i2c_sda", i2c_sda);
    get(io, "i2c_scl", i2c_scl);
  }
  get(o, "debug_keep", debug_keep);
  if (o["thresholds"].is<JsonObjectConst>()) {
    JsonObjectConst th = o["thresholds"];
    get(th, "drift_warn", thresholds.drift_warn);
    get(th, "drift_max", thresholds.drift_max);
    get(th, "fit_max", thresholds.fit_max);
    get(th, "residual_warn", thresholds.residual_warn);
    get(th, "residual_max", thresholds.residual_max);
    get(th, "spread_warn", thresholds.spread_warn);
    get(th, "identify_margin", identify_margin);
  }
  if (o["wifi"].is<JsonObjectConst>()) {
    JsonObjectConst wifi = o["wifi"];
    get_string(wifi, "ssid", wifi_ssid);
    get_secret(wifi, "password", wifi_password);
  }
  get_secret(o, "admin_password", admin_password);

  // Sanity
  frames = constrain(frames, 1, 8);
  jpeg_quality = constrain(jpeg_quality, 4, 63);
  led_level = constrain(led_level, 0, 255);
  debug_keep = constrain(debug_keep, 0, 50);
  ota_interval_h = max(ota_interval_h, 1);
  catalog_interval_h = max(catalog_interval_h, 1);
}
