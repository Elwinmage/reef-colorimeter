// Tests that can be read: the water_tests section of reeftech-catalog,
// restricted to the entries that carry a colour chart. A built-in snapshot is
// used until the first download (and offline).
#pragma once

#include <string>
#include <vector>

#include "rc_json.h"
#include "rc_types.h"

namespace rc {

struct ChartArea {
  float x, y, w, h;  // fractions of the card held for reading
};

struct ChartSwatch {
  float value = 0;
  std::vector<ChartArea> areas;
};

struct TestDef {
  std::string id, brand, name, parameter, unit, view;
  std::string label;  // short name for a small screen: "NO3"
  float card_w_mm = 0, card_h_mm = 0;
  float range_min = 0, range_max = 0;
  int reaction_s = 0;  // waiting time between the last reagent and the reading, 0 = not known
  bool verified = false;
  std::vector<ChartSwatch> swatches;

  void to_json(JsonObject o) const;
};

class Catalog {
 public:
  // Loads the downloaded entries, or the built-in snapshot
  void begin();
  const std::vector<TestDef> &tests() const { return this->tests_; }
  const TestDef *find(const std::string &id) const;

  // Downloads the manifest and the entries that changed. Returns a short report.
  bool sync(const Settings &settings, std::string &report);
  const std::string &version() const { return this->version_; }  // "builtin" before the first sync
  uint32_t last_sync() const { return this->last_sync_; }        // UNIX time, 0 = never

  // Parses a water_test.json; false when it has no usable chart
  static bool parse(const std::string &id, const char *json, size_t len, TestDef &out);

 protected:
  void reload_();

  std::vector<TestDef> tests_;
  std::string version_{"builtin"};
  uint32_t last_sync_{0};
};

std::string sha256_hex(const uint8_t *data, size_t len);

}  // namespace rc
