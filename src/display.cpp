#include "display.h"

#include <U8g2lib.h>
#include <Wire.h>

#include "config.h"
#include "net.h"
#include "power.h"

namespace display {

namespace {

U8G2 *s_screen = nullptr;
String s_status = "Ready";
String s_big, s_small;
uint32_t s_last_draw = 0;

void draw() {
  if (!s_screen) return;
  s_screen->clearBuffer();
  s_screen->setFont(u8g2_font_6x10_tf);
  String head = net::connected() ? net::ip() : (net::portal_active() ? net::ap_name() : String("no network"));
  const int pct = power::battery_percent();
  if (pct >= 0) head += " " + String(pct) + "%";
  s_screen->drawStr(0, 9, head.c_str());
  s_screen->drawHLine(0, 12, 128);
  if (s_big.length()) {
    s_screen->setFont(u8g2_font_logisoso20_tf);
    s_screen->drawStr(0, 40, s_big.c_str());
    s_screen->setFont(u8g2_font_6x10_tf);
    s_screen->drawStr(0, 52, s_small.c_str());
  }
  s_screen->drawStr(0, 63, s_status.c_str());
  s_screen->sendBuffer();
  s_last_draw = millis();
}

}  // namespace

void begin() {
  const String &type = g_config.display;
  if (type == "none" || g_config.i2c_sda < 0 || g_config.i2c_scl < 0) return;
  if (type == "sh1106") {
    s_screen = new U8G2_SH1106_128X64_NONAME_F_HW_I2C(U8G2_R0, U8X8_PIN_NONE, g_config.i2c_scl, g_config.i2c_sda);
  } else {
    s_screen = new U8G2_SSD1306_128X64_NONAME_F_HW_I2C(U8G2_R0, U8X8_PIN_NONE, g_config.i2c_scl, g_config.i2c_sda);
  }
  if (!s_screen->begin()) {
    delete s_screen;
    s_screen = nullptr;
    return;
  }
  draw();
}

bool enabled() { return s_screen != nullptr; }

void status(const String &text) {
  s_status = text.length() > 21 ? text.substring(0, 21) : text;
  draw();
}

void result(const String &parameter, float value, const String &unit, const String &st) {
  s_big = String(value, value < 1 ? 2 : 1) + " " + unit;
  s_small = parameter;
  s_small.toUpperCase();
  status(st);
}

void loop() {
  if (s_screen && millis() - s_last_draw > 10000) draw();
}

}  // namespace display
