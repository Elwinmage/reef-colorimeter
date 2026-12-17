// Camera and light: init, locked exposure, capture, JPEG decoding.
//
// Every analysed picture is taken with the camera fully in manual mode
// (exposure, gain and white balance fixed at station setup), so that a colour
// change on the picture comes from the sample and not from the camera.
#pragma once

#include <Arduino.h>

#include <functional>

#include "image.h"

struct Exposure {
  int aec = 300;   // exposure, sensor units (OV2640: 0..1200)
  int gain = 0;    // analog gain (0 = lowest noise)
  bool set = false;
};

// A JPEG kept in PSRAM
struct Jpeg {
  uint8_t *data = nullptr;
  size_t len = 0;
  int width = 0;
  int height = 0;
  void clear();
  bool assign(const uint8_t *src, size_t n, int w, int h);
  ~Jpeg() { clear(); }
};

namespace camera {

bool begin();
bool ready();
const char *sensor_name();

// Light: on() waits for the warm-up when the light was off; off() is delayed
// by led_hold_s so that consecutive captures see a stable LED output.
void light_begin();
void light_on(bool wait_warmup = true);
void light_off_later();
void light_loop();
bool light_is_on();

// Locked exposure for every analysed picture
void lock(const Exposure &e);
// Automatic mode, only for the live preview while nothing is set up
void auto_mode();

// Captures `frames` pictures (plus discarded ones after a settings change).
// For each picture, decoded to RGB888, `per_frame` is called; the last JPEG is
// copied into `last`. Returns false when the camera fails.
using FrameCallback = std::function<void(const colorcore::ImageView &)>;
bool capture(int frames, const FrameCallback &per_frame, Jpeg *last);

// Decodes a JPEG (from a file or a previous capture) and calls `fn` with it
bool decode(const uint8_t *jpg, size_t len, const FrameCallback &fn);

// Searches the exposure that puts the white zone at the target level (8-bit
// sRGB of the green channel) with the lowest gain.
bool auto_expose(const colorcore::RectRoi &white, int target, Exposure &out, String &log);

}  // namespace camera
