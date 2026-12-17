#include "drift.h"

#include <algorithm>
#include <cmath>

namespace colorcore {

namespace {

float channel(const Rgb &c, int i) { return i == 0 ? c.r : (i == 1 ? c.g : c.b); }

// Inverse of a symmetric 3x3 matrix; false when it is (nearly) singular
bool invert3(const double a[3][3], double inv[3][3]) {
  const double det = a[0][0] * (a[1][1] * a[2][2] - a[1][2] * a[2][1]) -
                     a[0][1] * (a[1][0] * a[2][2] - a[1][2] * a[2][0]) +
                     a[0][2] * (a[1][0] * a[2][1] - a[1][1] * a[2][0]);
  double scale = 0;
  for (int i = 0; i < 3; ++i) scale = std::max(scale, std::fabs(a[i][i]));
  if (scale <= 0 || std::fabs(det) < 1e-6 * scale * scale * scale) return false;
  inv[0][0] = (a[1][1] * a[2][2] - a[1][2] * a[2][1]) / det;
  inv[0][1] = (a[0][2] * a[2][1] - a[0][1] * a[2][2]) / det;
  inv[0][2] = (a[0][1] * a[1][2] - a[0][2] * a[1][1]) / det;
  inv[1][0] = (a[1][2] * a[2][0] - a[1][0] * a[2][2]) / det;
  inv[1][1] = (a[0][0] * a[2][2] - a[0][2] * a[2][0]) / det;
  inv[1][2] = (a[0][2] * a[1][0] - a[0][0] * a[1][2]) / det;
  inv[2][0] = (a[1][0] * a[2][1] - a[1][1] * a[2][0]) / det;
  inv[2][1] = (a[0][1] * a[2][0] - a[0][0] * a[2][1]) / det;
  inv[2][2] = (a[0][0] * a[1][1] - a[0][1] * a[1][0]) / det;
  return true;
}

Correction diagonal(const std::vector<Rgb> &cur, const std::vector<Rgb> &ref) {
  Correction c;
  c.model = Correction::kDiagonal;
  for (int i = 0; i < 3; ++i) {
    double num = 0, den = 0;
    for (size_t k = 0; k < cur.size(); ++k) {
      num += static_cast<double>(channel(ref[k], i)) * channel(cur[k], i);
      den += static_cast<double>(channel(cur[k], i)) * channel(cur[k], i);
    }
    for (int j = 0; j < 3; ++j) c.m[i][j] = 0;
    c.m[i][i] = den > 1e-12 ? static_cast<float>(num / den) : 1.0f;
  }
  return c;
}

bool matrix(const std::vector<Rgb> &cur, const std::vector<Rgb> &ref, Correction &out) {
  // Normal equations: M^T = (C^T C)^-1 C^T R, rows of C / R are the patches
  double ctc[3][3] = {};
  double ctr[3][3] = {};
  for (size_t k = 0; k < cur.size(); ++k) {
    for (int i = 0; i < 3; ++i) {
      for (int j = 0; j < 3; ++j) {
        ctc[i][j] += static_cast<double>(channel(cur[k], i)) * channel(cur[k], j);
        ctr[i][j] += static_cast<double>(channel(cur[k], i)) * channel(ref[k], j);
      }
    }
  }
  double inv[3][3];
  if (!invert3(ctc, inv)) return false;
  out.model = Correction::kMatrix;
  for (int out_ch = 0; out_ch < 3; ++out_ch) {
    for (int in_ch = 0; in_ch < 3; ++in_ch) {
      double v = 0;
      for (int k = 0; k < 3; ++k) v += inv[in_ch][k] * ctr[k][out_ch];
      out.m[out_ch][in_ch] = static_cast<float>(v);
    }
  }
  return true;
}

bool plausible(const Correction &c, float min_gain, float max_gain) {
  // The gain seen by a neutral grey must stay within the bounds
  for (int i = 0; i < 3; ++i) {
    const float g = c.m[i][0] + c.m[i][1] + c.m[i][2];
    if (!(g >= min_gain && g <= max_gain)) return false;
  }
  return true;
}

}  // namespace

Rgb Correction::apply(const Rgb &c) const {
  return {m[0][0] * c.r + m[0][1] * c.g + m[0][2] * c.b, m[1][0] * c.r + m[1][1] * c.g + m[1][2] * c.b,
          m[2][0] * c.r + m[2][1] * c.g + m[2][2] * c.b};
}

FitResult fit_correction(const std::vector<Rgb> &current, const std::vector<Rgb> &reference, float min_gain,
                         float max_gain) {
  FitResult res;
  const size_t n = std::min(current.size(), reference.size());
  if (n == 0) return res;
  const std::vector<Rgb> cur(current.begin(), current.begin() + n);
  const std::vector<Rgb> ref(reference.begin(), reference.begin() + n);

  Correction c = diagonal(cur, ref);
  if (n >= 4) {
    Correction full;
    if (matrix(cur, ref, full) && plausible(full, min_gain, max_gain)) c = full;
  }
  if (!plausible(c, min_gain, max_gain)) {
    res.ok = false;
    return res;  // identity
  }
  res.correction = c;
  return res;
}

DriftReport evaluate_drift(const std::vector<Rgb> &current, const std::vector<Rgb> &reference,
                           const Correction &correction) {
  DriftReport r;
  const size_t n = std::min(current.size(), reference.size());
  r.patches = static_cast<int>(n);
  if (n == 0) return r;
  for (size_t k = 0; k < n; ++k) {
    const Lab ref = linear_to_lab(reference[k]);
    const float before = delta_e2000(linear_to_lab(current[k]), ref);
    const float after = delta_e2000(linear_to_lab(correction.apply(current[k])), ref);
    r.mean_before += before;
    r.mean_after += after;
    r.max_before = std::max(r.max_before, before);
    r.max_after = std::max(r.max_after, after);
  }
  r.mean_before /= n;
  r.mean_after /= n;
  return r;
}

}  // namespace colorcore
