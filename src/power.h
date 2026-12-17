// Battery (optional): voltage through a divider on an ADC pin, deep sleep
// after an idle time, wake-up with the button (which then starts a measurement).
#pragma once

#include <Arduino.h>

namespace power {

void begin();
bool on_battery();
float battery_volts();      // 0 when not configured
int battery_percent();      // -1 when not configured
// True once after a wake-up by the button: the main loop measures
bool woke_by_button();
// Activity resets the idle timer
void touch();
void loop(bool idle);

}  // namespace power
