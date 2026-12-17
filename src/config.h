// Settings of the device: config.json on LittleFS, secrets (Wi-Fi password,
// Home Assistant token, admin password) in NVS so that they never appear in
// a settings export nor in the debug traces.
#pragma once

#include <Arduino.h>
#include <ArduinoJson.h>

#include "analysis.h"

struct AppConfig {
  String device_name = "reef-colorimeter";

  // Home Assistant (reeftank integration)
  String ha_url = "http://homeassistant.local:8123";
  String ha_aquarium;             // name or id of the reeftank aquarium
  bool ha_auto_send = true;       // send every measurement that is ok
  bool ha_send_warnings = false;  // also send the ones with a warning
  bool ha_insecure_tls = false;   // HTTPS with a self-signed certificate

  // Firmware updates
  String ota_manifest_url = "https://github.com/Elwinmage/reef-colorimeter-firmware/releases/latest/download/manifest.json";
  bool ota_auto_check = true;
  bool ota_auto_install = true;
  int ota_interval_h = 24;

  // Test catalog (reeftech-catalog, water_tests section)
  String catalog_manifest_url =
      "https://github.com/Elwinmage/reeftech-catalog/releases/download/water_tests-latest/manifest.json";
  String catalog_download_base = "https://github.com/Elwinmage/reeftech-catalog/releases/download/";
  int catalog_interval_h = 24;

  // Camera
  String frame_size = "SVGA";  // VGA, SVGA, XGA, HD, SXGA, UXGA
  int jpeg_quality = 6;        // 4 (best) .. 63
  int frames = 3;              // frames averaged per measurement
  bool swap_rb = false;        // red and blue swapped by the JPEG decoder
  bool vflip = false;
  bool hmirror = false;

  // Light
  int led_gpio = -1;
  bool led_active_high = true;
  int led_level = 255;         // 0..255 (PWM), keep 255 with a DC dimmer
  int led_warmup_ms = 3000;    // after switching on, before the first frame
  int led_hold_s = 60;         // stays on this long after a capture (stable output)

  // Inputs / outputs
  int button_gpio = -1;        // short press: measure (test recognised automatically)
  int battery_gpio = -1;       // ADC pin through a divider, -1 = mains powered
  float battery_divider = 2.0f;
  int sleep_after_s = 0;       // on battery: deep sleep after this idle time, 0 = never
  String display = "none";     // none, ssd1306, sh1106 (128x64 I2C)
  int i2c_sda = -1;
  int i2c_scl = -1;

  // Debug
  int debug_keep = 10;         // measurements kept with their photo

  // Decision thresholds
  colorcore::Thresholds thresholds;
  float identify_margin = 2.0f;  // CIEDE2000 lead needed to trust the recognition

  // Secrets (NVS)
  String wifi_ssid;
  String wifi_password;
  String ha_token;
  String admin_password;

  void load();
  void save() const;
  void save_secrets() const;
  // Settings as JSON for the API: secrets are replaced by a "set" flag
  void to_json(JsonObject out) const;
  // Applies the keys present in the JSON (partial update). Secrets are
  // changed only when a non-empty value is given, or "" with clear=true.
  void from_json(JsonObjectConst in);
};

extern AppConfig g_config;
