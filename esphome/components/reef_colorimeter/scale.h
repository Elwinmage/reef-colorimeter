// Reading a value on a colour scale.
//
// The swatches of a chart, ordered by value, form a polyline in CIELAB. The
// vial colour is projected on the nearest segment; the value is interpolated
// linearly along that segment. The distance between the vial colour and its
// projection (CIEDE2000) tells how well the colour fits the chart at all.
#pragma once

#include <string>
#include <vector>

#include "color.h"

namespace colorcore {

struct Swatch {
  float value = 0;
  Lab lab;
};

struct ScaleReading {
  bool ok = false;
  float value = 0;
  float residual = 0;     // CIEDE2000 between the sample and the chart
  int segment = -1;       // index of the first swatch of the segment used
  float t = 0;            // position on that segment, 0..1
  bool below_range = false;  // the colour lies beyond the first swatch
  bool above_range = false;  // the colour lies beyond the last swatch
  bool ambiguous = false;    // another, non adjacent, part of the chart fits as well
  // Value change for one CIEDE2000 unit along the segment: how sharply the
  // chart separates values around the reading
  float value_per_de = 0;
  float nearest_swatch_de = 0;  // distance to the closest swatch
  float nearest_swatch_value = 0;
};

// swatches must be sorted by increasing value (at least two).
// ambiguity_margin: CIEDE2000 margin under which a second, non adjacent
// segment counts as an equally good explanation of the colour.
ScaleReading read_scale(const std::vector<Swatch> &swatches, const Lab &sample, float ambiguity_margin = 1.0f);

// Chart that cannot give reliable readings: swatches too close to each other
// (the camera cannot tell them apart). Returns the smallest CIEDE2000 between
// two consecutive swatches.
float min_step_de(const std::vector<Swatch> &swatches);

// Automatic recognition of the test: the vial colour is read on every
// calibrated chart and the chart it fits best wins, if it fits well enough
// and clearly better than the second one.
struct ChartCandidate {
  std::string id;
  const std::vector<Swatch> *swatches = nullptr;
};

struct IdentifyResult {
  int best = -1;           // index in the candidates, -1 when none fits
  bool confident = false;  // best fits and is clearly ahead of the second
  std::vector<ScaleReading> readings;  // one per candidate, same order
};

IdentifyResult identify(const std::vector<ChartCandidate> &candidates, const Lab &sample, float max_residual = 6.0f,
                        float min_margin = 2.0f);

}  // namespace colorcore
