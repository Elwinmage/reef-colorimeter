// Tests that can be read: the water_tests section of reeftech-catalog,
// restricted to the entries that carry a colour chart. A built-in snapshot is
// used until the first download (and offline).
#pragma once

#include <Arduino.h>
#include <ArduinoJson.h>

#include <vector>

struct ChartArea {
  float x, y, w, h;  // fractions of the card held for reading
};

struct ChartSwatch {
  float value = 0;
  std::vector<ChartArea> areas;
};

struct TestDef {
  String id, brand, name, parameter, unit, view;
  float card_w_mm = 0, card_h_mm = 0;
  float range_min = 0, range_max = 0;
  bool verified = false;
  std::vector<ChartSwatch> swatches;

  void to_json(JsonObject o) const;
};

namespace catalog {

void begin();
const std::vector<TestDef> &tests();
const TestDef *find(const String &id);

// Downloads the manifest and the entries that changed. Returns a short report.
bool sync(String &report);
String version();       // catalog version installed ("builtin" before the first sync)
uint32_t last_sync();   // UNIX time of the last successful sync

// Parses a water_test.json; false when it has no usable chart
bool parse(const String &id, const char *json, size_t len, TestDef &out);

}  // namespace catalog
