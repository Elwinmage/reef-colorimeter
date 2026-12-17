// What the device learns and keeps: the station (fixed geometry of the vial
// plate), one calibration per test, the results and the debug traces.
#pragma once

#include <Arduino.h>
#include <ArduinoJson.h>

#include <vector>

#include "camera.h"
#include "image.h"
#include "scale.h"

struct NamedRect {
  String name;
  colorcore::RectRoi roi;
};

// Vial plate, set up once: where the vial and the reference patches are in
// the picture, the white zone used to set the exposure, the locked exposure.
struct Station {
  int frame_w = 0, frame_h = 0;
  Exposure exposure;
  colorcore::CircleRoi vial;
  float vial_inner = 0.6f;  // fraction of the radius read (wall and meniscus left out)
  colorcore::RectRoi white;
  std::vector<NamedRect> patches;
  uint32_t updated = 0;

  bool valid() const { return vial.r > 0 && exposure.set; }
  void to_json(JsonObject o) const;
  void from_json(JsonObjectConst o);
};

struct CalSwatch {
  float value = 0;
  std::vector<colorcore::RectRoi> areas;
  colorcore::Rgb rgb;  // linear, mean of the areas
  float spread = 0;
};

struct ColourPoint {
  String name;          // patch name, or empty for a vial point
  float value = 0;      // vial point: known value
  colorcore::RectRoi roi;
  colorcore::Rgb rgb;   // linear
  uint32_t at = 0;
};

// What one test learned: the colours of its card swatches and the colours of
// the reference patches of the vial plate at that time.
struct Calibration {
  String test_id, brand, name, parameter, unit;
  uint32_t created = 0;
  Exposure exposure;
  int frame_w = 0, frame_h = 0;
  std::vector<CalSwatch> swatches;
  std::vector<ColourPoint> card_patches;  // patches stuck on the calibration plate
  std::vector<ColourPoint> vial_patches;  // station patches seen at calibration time
  std::vector<ColourPoint> vial_points;   // vials of known value (optional, take over the card)
  bool complete = false;  // card read AND vial plate photographed
  float min_step = 0;     // smallest CIEDE2000 between two consecutive swatches
  String ui;              // annotation state of the user interface (card frame, rotation), kept as is

  // The scale used to read a vial: the vial points when there are at least
  // two, else the card swatches
  std::vector<colorcore::Swatch> scale() const;
  const char *scale_source() const { return vial_points.size() >= 2 ? "vial" : "card"; }
  std::vector<colorcore::Rgb> patch_refs() const;
  void to_json(JsonObject o) const;
  void from_json(JsonObjectConst o);
};

namespace store {

bool begin();

bool load_station(Station &s);
bool save_station(const Station &s);

bool load_calibration(const String &test_id, Calibration &c);
bool save_calibration(const Calibration &c);
bool delete_calibration(const String &test_id);
std::vector<String> calibrated_tests();  // ids of the complete calibrations
String card_photo_path(const String &test_id);
String plate_photo_path(const String &test_id);

bool write_file(const String &path, const uint8_t *data, size_t len);
// Reads a whole file into PSRAM; caller frees with heap_caps_free
uint8_t *read_file(const String &path, size_t &len);

// Last results (summary), newest first
void add_result(JsonObjectConst summary);
void results(JsonArray out);

// Debug traces: photo + JSON of the last N measurements
int add_debug(const Jpeg &photo, JsonObjectConst trace, int keep);
void debug_list(JsonArray out);
void debug_clear();

size_t fs_used();
size_t fs_total();

// JSON helpers
void rgb_to_json(JsonArray a, const colorcore::Rgb &c);
colorcore::Rgb rgb_from_json(JsonVariantConst v);
void rect_to_json(JsonObject o, const colorcore::RectRoi &r);
colorcore::RectRoi rect_from_json(JsonVariantConst v);
// Colour as the UI shows it: hex + Lab
void colour_to_json(JsonObject o, const colorcore::Rgb &linear);

}  // namespace store
