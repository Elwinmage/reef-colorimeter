#include "scale.h"

#include <algorithm>
#include <cmath>
#include <limits>

namespace colorcore {

namespace {

struct Projection {
  float t_raw = 0;  // unclamped position on the segment
  float t = 0;      // clamped 0..1
  Lab point;
  float de = 0;     // CIEDE2000 sample <-> projection
};

Projection project(const Lab &a, const Lab &b, const Lab &s) {
  Projection p;
  const float dx = b.L - a.L, dy = b.a - a.a, dz = b.b - a.b;
  const float len2 = dx * dx + dy * dy + dz * dz;
  p.t_raw = len2 > 1e-9f ? ((s.L - a.L) * dx + (s.a - a.a) * dy + (s.b - a.b) * dz) / len2 : 0.0f;
  p.t = std::clamp(p.t_raw, 0.0f, 1.0f);
  p.point = {a.L + p.t * dx, a.a + p.t * dy, a.b + p.t * dz};
  p.de = delta_e2000(s, p.point);
  return p;
}

}  // namespace

ScaleReading read_scale(const std::vector<Swatch> &sw, const Lab &sample, float ambiguity_margin) {
  ScaleReading r;
  if (sw.size() < 2) return r;

  std::vector<Projection> proj(sw.size() - 1);
  int best = 0;
  for (size_t i = 0; i + 1 < sw.size(); ++i) {
    proj[i] = project(sw[i].lab, sw[i + 1].lab, sample);
    if (proj[i].de < proj[best].de) best = static_cast<int>(i);
  }
  const Projection &p = proj[best];
  const Swatch &a = sw[best];
  const Swatch &b = sw[best + 1];

  r.ok = true;
  r.segment = best;
  r.t = p.t;
  r.residual = p.de;
  r.value = a.value + p.t * (b.value - a.value);
  r.below_range = best == 0 && p.t_raw < 0.0f;
  r.above_range = best == static_cast<int>(proj.size()) - 1 && p.t_raw > 1.0f;
  const float step = delta_e2000(a.lab, b.lab);
  r.value_per_de = step > 1e-6f ? std::fabs(b.value - a.value) / step : std::numeric_limits<float>::infinity();

  // A segment that does not touch the best one and explains the colour as
  // well: the chart folds back on itself (or two tests share a hue range)
  for (size_t i = 0; i < proj.size(); ++i) {
    if (std::abs(static_cast<int>(i) - best) <= 1) continue;
    if (proj[i].de - p.de < ambiguity_margin) r.ambiguous = true;
  }

  r.nearest_swatch_de = std::numeric_limits<float>::infinity();
  for (const auto &s : sw) {
    const float d = delta_e2000(sample, s.lab);
    if (d < r.nearest_swatch_de) {
      r.nearest_swatch_de = d;
      r.nearest_swatch_value = s.value;
    }
  }
  return r;
}

float min_step_de(const std::vector<Swatch> &sw) {
  float m = std::numeric_limits<float>::infinity();
  for (size_t i = 0; i + 1 < sw.size(); ++i) m = std::min(m, delta_e2000(sw[i].lab, sw[i + 1].lab));
  return m;
}

IdentifyResult identify(const std::vector<ChartCandidate> &candidates, const Lab &sample, float max_residual,
                        float min_margin) {
  IdentifyResult res;
  int second = -1;
  for (size_t i = 0; i < candidates.size(); ++i) {
    ScaleReading r;
    if (candidates[i].swatches) r = read_scale(*candidates[i].swatches, sample);
    res.readings.push_back(r);
    if (!r.ok) continue;
    if (res.best < 0 || r.residual < res.readings[res.best].residual) {
      second = res.best;
      res.best = static_cast<int>(i);
    } else if (second < 0 || r.residual < res.readings[second].residual) {
      second = static_cast<int>(i);
    }
  }
  if (res.best < 0) return res;
  const float best_de = res.readings[res.best].residual;
  if (best_de > max_residual) {
    res.best = -1;
    return res;
  }
  const bool clear = second < 0 || res.readings[second].residual - best_de >= min_margin;
  res.confident = clear;
  return res;
}

}  // namespace colorcore
