#include "power.h"

#include <esp_sleep.h>

#include "config.h"

namespace power {

namespace {

bool s_woke_by_button = false;
uint32_t s_last_activity = 0;

}  // namespace

void begin() {
  s_woke_by_button = (esp_sleep_get_wakeup_causes() & (1u << ESP_SLEEP_WAKEUP_EXT0)) != 0;
  s_last_activity = millis();
  if (g_config.battery_gpio >= 0) analogReadResolution(12);
}

bool on_battery() { return g_config.battery_gpio >= 0; }

float battery_volts() {
  if (!on_battery()) return 0;
  uint32_t mv = 0;
  for (int i = 0; i < 8; ++i) mv += analogReadMilliVolts(g_config.battery_gpio);
  return mv / 8.0f / 1000.0f * g_config.battery_divider;
}

int battery_percent() {
  if (!on_battery()) return -1;
  // Single Li-ion cell, rough linear model between 3.3 V and 4.2 V
  const float v = battery_volts();
  return constrain(static_cast<int>((v - 3.3f) / (4.2f - 3.3f) * 100.0f + 0.5f), 0, 100);
}

bool woke_by_button() {
  const bool w = s_woke_by_button;
  s_woke_by_button = false;
  return w;
}

void touch() { s_last_activity = millis(); }

void loop(bool idle) {
  if (!idle) touch();
  if (!on_battery() || g_config.sleep_after_s <= 0) return;
  if (millis() - s_last_activity < static_cast<uint32_t>(g_config.sleep_after_s) * 1000u) return;
  const int pin = g_config.button_gpio;
  if (pin < 0 || !esp_sleep_is_valid_wakeup_gpio(static_cast<gpio_num_t>(pin))) return;  // no way to wake up
  log_i("idle: deep sleep, wake-up on GPIO %d", pin);
  esp_sleep_enable_ext0_wakeup(static_cast<gpio_num_t>(pin), 0);
  delay(100);
  esp_deep_sleep_start();
}

}  // namespace power
