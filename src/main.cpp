// Reef colorimeter: reads colorimetric aquarium tests (vial seen from above
// in a closed chamber, fixed camera, fixed light) and records the value in
// Home Assistant (reeftank integration).
#include <Arduino.h>

#include "board_pins.h"
#include "camera.h"
#include "catalog.h"
#include "config.h"
#include "display.h"
#include "engine.h"
#include "net.h"
#include "ota.h"
#include "power.h"
#include "store.h"
#include "web.h"

namespace {

// Button: short press = measure, long press (5 s) = open the Wi-Fi portal
uint32_t s_pressed_at = 0;
bool s_long_done = false;
uint32_t s_last_catalog_try = 0;
bool s_wake_measure = false;

void button_loop() {
  const int pin = g_config.button_gpio;
  if (pin < 0) return;
  const bool down = digitalRead(pin) == LOW;
  const uint32_t t = millis();
  if (down && !s_pressed_at) {
    s_pressed_at = t;
    s_long_done = false;
  } else if (down && !s_long_done && t - s_pressed_at > 5000) {
    s_long_done = true;
    net::open_portal();
    display::status("Wi-Fi portal open");
  } else if (!down && s_pressed_at) {
    const uint32_t held = t - s_pressed_at;
    s_pressed_at = 0;
    if (!s_long_done && held > 50) {
      power::touch();
      web::request_measure();
    }
  }
}

void catalog_loop() {
  if (!net::connected() || engine::busy()) return;
  const uint32_t interval = static_cast<uint32_t>(g_config.catalog_interval_h) * 3600u;
  const uint32_t age = net::time_valid() && catalog::last_sync() ? net::now() - catalog::last_sync() : UINT32_MAX;
  if (age < interval) return;
  // At most one try per hour when the download fails
  if (s_last_catalog_try && millis() - s_last_catalog_try < 3600000u) return;
  if (!s_last_catalog_try && millis() < 60000u) return;  // let the device settle first
  s_last_catalog_try = millis();
  String report;
  catalog::sync(report);
  log_i("%s", report.c_str());
}

}  // namespace

void setup() {
  Serial.begin(115200);
  log_i("reef-colorimeter %s (%s)", FW_VERSION, BOARD_ID);
  if (!store::begin()) log_e("filesystem failed");
  g_config.load();
  power::begin();
  display::begin();
  display::status("Starting...");
  if (g_config.button_gpio >= 0) pinMode(g_config.button_gpio, INPUT_PULLUP);
  camera::light_begin();
  if (!camera::begin()) display::status("Camera error");
  catalog::begin();
  engine::begin();
  net::begin();
  web::begin();
  s_wake_measure = power::woke_by_button();
  display::status(net::connected() ? "Ready" : "Wi-Fi setup");
}

void loop() {
  net::loop();
  web::loop();
  camera::light_loop();
  display::loop();
  button_loop();
  if (s_wake_measure && (net::connected() || millis() > 20000)) {
    s_wake_measure = false;
    web::request_measure();
  }
  catalog_loop();
  const bool idle = !engine::busy();
  ota::loop(idle);
  power::loop(idle);
  delay(2);
}
