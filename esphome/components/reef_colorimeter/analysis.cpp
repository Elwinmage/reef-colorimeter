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

Narrowed narrow_tests(const std::vector<MeasureResult> &results, float margin, float max_residual) {
  Narrowed n;
  for (size_t i = 0; i < results.size(); ++i) {
    if (!results[i].reading.ok)
      continue;
    if (n.best < 0 || results[i].reading.residual < results[n.best].reading.residual)
      n.best = static_cast<int>(i);
  }
  if (n.best < 0)
    return n;
  const float best = results[n.best].reading.residual;
  if (best > max_residual)
    return n;  // fits nothing: no candidate, `best` tells what was closest
  for (size_t i = 0; i < results.size(); ++i) {
    const auto &r = results[i].reading;
    if (r.ok && r.residual <= max_residual && r.residual - best < margin)
      n.candidates.push_back(static_cast<int>(i));
  }
  std::stable_sort(n.candidates.begin(), n.candidates.end(), [&](int a, int b) {
    return results[a].reading.residual < results[b].reading.residual;
  });
  return n;
}

int resolve_candidates(const std::vector<int> &candidates, const std::vector<std::string> &ids,
                       const std::vector<std::string> &ready) {
  if (candidates.empty())
    return -1;
  if (candidates.size() == 1)
    return candidates[0];
  int found = -1;
  for (int c : candidates) {
    if (std::find(ready.begin(), ready.end(), ids[c]) == ready.end())
      continue;
    if (found >= 0)
      return -1;  // two possible tests are waiting: the user chooses
    found = c;
  }
  return found;
}

}  // namespace colorcore
