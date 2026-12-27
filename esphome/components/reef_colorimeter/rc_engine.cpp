#include "rc_engine.h"

#include <algorithm>
#include <cmath>

#include "analysis.h"
#include "rc_archive.h"
#include "rc_platform.h"

using colorcore::CircleRoi;
using colorcore::ImageView;
using colorcore::Lab;
using colorcore::RectRoi;
using colorcore::Rgb;
using colorcore::RoiStats;

namespace rc {

// Mean of the statistics of one area over several frames
struct Engine::Acc {
  double r = 0, g = 0, b = 0, spread = 0;
  int frames = 0, count = 0, rejected = 0, total = 0;
  void add(const RoiStats &s) {
    total += s.total;
    rejected += s.rejected;
    if (!s.ok) return;
    r += s.linear.r;
    g += s.linear.g;
    b += s.linear.b;
    spread += s.spread;
    count += s.count;
    ++frames;
  }
  bool ok() const { return frames > 0; }
  Rgb mean() const {
    return frames ? Rgb{static_cast<float>(r / frames), static_cast<float>(g / frames), static_cast<float>(b / frames)}
                  : Rgb{};
  }
  float mean_spread() const { return frames ? static_cast<float>(spread / frames) : 0.0f; }
};

struct Engine::StationReading {
  Acc vial;
  std::vector<Acc> patches;
  int width = 0, height = 0;
};


bool Engine::frame_matches_(int w, int h, std::string &error) const {
  if (this->station_.frame_w && (w != this->station_.frame_w || h != this->station_.frame_h)) {
    error = "picture size changed (" + std::to_string(w) + "x" + std::to_string(h) + "): set up the station again";
    return false;
  }
  return true;
}

// Captures `frames` pictures with the station settings and reads the vial
// and the reference patches on each of them
bool Engine::read_station_(StationReading &sr, Jpeg *photo, std::string &error) {
  if (!this->station_.exposure.set) {
    error = "station not set up: exposure missing";
    return false;
  }
  this->camera_->lock(this->station_.exposure);
  this->camera_->light_on(true);
  sr.patches.assign(this->station_.patches.size(), Acc());
  const CircleRoi vial = this->station_.vial;
  const bool ok = this->camera_->capture(
      this->settings_->frames,
      [&](const ImageView &img) {
        sr.width = img.width;
        sr.height = img.height;
        if (vial.r > 0) sr.vial.add(colorcore::sample_circle(img, vial, this->station_.vial_inner));
        for (size_t i = 0; i < this->station_.patches.size(); ++i) {
          sr.patches[i].add(colorcore::sample_rect(img, this->station_.patches[i].roi));
        }
      },
      photo);
  this->camera_->light_off_later();
  if (!ok) {
    error = "camera capture failed";
    return false;
  }
  return this->frame_matches_(sr.width, sr.height, error);
}

// Reference patches seen now, paired by name with the ones of a calibration
void Engine::pair_patches_(const StationReading &sr, const Calibration &c, std::vector<Rgb> &now,
                           std::vector<Rgb> &ref, std::vector<std::string> *names) const {
  now.clear();
  ref.clear();
  for (size_t i = 0; i < this->station_.patches.size(); ++i) {
    if (!sr.patches[i].ok()) continue;
    for (const auto &p : c.vial_patches) {
      if (p.name == this->station_.patches[i].name) {
        now.push_back(sr.patches[i].mean());
        ref.push_back(p.rgb);
        if (names) names->push_back(p.name);
        break;
      }
    }
  }
}

namespace {
void colour(JsonObject o, const Rgb &c) { store::colour_to_json(o, c); }
}  // namespace


bool Engine::load_jpeg_file_(const std::string &path, const FrameCallback &fn, std::string &error) {
  size_t len = 0;
  uint8_t *buf = store::read_file(path, len);
  if (!buf) {
    error = "photo not found: " + path;
    return false;
  }
  const bool ok = decode(buf, len, this->settings_->swap_rb, fn);
  platform::big_free(buf);
  if (!ok) error = "cannot decode " + path;
  return ok;
}

namespace {

RoiStats sample_roi(const ImageView &img, JsonObjectConst roi, bool refine, JsonObject out) {
  const std::string type = roi["type"] | "rect";
  RoiStats st;
  if (type == "circle") {
    CircleRoi c{roi["cx"] | 0.0f, roi["cy"] | 0.0f, roi["r"] | 0.0f};
    st = colorcore::sample_circle(img, c, roi["inner"] | 0.6f);
    out["type"] = "circle";
    out["cx"] = c.cx;
    out["cy"] = c.cy;
    out["r"] = c.r;
  } else {
    RectRoi r = store::rect_from_json(roi);
    if (colorcore::clamp_rect(img, r)) {
      if (refine) r = colorcore::refine_rect(img, r, std::max(3, static_cast<int>(std::min(r.w, r.h) / 2)));
      st = colorcore::sample_rect(img, r);
    }
    out["type"] = "rect";
    store::rect_to_json(out, r);
  }
  out["ok"] = st.ok;
  out["spread"] = st.spread;
  out["count"] = st.count;
  out["rejected"] = st.rejected;
  if (st.ok) {
    store::rgb_to_json(out["rgb"].to<JsonArray>(), st.linear);
    colour(out["colour"].to<JsonObject>(), st.linear);
  }
  return st;
}

}  // namespace

void Engine::begin() {
  if (!store::load_station(this->station_)) this->station_ = Station();
}


bool Engine::snapshot(std::string &error) {
  if (this->station_.exposure.set) this->camera_->lock(this->station_.exposure);
  else this->camera_->auto_mode();
  this->camera_->light_on(true);
  const bool ok = this->camera_->capture(1, nullptr, &this->last_);
  this->camera_->light_off_later();
  if (!ok) error = "camera capture failed";
  return ok;
}

bool Engine::sample(const std::string &source, JsonArrayConst rois, bool refine, JsonArray out, std::string &error) {
  auto fn = [&](const ImageView &img) {
    for (JsonObjectConst roi : rois) sample_roi(img, roi, refine, out.add<JsonObject>());
  };
  if (source == "last") {
    if (!this->last_.data) {
      error = "no picture yet";
      return false;
    }
    if (!decode(this->last_.data, this->last_.len, this->settings_->swap_rb, fn)) {
      error = "cannot decode the last picture";
      return false;
    }
    return true;
  }
  const size_t colon = source.find(':');
  const std::string kind = source.substr(0, colon), test = colon == std::string::npos ? "" : source.substr(colon + 1);
  if (colon == std::string::npos || (kind != "card" && kind != "plate")) {
    error = "unknown source";
    return false;
  }
  return this->load_jpeg_file_(kind == "card" ? store::card_photo(test) : store::plate_photo(test), fn, error);
}

bool Engine::save_station(JsonObjectConst in, JsonObject out, std::string &error) {
  Station st = this->station_;
  JsonObjectConst v = in["vial"];
  if (v.isNull() || (v["r"] | 0.0f) <= 0) {
    error = "the vial circle is missing";
    return false;
  }
  st.vial = {v["cx"] | 0.0f, v["cy"] | 0.0f, v["r"] | 0.0f};
  st.vial_inner = clampf(v["inner"] | 0.6f, 0.2f, 0.95f);
  if (!in["white"].isNull()) st.white = store::rect_from_json(in["white"]);
  st.patches.clear();
  int index = 0;
  for (JsonObjectConst p : in["patches"].as<JsonArrayConst>()) {
    NamedRect n;
    n.name = p["name"] | "";
    if (n.name.empty()) n.name = "P" + std::to_string(++index);
    n.roi = store::rect_from_json(p);
    if (n.roi.w >= 2 && n.roi.h >= 2) st.patches.push_back(n);
  }
  st.frame_w = in["frame_w"] | this->station_.frame_w;
  st.frame_h = in["frame_h"] | this->station_.frame_h;
  if (!st.frame_w && this->last_.data) {
    st.frame_w = this->last_.width;
    st.frame_h = this->last_.height;
  }
  st.empty_set = false;
  st.empty_patches.clear();
  st.updated = platform::epoch();
  if (!store::save_station(st)) {
    error = "cannot write the station";
    return false;
  }
  this->station_ = st;
  st.to_json(out);
  // Calibrations whose patches no longer match the station
  JsonArray stale = out["calibrations_to_redo"].to<JsonArray>();
  for (const auto &id : store::calibrated_tests()) {
    Calibration c;
    if (!store::load_calibration(id, c)) continue;
    size_t matched = 0;
    for (const auto &p : st.patches) {
      for (const auto &q : c.vial_patches) matched += q.name == p.name;
    }
    if (matched < st.patches.size() || c.frame_w != st.frame_w) stale.add(id);
  }
  return true;
}

bool Engine::auto_expose(JsonObjectConst white, JsonObject out, std::string &error) {
  RectRoi w = store::rect_from_json(white);
  if (w.w < 4 || w.h < 4) {
    error = "draw the white zone first";
    return false;
  }
  // Searches the exposure that puts the white zone at the target level (8-bit
  // sRGB of the green channel) with the lowest gain
  const float target = 200.0f;
  std::string log;
  this->camera_->light_on(true);
  auto level_at = [&](int aec, int gain, float &level) {
    this->camera_->lock({aec, gain, true});
    RoiStats st;
    const bool ok = this->camera_->capture(1, [&](const ImageView &img) { st = colorcore::sample_rect(img, w); }, nullptr);
    if (!ok || st.total == 0) return false;
    // Clipped pixels count as saturated: the exposure is too long
    if (!st.ok || st.rejected * 2 > st.total) {
      level = 255;
    } else {
      level = 255.0f * colorcore::linear_to_srgb(st.linear.g);
    }
    log += "aec " + std::to_string(aec) + " gain " + std::to_string(gain) + " -> " + fixed(level, 1) + "\n";
    return true;
  };
  auto fail = [&]() {
    if (this->station_.exposure.set) this->camera_->lock(this->station_.exposure);
    this->camera_->light_off_later();
    error = "camera capture failed";
    return false;
  };
  int gain = 0, lo = 1, hi = 1200;
  float level = 0;
  // Too dark even at the longest exposure: raise the gain
  while (true) {
    if (!level_at(hi, gain, level)) return fail();
    if (level >= target || gain >= 30) break;
    gain = std::min(gain + 4, 30);
  }
  int best = hi;
  float best_level = level;
  for (int it = 0; it < 11 && lo <= hi; ++it) {
    const int mid = (lo + hi) / 2;
    if (!level_at(mid, gain, level)) return fail();
    if (std::fabs(level - target) < std::fabs(best_level - target)) {
      best = mid;
      best_level = level;
    }
    if (std::fabs(level - target) <= 2.0f) break;
    if (level < target) {
      lo = mid + 1;
    } else {
      hi = mid - 1;
    }
  }
  const Exposure e{best, gain, true};
  this->camera_->lock(e);
  log += "chosen aec " + std::to_string(best) + " gain " + std::to_string(gain) + " level " + fixed(best_level, 1);
  const bool changed = this->station_.exposure.set && (e.aec != this->station_.exposure.aec || e.gain != this->station_.exposure.gain);
  this->station_.exposure = e;
  this->station_.white = w;
  if (changed) {
    // Another exposure: the empty plate no longer looks the same
    this->station_.empty_set = false;
    this->station_.empty_patches.clear();
  }
  if (!this->station_.frame_w && this->last_.data) {
    this->station_.frame_w = this->last_.width;
    this->station_.frame_h = this->last_.height;
  }
  store::save_station(this->station_);
  this->camera_->capture(1, nullptr, &this->last_);
  this->camera_->light_off_later();
  out["aec"] = e.aec;
  out["gain"] = e.gain;
  out["log"] = log;
  out["recalibrate"] = changed && !store::calibrated_tests().empty();
  return true;
}

bool Engine::clear_exposure(std::string &error) {
  Station st = this->station_;
  st.exposure = Exposure();
  st.empty_set = false;
  st.empty_patches.clear();
  if (!store::save_station(st)) {
    error = "cannot write the station";
    return false;
  }
  this->station_ = st;
  this->camera_->auto_mode();
  return true;
}

bool Engine::cal_capture_card(const std::string &test, JsonObject out, std::string &error) {
  if (!this->catalog_->find(test)) {
    error = "unknown test " + test;
    return false;
  }
  if (!this->station_.exposure.set) {
    error = "set up the station (exposure) first";
    return false;
  }
  this->camera_->lock(this->station_.exposure);
  this->camera_->light_on(true);
  const bool ok = this->camera_->capture(1, nullptr, &this->last_);
  this->camera_->light_off_later();
  if (!ok) {
    error = "camera capture failed";
    return false;
  }
  if (!this->frame_matches_(this->last_.width, this->last_.height, error)) return false;
  if (!store::write_file(store::card_photo(test), this->last_.data, this->last_.len)) {
    error = "cannot store the photo (filesystem full?)";
    return false;
  }
  out["width"] = this->last_.width;
  out["height"] = this->last_.height;
  out["photo"] = "/api/photo/card?test=" + test;
  return true;
}

bool Engine::cal_save_card(const std::string &test, JsonObjectConst in, JsonObject out, std::string &error) {
  const TestDef *def = this->catalog_->find(test);
  if (!def) {
    error = "unknown test " + test;
    return false;
  }
  JsonArrayConst swatches = in["swatches"];
  if (swatches.size() < 2) {
    error = "place at least two swatches";
    return false;
  }
  const bool refine = in["refine"] | true;

  Calibration c;
  c.test_id = test;
  c.brand = def->brand;
  c.name = def->name;
  c.parameter = def->parameter;
  c.unit = def->unit;
  c.exposure = this->station_.exposure;
  c.frame_w = this->station_.frame_w;
  c.frame_h = this->station_.frame_h;
  c.created = platform::epoch();
  if (!in["ui"].isNull()) serializeJson(in["ui"], c.ui);

  bool decoded = this->load_jpeg_file_(
      store::card_photo(test),
      [&](const ImageView &img) {
        for (JsonObjectConst sw : swatches) {
          CalSwatch s;
          s.value = sw["value"] | 0.0f;
          double r = 0, g = 0, b = 0, spread = 0;
          int n = 0;
          for (JsonObjectConst a : sw["areas"].as<JsonArrayConst>()) {
            RectRoi roi = store::rect_from_json(a);
            if (!colorcore::clamp_rect(img, roi)) continue;
            if (refine) roi = colorcore::refine_rect(img, roi, std::max(3, static_cast<int>(std::min(roi.w, roi.h) / 2)));
            const RoiStats st = colorcore::sample_rect(img, roi);
            if (!st.ok) continue;
            s.areas.push_back(roi);
            // Weight by the pixels read, so that a small area counts less
            r += st.linear.r * st.count;
            g += st.linear.g * st.count;
            b += st.linear.b * st.count;
            spread += st.spread * st.count;
            n += st.count;
          }
          if (n == 0) continue;
          s.rgb = {static_cast<float>(r / n), static_cast<float>(g / n), static_cast<float>(b / n)};
          s.spread = static_cast<float>(spread / n);
          c.swatches.push_back(s);
        }
        for (JsonObjectConst p : in["card_patches"].as<JsonArrayConst>()) {
          ColourPoint cp;
          cp.name = p["name"] | "";
          cp.roi = store::rect_from_json(p);
          if (!colorcore::clamp_rect(img, cp.roi)) continue;
          const RoiStats st = colorcore::sample_rect(img, cp.roi);
          if (!st.ok) continue;
          cp.rgb = st.linear;
          cp.at = c.created;
          c.card_patches.push_back(cp);
        }
      },
      error);
  if (!decoded) return false;
  if (c.swatches.size() < 2) {
    error = "fewer than two swatches could be read";
    return false;
  }
  std::sort(c.swatches.begin(), c.swatches.end(),
            [](const CalSwatch &a, const CalSwatch &b) { return a.value < b.value; });
  c.min_step = colorcore::min_step_de(c.scale());

  // Card patches of the previous calibration: how much the card changed
  Calibration old;
  if (store::load_calibration(test, old)) {
    JsonArray fade = out["card_patch_change"].to<JsonArray>();
    for (const auto &p : c.card_patches) {
      for (const auto &q : old.card_patches) {
        if (q.name != p.name) continue;
        JsonObject f = fade.add<JsonObject>();
        f["name"] = p.name;
        f["de"] = fixed(colorcore::delta_e2000(colorcore::linear_to_lab(p.rgb), colorcore::linear_to_lab(q.rgb)), 2);
      }
    }
    // Swatches changed since last time (card faded, light changed)
    JsonArray sw_change = out["swatch_change"].to<JsonArray>();
    for (const auto &s : c.swatches) {
      for (const auto &q : old.swatches) {
        if (q.value != s.value) continue;
        JsonObject f = sw_change.add<JsonObject>();
        f["value"] = s.value;
        f["de"] = fixed(colorcore::delta_e2000(colorcore::linear_to_lab(s.rgb), colorcore::linear_to_lab(q.rgb)), 2);
      }
    }
    if (!old.vial_points.empty()) out["vial_points_dropped"] = old.vial_points.size();
  }
  c.complete = false;
  if (!store::save_calibration(c)) {
    error = "cannot write the calibration";
    return false;
  }
  c.to_json(out["calibration"].to<JsonObject>());
  out["min_step"] = fixed(c.min_step, 2);
  // Below about 2, two consecutive swatches look the same to the camera
  if (c.min_step < 2.0f) out["warning"] = "two consecutive swatches are almost identical for the camera";
  return true;
}

bool Engine::cal_capture_plate(const std::string &test, JsonObject out, std::string &error) {
  Calibration c;
  if (!store::load_calibration(test, c) || c.swatches.size() < 2) {
    error = "read the card first";
    return false;
  }
  if (!this->station_.valid()) {
    error = "station not set up";
    return false;
  }
  StationReading sr;
  if (!this->read_station_(sr, &this->last_, error)) return false;
  c.vial_patches.clear();
  for (size_t i = 0; i < this->station_.patches.size(); ++i) {
    if (!sr.patches[i].ok()) {
      error = "patch " + this->station_.patches[i].name + " cannot be read (hidden or overexposed)";
      return false;
    }
    ColourPoint p;
    p.name = this->station_.patches[i].name;
    p.roi = this->station_.patches[i].roi;
    p.rgb = sr.patches[i].mean();
    p.at = platform::epoch();
    c.vial_patches.push_back(p);
  }
  c.exposure = this->station_.exposure;
  c.frame_w = sr.width;
  c.frame_h = sr.height;
  c.complete = true;
  store::write_file(store::plate_photo(test), this->last_.data, this->last_.len);
  if (!store::save_calibration(c)) {
    error = "cannot write the calibration";
    return false;
  }
  // The plate is empty now: what the vial area looks like without a vial
  if (sr.vial.ok()) {
    this->station_.empty = sr.vial.mean();
    this->station_.empty_set = true;
    this->station_.empty_patches.clear();
    for (const auto &patch : sr.patches) this->station_.empty_patches.push_back(patch.mean());
    store::save_station(this->station_);
  }
  const int archived = archive::add_calibration(c);
  if (archived > 0) out["archive_seq"] = archived;
  c.to_json(out["calibration"].to<JsonObject>());
  if (c.vial_patches.empty()) out["warning"] = "no reference patch on the vial plate: light drift will not be corrected";
  // The empty vial area should look like the white plate
  if (sr.vial.ok()) colour(out["empty_vial_area"].to<JsonObject>(), sr.vial.mean());
  return true;
}

bool Engine::cal_add_vial_point(const std::string &test, float value, JsonObject out, std::string &error) {
  Calibration c;
  if (!store::load_calibration(test, c) || !c.complete) {
    error = "calibrate the card first";
    return false;
  }
  StationReading sr;
  if (!this->read_station_(sr, &this->last_, error)) return false;
  if (!sr.vial.ok()) {
    error = "the vial area cannot be read";
    return false;
  }
  std::vector<Rgb> now, ref;
  this->pair_patches_(sr, c, now, ref, nullptr);
  const colorcore::FitResult fit = colorcore::fit_correction(now, ref);
  if (!fit.ok) {
    error = "the light changed too much since the calibration";
    return false;
  }
  ColourPoint p;
  p.value = value;
  p.rgb = fit.correction.apply(sr.vial.mean());
  p.at = platform::epoch();
  c.vial_points.erase(std::remove_if(c.vial_points.begin(), c.vial_points.end(),
                                     [&](const ColourPoint &q) { return std::fabs(q.value - value) < 1e-6f; }),
                      c.vial_points.end());
  c.vial_points.push_back(p);
  std::sort(c.vial_points.begin(), c.vial_points.end(),
            [](const ColourPoint &a, const ColourPoint &b) { return a.value < b.value; });
  if (c.vial_points.size() >= 2) c.min_step = colorcore::min_step_de(c.scale());
  if (!store::save_calibration(c)) {
    error = "cannot write the calibration";
    return false;
  }
  c.to_json(out["calibration"].to<JsonObject>());
  // Where the vial of known value falls on the card scale
  std::vector<colorcore::Swatch> card;
  for (const auto &s : c.swatches) card.push_back({s.value, colorcore::linear_to_lab(s.rgb)});
  const colorcore::ScaleReading r = colorcore::read_scale(card, colorcore::linear_to_lab(p.rgb));
  out["card_reading"] = fixed(r.value);
  out["card_residual"] = fixed(r.residual, 2);
  return true;
}

bool Engine::cal_clear_vial_points(const std::string &test, std::string &error) {
  Calibration c;
  if (!store::load_calibration(test, c)) {
    error = "no calibration";
    return false;
  }
  c.vial_points.clear();
  c.min_step = colorcore::min_step_de(c.scale());
  return store::save_calibration(c);
}


// ------------------------------------------------------------------- measurement

// A measurement between the picture and its final result
struct Engine::Pending {
  StationReading sr;
  Jpeg photo;
  std::vector<Calibration> cals;
  std::vector<colorcore::MeasureResult> results;
  std::vector<std::vector<std::string>> names;  // patches paired, per calibration
  std::vector<int> candidates;                  // indexes of `cals` the colour fits
  bool automatic = false;
  uint32_t time = 0;
  uint64_t ms = 0;
  // Second reading, to tell a reaction that is still going on
  bool rechecked = false;
  float recheck_de = 0;
};

int Engine::wait_s_(const std::string &test) const {
  const auto it = this->settings_->wait_s.find(test);
  if (it != this->settings_->wait_s.end())
    return it->second;
  const TestDef *def = this->catalog_->find(test);
  return def != nullptr ? def->reaction_s : 0;
}

void Engine::candidates_json_(const Pending &p, JsonArray out) const {
  for (size_t i = 0; i < p.cals.size(); ++i) {
    JsonObject c = out.add<JsonObject>();
    c["test"] = p.cals[i].test_id;
    c["name"] = p.cals[i].name;
    c["parameter"] = p.cals[i].parameter;
    c["unit"] = p.cals[i].unit;
    c["value"] = serialized(fixed(p.results[i].reading.value));
    c["residual"] = serialized(fixed(p.results[i].reading.residual, 2));
    c["status"] = colorcore::status_name(p.results[i].status);
    c["possible"] = std::find(p.candidates.begin(), p.candidates.end(), static_cast<int>(i)) != p.candidates.end();
  }
}

// True when the vial area looks like the empty plate did: no vial was put in.
// The reference patches cancel what the light has drifted since.
bool Engine::looks_empty_(const StationReading &sr) const {
  if (this->settings_->empty_de <= 0 || !this->station_.empty_set) return false;
  Rgb seen = sr.vial.mean();
  double gain[3] = {0, 0, 0};
  int n = 0;
  for (size_t i = 0; i < sr.patches.size() && i < this->station_.empty_patches.size(); ++i) {
    if (!sr.patches[i].ok()) continue;
    const Rgb now = sr.patches[i].mean(), ref = this->station_.empty_patches[i];
    if (now.r < 1e-4f || now.g < 1e-4f || now.b < 1e-4f) continue;
    gain[0] += ref.r / now.r;
    gain[1] += ref.g / now.g;
    gain[2] += ref.b / now.b;
    ++n;
  }
  if (n > 0) {
    seen = {static_cast<float>(seen.r * gain[0] / n), static_cast<float>(seen.g * gain[1] / n),
            static_cast<float>(seen.b * gain[2] / n)};
  }
  return colorcore::delta_e2000(colorcore::linear_to_lab(seen), colorcore::linear_to_lab(this->station_.empty)) <
         this->settings_->empty_de;
}

bool Engine::measure(const std::string &test, JsonObject out, std::string &error) {
  this->pending_.reset();
  if (!this->station_.valid()) {
    error = "station not set up";
    return false;
  }
  auto p = std::make_shared<Pending>();
  p->automatic = test.empty() || test == "auto";
  if (p->automatic) {
    for (const auto &id : store::calibrated_tests()) {
      Calibration c;
      if (store::load_calibration(id, c)) p->cals.push_back(c);
    }
  } else {
    Calibration c;
    if (store::load_calibration(test, c) && c.complete) p->cals.push_back(c);
  }
  if (p->cals.empty()) {
    error = p->automatic ? "no calibrated test" : "test " + test + " is not calibrated";
    return false;
  }
  if (!this->read_station_(p->sr, &p->photo, error)) return false;
  if (!p->sr.vial.ok()) {
    error = "the vial area cannot be read (overexposed?)";
    return false;
  }
  if (this->looks_empty_(p->sr)) {
    error = "no vial in the chamber";
    return false;
  }
  if (this->settings_->stability_s > 0) {
    // Is the reaction finished? The colour is read again a little later: the
    // second reading is the one that counts, the difference tells if it moves
    platform::sleep_ms(static_cast<uint32_t>(this->settings_->stability_s) * 1000u);
    StationReading again;
    Jpeg photo;
    if (!this->read_station_(again, &photo, error)) return false;
    if (!again.vial.ok()) {
      error = "the vial area cannot be read (overexposed?)";
      return false;
    }
    p->rechecked = true;
    p->recheck_de = colorcore::delta_e2000(colorcore::linear_to_lab(p->sr.vial.mean()),
                                           colorcore::linear_to_lab(again.vial.mean()));
    p->sr = again;
    p->photo.assign(photo.data, photo.len, photo.width, photo.height);
  }
  p->time = platform::epoch();
  p->ms = platform::millis64();

  // The vial is read on every chart, each with its own drift correction
  std::vector<std::string> ids;
  p->names.resize(p->cals.size());
  for (size_t i = 0; i < p->cals.size(); ++i) {
    const std::vector<colorcore::Swatch> scale = p->cals[i].scale();
    colorcore::MeasureInput in;
    in.vial = p->sr.vial.mean();
    in.vial_spread = p->sr.vial.mean_spread();
    in.swatches = &scale;
    this->pair_patches_(p->sr, p->cals[i], in.patches_now, in.patches_ref, &p->names[i]);
    p->results.push_back(colorcore::measure(in, this->settings_->thresholds));
    ids.push_back(p->cals[i].test_id);
  }

  if (!p->automatic) {
    p->candidates = {0};
    this->finalize_(*p, 0, "fixed", out);
    return true;
  }
  const colorcore::Narrowed n =
      colorcore::narrow_tests(p->results, this->settings_->identify_margin, this->settings_->thresholds.residual_max);
  if (n.best < 0) {
    error = "no chart could be read";
    return false;
  }
  p->candidates = n.candidates;
  if (n.candidates.empty()) {
    // The colour fits no chart: the closest one is reported, as an error
    this->finalize_(*p, n.best, "closest", out);
    return true;
  }
  if (n.candidates.size() == 1) {
    this->finalize_(*p, n.candidates[0], "colour", out);
    return true;
  }
  // Several tests have this colour (nitrite and nitrate...): the vial that
  // was waiting on a reaction timer tells which one it is
  const std::vector<std::string> ready = this->ready_tests_ ? this->ready_tests_() : std::vector<std::string>();
  const int chosen = colorcore::resolve_candidates(n.candidates, ids, ready);
  if (chosen >= 0) {
    this->finalize_(*p, chosen, "timer", out);
    return true;
  }
  out["choose"] = true;
  out["time"] = p->time;
  this->candidates_json_(*p, out["candidates"].to<JsonArray>());
  colour(out["vial"]["seen"].to<JsonObject>(), p->sr.vial.mean());
  this->pending_ = p;
  return true;
}

bool Engine::choose(const std::string &test, JsonObject out, std::string &error) {
  if (this->pending_ == nullptr) {
    error = "no measurement is waiting for a choice";
    return false;
  }
  const std::shared_ptr<Pending> p = this->pending_;
  for (int c : p->candidates) {
    if (p->cals[c].test_id == test) {
      this->pending_.reset();
      this->finalize_(*p, c, "user", out);
      return true;
    }
  }
  error = "test " + test + " is not one of the possible tests";
  return false;
}

void Engine::discard() { this->pending_.reset(); }

void Engine::finalize_(Pending &p, int index, const char *how, JsonObject out) {
  const Calibration &cal = p.cals[index];
  const colorcore::MeasureResult &res = p.results[index];
  const StationReading &sr = p.sr;

  std::vector<std::string> reasons = res.reasons;
  colorcore::Status status = res.status;
  auto raise = [&](colorcore::Status s, const char *reason) {
    reasons.emplace_back(reason);
    if (static_cast<int>(s) > static_cast<int>(status)) status = s;
  };
  if (cal.exposure.aec != this->station_.exposure.aec || cal.exposure.gain != this->station_.exposure.gain)
    raise(colorcore::Status::kWarning, "exposure_changed");
  if (res.drift.patches < static_cast<int>(this->station_.patches.size()))
    raise(colorcore::Status::kWarning, "patches_missing");
  if (p.rechecked && p.recheck_de > this->settings_->stability_de)
    raise(colorcore::Status::kWarning, "colour_still_changing");

  const TestDef *def = this->catalog_->find(cal.test_id);
  out["time"] = p.time;
  out["time_valid"] = p.time != 0;
  out["uptime_ms"] = p.ms;
  out["mode"] = p.automatic ? "auto" : "fixed";
  // How the test was found: fixed, colour, timer (the vial that was waiting), user, closest
  out["chosen_by"] = how;
  out["test"] = cal.test_id;
  out["brand"] = cal.brand;
  out["name"] = cal.name;
  out["label"] = def != nullptr ? def->label : cal.parameter;
  out["parameter"] = cal.parameter;
  out["unit"] = cal.unit;
  out["value"] = serialized(fixed(res.reading.value));
  out["status"] = colorcore::status_name(status);
  JsonArray rs = out["reasons"].to<JsonArray>();
  for (const auto &r : reasons) rs.add(r);
  out["scale_source"] = cal.scale_source();

  JsonObject rd = out["reading"].to<JsonObject>();
  rd["residual"] = serialized(fixed(res.reading.residual, 2));
  rd["segment"] = res.reading.segment;
  rd["t"] = serialized(fixed(res.reading.t, 3));
  rd["value_per_de"] = serialized(fixed(res.reading.value_per_de, 4));
  rd["nearest_value"] = res.reading.nearest_swatch_value;
  rd["nearest_de"] = serialized(fixed(res.reading.nearest_swatch_de, 2));
  rd["below_range"] = res.reading.below_range;
  rd["above_range"] = res.reading.above_range;
  rd["ambiguous"] = res.reading.ambiguous;
  rd["min_step"] = serialized(fixed(cal.min_step, 2));

  JsonObject vial = out["vial"].to<JsonObject>();
  colour(vial["seen"].to<JsonObject>(), sr.vial.mean());
  colour(vial["corrected"].to<JsonObject>(), res.vial_corrected);
  vial["spread"] = serialized(fixed(sr.vial.mean_spread(), 4));
  vial["pixels"] = sr.vial.count;
  vial["clipped"] = sr.vial.rejected;
  vial["read"] = sr.vial.total;

  JsonObject drift = out["drift"].to<JsonObject>();
  drift["patches"] = res.drift.patches;
  drift["mean_before"] = serialized(fixed(res.drift.mean_before, 2));
  drift["max_before"] = serialized(fixed(res.drift.max_before, 2));
  drift["mean_after"] = serialized(fixed(res.drift.mean_after, 2));
  drift["max_after"] = serialized(fixed(res.drift.max_after, 2));
  drift["model"] = res.correction.model == colorcore::Correction::kMatrix
                       ? "matrix"
                       : (res.correction.model == colorcore::Correction::kDiagonal ? "gains" : "none");
  JsonArray patches = drift["detail"].to<JsonArray>();
  {
    std::vector<Rgb> now, ref;
    this->pair_patches_(sr, cal, now, ref, nullptr);
    for (size_t i = 0; i < now.size(); ++i) {
      JsonObject po = patches.add<JsonObject>();
      po["name"] = p.names[index][i];
      po["now"] = colorcore::to_hex(now[i]);
      po["ref"] = colorcore::to_hex(ref[i]);
      po["de"] = serialized(
          fixed(colorcore::delta_e2000(colorcore::linear_to_lab(now[i]), colorcore::linear_to_lab(ref[i])), 2));
    }
  }
  this->candidates_json_(p, out["candidates"].to<JsonArray>());
  if (p.rechecked) {
    JsonObject st = out["stability"].to<JsonObject>();
    st["wait_s"] = this->settings_->stability_s;
    st["de"] = serialized(fixed(p.recheck_de, 2));
    st["stable"] = p.recheck_de <= this->settings_->stability_de;
  }
  out["exposure"]["aec"] = this->station_.exposure.aec;
  out["exposure"]["gain"] = this->station_.exposure.gain;
  out["frames"] = this->settings_->frames;

  // The value before, as this device remembers it: the trend is known even
  // without Home Assistant (whose own history takes over when it answers)
  if (status != colorcore::Status::kError) {
    float before = 0;
    uint32_t before_time = 0;
    if (store::last_value(cal.parameter, before, before_time)) {
      JsonObject prev = out["previous"].to<JsonObject>();
      prev["value"] = serialized(fixed(before));
      prev["time"] = before_time;
    }
  }

  // Where the value goes (Home Assistant, the waiting list...)
  JsonObject sent = out["sent"].to<JsonObject>();
  if (this->on_result_) {
    this->on_result_(out, sent);
  } else {
    sent["done"] = false;
    sent["why"] = "no destination";
  }

  JsonDocument summary;
  for (const char *k : {"time", "test", "name", "label", "parameter", "unit", "value", "status"}) summary[k] = out[k];
  summary["sent"] = sent["done"] | false;
  summary["queued"] = sent["queued"] | false;
  store::add_result(summary.as<JsonObjectConst>());
  const int seq = store::add_debug(p.photo, out, this->settings_->debug_keep);
  if (seq > 0) out["debug_seq"] = seq;
  // Memory card: the last measurements of each test, with their photo
  const int kept = archive::add_measurement(cal.test_id, p.photo, out, this->settings_->archive_keep);
  if (kept > 0) out["archive_seq"] = kept;
  // The picture of the measurement becomes the last picture of the page
  if (p.photo.data != nullptr) this->last_.assign(p.photo.data, p.photo.len, p.photo.width, p.photo.height);
}

}  // namespace rc
