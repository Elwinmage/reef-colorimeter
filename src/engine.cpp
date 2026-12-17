#include "engine.h"

#include <esp_heap_caps.h>

#include <algorithm>
#include <cmath>

#include "analysis.h"
#include "catalog.h"
#include "config.h"
#include "display.h"
#include "ha.h"
#include "net.h"

using colorcore::CircleRoi;
using colorcore::ImageView;
using colorcore::Lab;
using colorcore::RectRoi;
using colorcore::Rgb;
using colorcore::RoiStats;

namespace engine {

namespace {

Station s_station;
Jpeg s_last;
bool s_busy = false;

struct BusyGuard {
  BusyGuard() { s_busy = true; }
  ~BusyGuard() { s_busy = false; }
};

// Mean of the statistics of one area over several frames
struct Acc {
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

struct StationReading {
  Acc vial;
  std::vector<Acc> patches;
  int width = 0, height = 0;
};

uint32_t now_or_uptime() { return net::time_valid() ? net::now() : millis() / 1000; }

bool frame_matches(int w, int h, String &error) {
  if (s_station.frame_w && (w != s_station.frame_w || h != s_station.frame_h)) {
    error = "picture size changed (" + String(w) + "x" + String(h) + "): set up the station again";
    return false;
  }
  return true;
}

// Captures `frames` pictures with the station settings and reads the vial
// and the reference patches on each of them
bool read_station(StationReading &sr, Jpeg *photo, String &error) {
  if (!s_station.exposure.set) {
    error = "station not set up: exposure missing";
    return false;
  }
  camera::lock(s_station.exposure);
  camera::light_on(true);
  sr.patches.assign(s_station.patches.size(), Acc());
  const CircleRoi vial = s_station.vial;
  const bool ok = camera::capture(
      g_config.frames,
      [&](const ImageView &img) {
        sr.width = img.width;
        sr.height = img.height;
        if (vial.r > 0) sr.vial.add(colorcore::sample_circle(img, vial, s_station.vial_inner));
        for (size_t i = 0; i < s_station.patches.size(); ++i) {
          sr.patches[i].add(colorcore::sample_rect(img, s_station.patches[i].roi));
        }
      },
      photo);
  camera::light_off_later();
  if (!ok) {
    error = "camera capture failed";
    return false;
  }
  return frame_matches(sr.width, sr.height, error);
}

// Reference patches seen now, paired by name with the ones of a calibration
void pair_patches(const StationReading &sr, const Calibration &c, std::vector<Rgb> &now, std::vector<Rgb> &ref,
                  std::vector<String> *names = nullptr) {
  now.clear();
  ref.clear();
  for (size_t i = 0; i < s_station.patches.size(); ++i) {
    if (!sr.patches[i].ok()) continue;
    for (const auto &p : c.vial_patches) {
      if (p.name == s_station.patches[i].name) {
        now.push_back(sr.patches[i].mean());
        ref.push_back(p.rgb);
        if (names) names->push_back(p.name);
        break;
      }
    }
  }
}

void colour(JsonObject o, const Rgb &c) { store::colour_to_json(o, c); }

String fixed(float v, int decimals = 3) { return String(v, decimals); }

bool load_jpeg_file(const String &path, const std::function<void(const ImageView &)> &fn, String &error) {
  size_t len = 0;
  uint8_t *buf = store::read_file(path, len);
  if (!buf) {
    error = "photo not found: " + path;
    return false;
  }
  const bool ok = camera::decode(buf, len, fn);
  heap_caps_free(buf);
  if (!ok) error = "cannot decode " + path;
  return ok;
}

RoiStats sample_roi(const ImageView &img, JsonObjectConst roi, bool refine, JsonObject out) {
  const String type = roi["type"] | "rect";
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

void begin() {
  if (!store::load_station(s_station)) s_station = Station();
}

bool busy() { return s_busy; }
const Station &station() { return s_station; }
const Jpeg &last_frame() { return s_last; }

bool snapshot(String &error) {
  BusyGuard guard;
  if (s_station.exposure.set) camera::lock(s_station.exposure);
  else camera::auto_mode();
  camera::light_on(true);
  const bool ok = camera::capture(1, nullptr, &s_last);
  camera::light_off_later();
  if (!ok) error = "camera capture failed";
  return ok;
}

bool sample(const String &source, JsonArrayConst rois, bool refine, JsonArray out, String &error) {
  BusyGuard guard;
  auto fn = [&](const ImageView &img) {
    for (JsonObjectConst roi : rois) sample_roi(img, roi, refine, out.add<JsonObject>());
  };
  if (source == "last") {
    if (!s_last.data) {
      error = "no picture yet";
      return false;
    }
    if (!camera::decode(s_last.data, s_last.len, fn)) {
      error = "cannot decode the last picture";
      return false;
    }
    return true;
  }
  const int colon = source.indexOf(':');
  const String kind = source.substring(0, colon), test = source.substring(colon + 1);
  if (colon < 0 || (kind != "card" && kind != "plate")) {
    error = "unknown source";
    return false;
  }
  return load_jpeg_file(kind == "card" ? store::card_photo_path(test) : store::plate_photo_path(test), fn, error);
}

bool save_station(JsonObjectConst in, JsonObject out, String &error) {
  Station st = s_station;
  JsonObjectConst v = in["vial"];
  if (v.isNull() || (v["r"] | 0.0f) <= 0) {
    error = "the vial circle is missing";
    return false;
  }
  st.vial = {v["cx"] | 0.0f, v["cy"] | 0.0f, v["r"] | 0.0f};
  st.vial_inner = constrain(v["inner"] | 0.6f, 0.2f, 0.95f);
  if (!in["white"].isNull()) st.white = store::rect_from_json(in["white"]);
  st.patches.clear();
  int index = 0;
  for (JsonObjectConst p : in["patches"].as<JsonArrayConst>()) {
    NamedRect n;
    n.name = p["name"] | "";
    if (n.name.isEmpty()) n.name = "P" + String(++index);
    n.roi = store::rect_from_json(p);
    if (n.roi.w >= 2 && n.roi.h >= 2) st.patches.push_back(n);
  }
  st.frame_w = in["frame_w"] | s_station.frame_w;
  st.frame_h = in["frame_h"] | s_station.frame_h;
  if (!st.frame_w && s_last.data) {
    st.frame_w = s_last.width;
    st.frame_h = s_last.height;
  }
  st.updated = now_or_uptime();
  if (!store::save_station(st)) {
    error = "cannot write the station";
    return false;
  }
  s_station = st;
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

bool auto_expose(JsonObjectConst white, JsonObject out, String &error) {
  BusyGuard guard;
  RectRoi w = store::rect_from_json(white);
  if (w.w < 4 || w.h < 4) {
    error = "draw the white zone first";
    return false;
  }
  Exposure e;
  String log;
  if (!camera::auto_expose(w, 200, e, log)) {
    error = "camera capture failed";
    return false;
  }
  const bool changed = s_station.exposure.set && (e.aec != s_station.exposure.aec || e.gain != s_station.exposure.gain);
  s_station.exposure = e;
  s_station.white = w;
  if (!s_station.frame_w && s_last.data) {
    s_station.frame_w = s_last.width;
    s_station.frame_h = s_last.height;
  }
  store::save_station(s_station);
  camera::capture(1, nullptr, &s_last);
  out["aec"] = e.aec;
  out["gain"] = e.gain;
  out["log"] = log;
  out["recalibrate"] = changed && !store::calibrated_tests().empty();
  return true;
}

bool cal_capture_card(const String &test, JsonObject out, String &error) {
  BusyGuard guard;
  if (!catalog::find(test)) {
    error = "unknown test " + test;
    return false;
  }
  if (!s_station.exposure.set) {
    error = "set up the station (exposure) first";
    return false;
  }
  camera::lock(s_station.exposure);
  camera::light_on(true);
  const bool ok = camera::capture(1, nullptr, &s_last);
  camera::light_off_later();
  if (!ok) {
    error = "camera capture failed";
    return false;
  }
  if (!frame_matches(s_last.width, s_last.height, error)) return false;
  if (!store::write_file(store::card_photo_path(test), s_last.data, s_last.len)) {
    error = "cannot store the photo (filesystem full?)";
    return false;
  }
  out["width"] = s_last.width;
  out["height"] = s_last.height;
  out["photo"] = "/api/photo/card?test=" + test;
  return true;
}

bool cal_save_card(const String &test, JsonObjectConst in, JsonObject out, String &error) {
  BusyGuard guard;
  const TestDef *def = catalog::find(test);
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
  c.exposure = s_station.exposure;
  c.frame_w = s_station.frame_w;
  c.frame_h = s_station.frame_h;
  c.created = now_or_uptime();
  if (!in["ui"].isNull()) serializeJson(in["ui"], c.ui);

  bool decoded = load_jpeg_file(
      store::card_photo_path(test),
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

bool cal_capture_plate(const String &test, JsonObject out, String &error) {
  BusyGuard guard;
  Calibration c;
  if (!store::load_calibration(test, c) || c.swatches.size() < 2) {
    error = "read the card first";
    return false;
  }
  if (!s_station.valid()) {
    error = "station not set up";
    return false;
  }
  StationReading sr;
  if (!read_station(sr, &s_last, error)) return false;
  c.vial_patches.clear();
  for (size_t i = 0; i < s_station.patches.size(); ++i) {
    if (!sr.patches[i].ok()) {
      error = "patch " + s_station.patches[i].name + " cannot be read (hidden or overexposed)";
      return false;
    }
    ColourPoint p;
    p.name = s_station.patches[i].name;
    p.roi = s_station.patches[i].roi;
    p.rgb = sr.patches[i].mean();
    p.at = now_or_uptime();
    c.vial_patches.push_back(p);
  }
  c.exposure = s_station.exposure;
  c.frame_w = sr.width;
  c.frame_h = sr.height;
  c.complete = true;
  store::write_file(store::plate_photo_path(test), s_last.data, s_last.len);
  if (!store::save_calibration(c)) {
    error = "cannot write the calibration";
    return false;
  }
  c.to_json(out["calibration"].to<JsonObject>());
  if (c.vial_patches.empty()) out["warning"] = "no reference patch on the vial plate: light drift will not be corrected";
  // The empty vial area should look like the white plate
  if (sr.vial.ok()) colour(out["empty_vial_area"].to<JsonObject>(), sr.vial.mean());
  return true;
}

bool cal_add_vial_point(const String &test, float value, JsonObject out, String &error) {
  BusyGuard guard;
  Calibration c;
  if (!store::load_calibration(test, c) || !c.complete) {
    error = "calibrate the card first";
    return false;
  }
  StationReading sr;
  if (!read_station(sr, &s_last, error)) return false;
  if (!sr.vial.ok()) {
    error = "the vial area cannot be read";
    return false;
  }
  std::vector<Rgb> now, ref;
  pair_patches(sr, c, now, ref);
  const colorcore::FitResult fit = colorcore::fit_correction(now, ref);
  if (!fit.ok) {
    error = "the light changed too much since the calibration";
    return false;
  }
  ColourPoint p;
  p.value = value;
  p.rgb = fit.correction.apply(sr.vial.mean());
  p.at = now_or_uptime();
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

bool cal_clear_vial_points(const String &test, String &error) {
  Calibration c;
  if (!store::load_calibration(test, c)) {
    error = "no calibration";
    return false;
  }
  c.vial_points.clear();
  c.min_step = colorcore::min_step_de(c.scale());
  return store::save_calibration(c);
}

bool measure(const String &test, bool send, JsonObject out, String &error) {
  BusyGuard guard;
  if (!s_station.valid()) {
    error = "station not set up";
    return false;
  }
  // Calibrations to read the vial on
  std::vector<Calibration> cals;
  const bool automatic = test.isEmpty() || test == "auto";
  if (automatic) {
    for (const auto &id : store::calibrated_tests()) {
      Calibration c;
      if (store::load_calibration(id, c)) cals.push_back(c);
    }
  } else {
    Calibration c;
    if (store::load_calibration(test, c) && c.complete) cals.push_back(c);
  }
  if (cals.empty()) {
    error = automatic ? "no calibrated test" : "test " + test + " is not calibrated";
    return false;
  }

  display::status("Measuring...");
  StationReading sr;
  Jpeg photo;
  if (!read_station(sr, &photo, error)) {
    display::status(error);
    return false;
  }
  if (!sr.vial.ok()) {
    error = "the vial area cannot be read (overexposed?)";
    display::status(error);
    return false;
  }

  std::vector<colorcore::MeasureResult> results;
  std::vector<std::vector<colorcore::Swatch>> scales(cals.size());
  std::vector<std::vector<String>> names(cals.size());
  for (size_t i = 0; i < cals.size(); ++i) {
    scales[i] = cals[i].scale();
    colorcore::MeasureInput in;
    in.vial = sr.vial.mean();
    in.vial_spread = sr.vial.mean_spread();
    in.swatches = &scales[i];
    pair_patches(sr, cals[i], in.patches_now, in.patches_ref, &names[i]);
    results.push_back(colorcore::measure(in, g_config.thresholds));
  }
  const colorcore::Pick pick = automatic ? colorcore::pick_test(results, g_config.identify_margin,
                                                                g_config.thresholds.residual_max)
                                         : colorcore::Pick{0, -1, true};
  if (pick.best < 0) {
    error = "no chart could be read";
    return false;
  }
  const Calibration &cal = cals[pick.best];
  colorcore::MeasureResult res = results[pick.best];
  std::vector<String> reasons;
  for (const auto &r : res.reasons) reasons.push_back(r.c_str());
  colorcore::Status status = res.status;
  auto raise = [&](colorcore::Status s, const char *reason) {
    reasons.push_back(reason);
    if (static_cast<int>(s) > static_cast<int>(status)) status = s;
  };
  if (automatic && !pick.confident) raise(colorcore::Status::kWarning, "test_uncertain");
  if (cal.exposure.aec != s_station.exposure.aec || cal.exposure.gain != s_station.exposure.gain) {
    raise(colorcore::Status::kWarning, "exposure_changed");
  }
  if (res.drift.patches < static_cast<int>(s_station.patches.size())) {
    raise(colorcore::Status::kWarning, "patches_missing");
  }

  // ------------------------------------------------------------ result
  const uint32_t t = now_or_uptime();
  out["time"] = t;
  out["time_valid"] = net::time_valid();
  out["mode"] = automatic ? "auto" : "fixed";
  out["test"] = cal.test_id;
  out["brand"] = cal.brand;
  out["name"] = cal.name;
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
    pair_patches(sr, cal, now, ref);
    for (size_t i = 0; i < now.size(); ++i) {
      JsonObject p = patches.add<JsonObject>();
      p["name"] = names[pick.best][i];
      p["now"] = colorcore::to_hex(now[i]);
      p["ref"] = colorcore::to_hex(ref[i]);
      p["de"] = serialized(fixed(colorcore::delta_e2000(colorcore::linear_to_lab(now[i]), colorcore::linear_to_lab(ref[i])), 2));
    }
  }

  JsonArray cand = out["candidates"].to<JsonArray>();
  for (size_t i = 0; i < cals.size(); ++i) {
    JsonObject c = cand.add<JsonObject>();
    c["test"] = cals[i].test_id;
    c["value"] = serialized(fixed(results[i].reading.value));
    c["residual"] = serialized(fixed(results[i].reading.residual, 2));
    c["status"] = colorcore::status_name(results[i].status);
  }
  out["confident"] = pick.confident;
  out["exposure"]["aec"] = s_station.exposure.aec;
  out["exposure"]["gain"] = s_station.exposure.gain;
  out["frames"] = g_config.frames;
  out["firmware"] = FW_VERSION;

  // ------------------------------------------------------- Home Assistant
  JsonObject sent = out["sent"].to<JsonObject>();
  const bool allowed = status == colorcore::Status::kOk ||
                       (status == colorcore::Status::kWarning && g_config.ha_send_warnings);
  if (!send || !g_config.ha_auto_send) {
    sent["done"] = false;
    sent["why"] = "not requested";
  } else if (!allowed) {
    sent["done"] = false;
    sent["why"] = String("status ") + colorcore::status_name(status);
  } else if (!ha::configured()) {
    sent["done"] = false;
    sent["why"] = "Home Assistant not configured";
  } else {
    String err;
    const int code = ha::send_water_test(cal.parameter, res.reading.value, err);
    sent["done"] = code >= 200 && code < 300;
    sent["http"] = code;
    if (err.length()) sent["why"] = err;
  }

  // ------------------------------------------------------- history, debug
  {
    JsonDocument summary;
    summary["time"] = t;
    summary["test"] = cal.test_id;
    summary["parameter"] = cal.parameter;
    summary["value"] = serialized(fixed(res.reading.value));
    summary["unit"] = cal.unit;
    summary["status"] = colorcore::status_name(status);
    summary["residual"] = serialized(fixed(res.reading.residual, 2));
    summary["sent"] = sent["done"];
    store::add_result(summary.as<JsonObjectConst>());
  }
  out["debug_seq"] = store::add_debug(photo, out, g_config.debug_keep);
  s_last.assign(photo.data, photo.len, photo.width, photo.height);

  display::result(cal.parameter, res.reading.value, cal.unit, colorcore::status_name(status));
  return true;
}

}  // namespace engine
