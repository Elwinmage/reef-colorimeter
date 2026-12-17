// Optional small I2C screen (SSD1306 or SH1106, 128x64): state and last result.
#pragma once

#include <Arduino.h>

namespace display {

void begin();
bool enabled();
// One line of status under the header
void status(const String &text);
// Big value of the last measurement
void result(const String &parameter, float value, const String &unit, const String &status);
// Header (network) refresh, called from the main loop
void loop();

}  // namespace display
