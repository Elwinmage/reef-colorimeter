// One measurement, from the colours sampled on the picture to the decision:
// drift correction, reading on the chart, quality checks. Kept free of any
// device code so that it runs in the host tests as it runs on the ESP32.
#pragma once

#include <string>
#include <vector>

#include "drift.h"
#include "scale.h"

namespace colorcore {

struct Thresholds {
  float drift_warn = 3.0f;      // mean CIEDE2000 of the patches since calibration
  float drift_max = 10.0f;      // beyond: recalibrate, no value is sent
  float fit_max = 3.0f;         // patches still off once corrected: the light changed in a way the model cannot follow
  float residual_warn = 4.0f;   // vial colour off the chart
  float residual_max = 10.0f;   // so far off that the value means nothing (wrong test, no reagent)
  float spread_warn = 0.08f;    // vial area not uniform (bubble, reagent not mixed)
};

struct MeasureInput {
  Rgb vial;                        // linear colour of the vial area
  float vial_spread = 0;           // RoiStats::spread of the vial area
  std::vector<Rgb> patches_now;    // reference patches, now
  std::vector<Rgb> patches_ref;    // the same patches at calibration time
  const std::vector<Swatch> *swatches = nullptr;
};

enum class Status { kOk, kWarning, kError };

struct MeasureResult {
  Status status = Status::kError;
  // Machine readable reasons, kept in the debug trace and shown by the UI:
  // drift_high, drift_too_high, drift_unfit, no_patches, off_chart, far_off_chart,
  // below_range, above_range, ambiguous, not_uniform, bad_chart
  std::vector<std::string> reasons;
  Rgb vial_corrected;
  Lab vial_lab;
  ScaleReading reading;
  DriftReport drift;
  Correction correction;
};

MeasureResult measure(const MeasureInput &in, const Thresholds &th = {});

// Automatic recognition of the test: the vial has been read on every
// calibrated chart (each with its own drift correction); the chart it fits
// best wins. It is trusted when it fits (residual <= max_residual) and leads
// the second one by min_margin CIEDE2000 at least.
struct Pick {
  int best = -1;  // index in the results, -1 when no chart could be read
  int second = -1;
  bool confident = false;
};
Pick pick_test(const std::vector<MeasureResult> &results, float min_margin, float max_residual);

// Text of a status for JSON
const char *status_name(Status s);

}  // namespace colorcore
