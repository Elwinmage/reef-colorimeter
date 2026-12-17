// Long-term storage on a memory card, when there is one: the photos of every
// calibration and the last measurements of each test, with their trace.
// The flash of the device only keeps what it needs to work.
//
//   <root>/measurements/<test>/000042.jpg, 000042.json, index.json
//   <root>/calibrations/<test>/0003/card.jpg, plate.jpg, calibration.json
#pragma once

#include <string>
#include <vector>

#include "rc_json.h"
#include "rc_store.h"
#include "rc_types.h"

namespace rc::archive {

// Directory of the archive on the card; empty = no card
void set_root(const std::string &dir);
bool available();

// Keeps the photo and the trace of a measurement; only the last `keep` of
// each test stay. Returns its number, 0 when nothing was kept.
int add_measurement(const std::string &test, const Jpeg &photo, JsonObjectConst trace, int keep);
// Newest first: seq, time, value, unit, status
void list_measurements(const std::string &test, JsonArray out);
std::string measurement_photo(const std::string &test, int seq);
std::string measurement_trace(const std::string &test, int seq);

// Keeps a finished calibration: the photo of the card, the photo of the
// plate and the calibration itself. Returns its number, 0 when not kept.
int add_calibration(const Calibration &c);
// Newest first: seq, created, swatches, min_step
void list_calibrations(const std::string &test, JsonArray out);
// name: card.jpg, plate.jpg or calibration.json
std::string calibration_file(const std::string &test, int seq, const std::string &name);

// Tests that have something on the card
std::vector<std::string> tests();

}  // namespace rc::archive
