// What the device learns and keeps: the station (fixed geometry of the vial
// plate), one calibration per test, the results, the debug traces, the
// settings and the results waiting for Home Assistant.
//
// Flat file names: the flash filesystem (SPIFFS) has no directories.
#pragma once

#include <string>
#include <vector>

#include "rc_json.h"
#include "rc_types.h"
#include "scale.h"

namespace rc {

struct NamedRect {
  std::string name;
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
  // What the vial area and the patches look like with the plate empty
  // (taken at each calibration): tells an empty chamber from a vial
  bool empty_set = false;
  colorcore::Rgb empty;
  std::vector<colorcore::Rgb> empty_patches;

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
  std::string name;     // patch name, or empty for a vial point
  float value = 0;      // vial point: known value
  colorcore::RectRoi roi;
  colorcore::Rgb rgb;   // linear
  uint32_t at = 0;
};

// What one test learned: the colours of its card swatches and the colours of
// the reference patches of the vial plate at that time.
struct Calibration {
  std::string test_id, brand, name, parameter, unit;
  uint32_t created = 0;
  Exposure exposure;
  int frame_w = 0, frame_h = 0;
  std::vector<CalSwatch> swatches;
  std::vector<ColourPoint> card_patches;  // patches stuck on the calibration plate
  std::vector<ColourPoint> vial_patches;  // station patches seen at calibration time
  std::vector<ColourPoint> vial_points;   // vials of known value (optional, take over the card)
  bool complete = false;  // card read AND vial plate photographed
  float min_step = 0;     // smallest CIEDE2000 between two consecutive swatches
  std::string ui;         // annotation state of the page (card frame, rotation), kept as is

  // The scale used to read a vial: the vial points when there are at least
  // two, else the card swatches
  std::vector<colorcore::Swatch> scale() const;
  const char *scale_source() const { return vial_points.size() >= 2 ? "vial" : "card"; }
  void to_json(JsonObject o) const;
  void from_json(JsonObjectConst o);
};

namespace store {

std::string path(const std::string &name);  // full path of a file of the store

// The same with a full path (memory card)
bool load_json_at(const std::string &file, JsonDocument &doc);
bool save_json_at(const std::string &file, const JsonDocument &doc);
bool write_at(const std::string &file, const uint8_t *data, size_t len);
uint8_t *read_at(const std::string &file, size_t &len);

bool load_json(const std::string &name, JsonDocument &doc);
bool save_json(const std::string &name, const JsonDocument &doc);
bool write_file(const std::string &name, const uint8_t *data, size_t len);
// Reads a whole file into a large buffer; caller frees with platform::big_free
uint8_t *read_file(const std::string &name, size_t &len);
bool remove_file(const std::string &name);
std::vector<std::string> list_files(const std::string &prefix, const std::string &suffix);

// Test ids come from the catalog ([a-z0-9-_]); anything else is refused in a file name
bool safe_id(const std::string &id);

bool load_station(Station &s);
bool save_station(const Station &s);

bool load_calibration(const std::string &test_id, Calibration &c);
bool save_calibration(const Calibration &c);
bool delete_calibration(const std::string &test_id);
std::vector<std::string> calibrated_tests();  // ids of the complete calibrations
std::string card_photo(const std::string &test_id);
std::string plate_photo(const std::string &test_id);

bool load_settings(Settings &s);
bool save_settings(const Settings &s);
void settings_to_json(const Settings &s, JsonObject out);
// Applies the keys present in the JSON (partial update)
void settings_from_json(Settings &s, JsonObjectConst in);

// Last results (summary), newest first
void add_result(JsonObjectConst summary);
void results(JsonArray out);
// The last usable value kept for a parameter (status ok or warning), to tell
// the trend of a new one without Home Assistant; false when there is none
bool last_value(const std::string &parameter, float &value, uint32_t &time);

// Debug traces: photo + JSON of the last N measurements
int add_debug(const Jpeg &photo, JsonObjectConst trace, int keep);
void debug_list(JsonArray out);
void debug_clear();
std::string debug_photo(int seq);
std::string debug_trace(int seq);

// JSON helpers
void rgb_to_json(JsonArray a, const colorcore::Rgb &c);
colorcore::Rgb rgb_from_json(JsonVariantConst v);
void rect_to_json(JsonObject o, const colorcore::RectRoi &r);
colorcore::RectRoi rect_from_json(JsonVariantConst v);
// Colour as the page shows it: hex + Lab
void colour_to_json(JsonObject o, const colorcore::Rgb &linear);

}  // namespace store
}  // namespace rc
