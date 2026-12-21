// Types shared by the store, the engine and the device layer.
#pragma once

#include <cstdint>
#include <cstdio>
#include <functional>
#include <map>
#include <string>
#include <vector>

#include "analysis.h"
#include "image.h"

namespace rc {

// Number as text with a fixed number of decimals (JSON output, screen)
inline std::string fixed(float v, int decimals = 3) {
  char buf[32];
  std::snprintf(buf, sizeof buf, "%.*f", decimals, static_cast<double>(v));
  return buf;
}

inline float clampf(float v, float lo, float hi) { return v < lo ? lo : (v > hi ? hi : v); }

// Every analysed picture is taken with the camera fully in manual mode
// (exposure, gain and white balance fixed at station setup), so that a colour
// change on the picture comes from the sample and not from the camera.
struct Exposure {
  int aec = 300;   // exposure, sensor units (OV2640: 0..1200)
  int gain = 0;    // analog gain (0 = lowest noise)
  bool set = false;
};

// A JPEG kept in a large buffer
struct Jpeg {
  uint8_t *data = nullptr;
  size_t len = 0;
  int width = 0;
  int height = 0;
  Jpeg() = default;
  Jpeg(const Jpeg &) = delete;
  Jpeg &operator=(const Jpeg &) = delete;
  ~Jpeg() { clear(); }
  void clear();
  bool assign(const uint8_t *src, size_t n, int w, int h);
};

// Width and height from the JPEG header
bool jpeg_size(const uint8_t *p, size_t n, int &w, int &h);

using FrameCallback = std::function<void(const colorcore::ImageView &)>;

// Decodes a JPEG and calls `fn` with the picture
bool decode(const uint8_t *jpg, size_t len, bool swap_rb, const FrameCallback &fn);

// Camera and light, as the engine uses them
class CameraPort {
 public:
  virtual ~CameraPort() = default;
  virtual bool ready() = 0;
  // Locked exposure for every analysed picture
  virtual void lock(const Exposure &e) = 0;
  // Automatic mode, only for the live preview while nothing is set up
  virtual void auto_mode() = 0;
  // Light: on() waits for the warm-up when the light was off; off is delayed
  // so that consecutive captures see a stable LED output
  virtual void light_on(bool wait_warmup) = 0;
  virtual void light_off_later() = 0;
  // Captures `frames` pictures taken with the current settings. For each one,
  // decoded, `per_frame` is called (may be null); the last JPEG is copied
  // into `last` (may be null).
  virtual bool capture(int frames, const FrameCallback &per_frame, Jpeg *last) = 0;
};

// Settings changed from the page (settings.json). What is wired (pins, screen,
// buttons, Wi-Fi) is in the ESPHome YAML.
struct Settings {
  // Home Assistant (reeftank integration)
  std::string aquarium;         // name or id of the reeftank aquarium
  bool auto_send = true;        // send every measurement that is ok
  bool send_warnings = false;   // also send the ones with a warning
  // Measurement
  int frames = 3;               // frames averaged per measurement
  bool swap_rb = false;         // red and blue swapped by the JPEG decoder
  float light_level = 1.0f;     // 0..1, keep 1 with a DC dimmer
  int warmup_ms = 3000;         // after switching the light on, before the first frame
  int hold_s = 60;              // the light stays on this long after a capture
  colorcore::Thresholds thresholds;
  float identify_margin = 2.0f;  // tests whose fit is this close (CIEDE2000) cannot be told apart
  // Reaction timers
  int reminder_s = 60;              // a ready vial reminds this often...
  int reminder_count = 5;           // ...this many times
  bool sound = true;
  std::map<std::string, int> wait_s;  // reaction time per test, overrides the catalog
  // Test catalog (reeftech-catalog, water_tests section)
  std::string catalog_manifest_url =
      "https://github.com/Elwinmage/reeftech-catalog/releases/download/water_tests-latest/manifest.json";
  std::string catalog_download_base = "https://github.com/Elwinmage/reeftech-catalog/releases/download/";
  int catalog_interval_h = 24;
  // Debug
  int debug_keep = 10;  // measurements kept with their photo
  // Memory card, when there is one: measurements kept per test, with their photo
  int archive_keep = 20;
  // Reaction finished? A second reading this many seconds later; 0 = no check
  int stability_s = 0;
  float stability_de = 1.5f;  // colour change (CIEDE2000) between the two readings that still counts as stable
  // Empty chamber: a vial area this close (CIEDE2000) to the empty plate is no vial; 0 = no check
  float empty_de = 3.0f;
  // Sled switch: 0 = never measures by itself, 1 = when a vial is ready, 2 = each time the sled closes
  int auto_measure = 1;
  // Buttons and screen
  std::vector<std::string> hidden_tests;  // left out of the buttons and of the menu lists ("My tests")
  int sleep_after_s = -1;                 // idle seconds before deep sleep: -1 = the YAML's value, 0 = never
};

}  // namespace rc
