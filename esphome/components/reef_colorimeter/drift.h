// Light / camera drift correction from reference patches.
//
// Colour patches stuck on the vial plate are seen in every vial photo. At
// calibration time their colours are stored; at measurement time the colours
// seen now are compared with the stored ones, and a correction mapping "now"
// back to "calibration time" is fitted in linear RGB and applied to the vial
// colour before it is compared with the swatches.
#pragma once

#include <vector>

#include "color.h"

namespace colorcore {

struct Correction {
  enum Model { kIdentity = 0, kDiagonal = 1, kMatrix = 2 };
  Model model = kIdentity;
  float m[3][3] = {{1, 0, 0}, {0, 1, 0}, {0, 0, 1}};

  Rgb apply(const Rgb &c) const;
};

// Fits the correction mapping each current colour to its reference colour.
//  - no pair: identity;
//  - 1 to 3 pairs: one gain per channel (von Kries), least squares;
//  - 4 pairs or more: full 3x3 matrix, least squares, when the patches are
//    different enough to constrain it; otherwise one gain per channel.
// Gains outside [min_gain, max_gain] mean the light changed too much (or a
// patch is hidden): the fit falls back to identity and ok is false.
struct FitResult {
  Correction correction;
  bool ok = true;
};
FitResult fit_correction(const std::vector<Rgb> &current, const std::vector<Rgb> &reference,
                         float min_gain = 0.33f, float max_gain = 3.0f);

struct DriftReport {
  int patches = 0;
  float mean_before = 0;  // mean CIEDE2000 between current and reference patches
  float max_before = 0;
  float mean_after = 0;   // the same once corrected: what the model cannot explain
  float max_after = 0;
};
DriftReport evaluate_drift(const std::vector<Rgb> &current, const std::vector<Rgb> &reference,
                           const Correction &correction);

}  // namespace colorcore
