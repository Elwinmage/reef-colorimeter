#include "analysis.h"

#include <algorithm>

namespace colorcore {

namespace {

void raise(MeasureResult &r, Status s) {
  if (static_cast<int>(s) > static_cast<int>(r.status)) r.status = s;
}

}  // namespace

const char *status_name(Status s) {
  switch (s) {
    case Status::kOk:
      return "ok";
    case Status::kWarning:
      return "warning";
    default:
      return "error";
  }
}

MeasureResult measure(const MeasureInput &in, const Thresholds &th) {
  MeasureResult r;
  r.status = Status::kOk;

  if (!in.swatches || in.swatches->size() < 2) {
    r.status = Status::kError;
    r.reasons.push_back("bad_chart");
    return r;
  }

  // 1. Drift of the light / camera since calibration
  if (in.patches_now.empty() || in.patches_now.size() != in.patches_ref.size()) {
    r.reasons.push_back("no_patches");
    raise(r, Status::kWarning);
  } else {
    const FitResult fit = fit_correction(in.patches_now, in.patches_ref);
    r.correction = fit.correction;
    r.drift = evaluate_drift(in.patches_now, in.patches_ref, r.correction);
    if (!fit.ok || r.drift.mean_before > th.drift_max) {
      r.reasons.push_back("drift_too_high");
      raise(r, Status::kError);
    } else if (r.drift.mean_before > th.drift_warn) {
      r.reasons.push_back("drift_high");
      raise(r, Status::kWarning);
    }
    if (fit.ok && r.drift.mean_after > th.fit_max) {
      r.reasons.push_back("drift_unfit");
      raise(r, Status::kError);
    }
  }

  // 2. Reading on the chart
  r.vial_corrected = r.correction.apply(in.vial);
  r.vial_lab = linear_to_lab(r.vial_corrected);
  r.reading = read_scale(*in.swatches, r.vial_lab);
  if (r.reading.residual > th.residual_max) {
    r.reasons.push_back("far_off_chart");
    raise(r, Status::kError);
  } else if (r.reading.residual > th.residual_warn) {
    r.reasons.push_back("off_chart");
    raise(r, Status::kWarning);
  }
  if (r.reading.below_range) {
    r.reasons.push_back("below_range");
    raise(r, Status::kWarning);
  }
  if (r.reading.above_range) {
    r.reasons.push_back("above_range");
    raise(r, Status::kWarning);
  }
  if (r.reading.ambiguous) {
    r.reasons.push_back("ambiguous");
    raise(r, Status::kWarning);
  }
  if (in.vial_spread > th.spread_warn) {
    r.reasons.push_back("not_uniform");
    raise(r, Status::kWarning);
  }
  return r;
}

Pick pick_test(const std::vector<MeasureResult> &results, float min_margin, float max_residual) {
  Pick p;
  for (size_t i = 0; i < results.size(); ++i) {
    if (!results[i].reading.ok) continue;
    const int k = static_cast<int>(i);
    if (p.best < 0 || results[i].reading.residual < results[p.best].reading.residual) {
      p.second = p.best;
      p.best = k;
    } else if (p.second < 0 || results[i].reading.residual < results[p.second].reading.residual) {
      p.second = k;
    }
  }
  if (p.best < 0) return p;
  const float best = results[p.best].reading.residual;
  p.confident = best <= max_residual &&
                (p.second < 0 || results[p.second].reading.residual - best >= min_margin);
  return p;
}

}  // namespace colorcore
