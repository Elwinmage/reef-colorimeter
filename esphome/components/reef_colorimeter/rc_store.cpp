#include "rc_store.h"

#include <dirent.h>
#include <sys/stat.h>
#include <unistd.h>

#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <cstring>

#include "rc_platform.h"

using colorcore::RectRoi;
using colorcore::Rgb;

namespace rc {

// ------------------------------------------------------------------- JPEG

void Jpeg::clear() {
  platform::big_free(this->data);
  this->data = nullptr;
  this->len = 0;
  this->width = this->height = 0;
}

bool Jpeg::assign(const uint8_t *src, size_t n, int w, int h) {
  this->clear();
  if (src == nullptr || n == 0)
    return false;
  this->data = platform::big_alloc(n);
  if (this->data == nullptr)
    return false;
  memcpy(this->data, src, n);
  this->len = n;
  this->width = w;
  this->height = h;
  if (w == 0 || h == 0)
    jpeg_size(src, n, this->width, this->height);
  return true;
}

bool jpeg_size(const uint8_t *p, size_t n, int &w, int &h) {
  if (n < 4 || p[0] != 0xFF || p[1] != 0xD8)
    return false;
  size_t i = 2;
  while (i + 9 < n) {
    if (p[i] != 0xFF) {
      ++i;
      continue;
    }
    const uint8_t marker = p[i + 1];
    if (marker == 0xD8 || marker == 0x01 || (marker >= 0xD0 && marker <= 0xD7) || marker == 0xFF) {
      ++i;
      continue;
    }
    const size_t seg = (static_cast<size_t>(p[i + 2]) << 8) | p[i + 3];
    // Start of frame, all kinds but the tables that share the 0xC? range
    if (marker >= 0xC0 && marker <= 0xCF && marker != 0xC4 && marker != 0xC8 && marker != 0xCC) {
      h = (p[i + 5] << 8) | p[i + 6];
      w = (p[i + 7] << 8) | p[i + 8];
      return w > 0 && h > 0;
    }
    i += 2 + seg;
  }
  return false;
}

bool decode(const uint8_t *jpg, size_t len, bool swap_rb, const FrameCallback &fn) {
  int w = 0, h = 0;
  uint8_t *pixels = nullptr;
  bool bgr = false;
  if (!platform::decode_jpeg(jpg, len, w, h, &pixels, bgr) || pixels == nullptr)
    return false;
  colorcore::ImageView view;
  view.data = pixels;
  view.width = w;
  view.height = h;
  view.bgr = bgr != swap_rb;
  if (fn)
    fn(view);
  platform::big_free(pixels);
  return true;
}

namespace {

const char *const kStation = "station.json";
const char *const kResults = "results.json";
const char *const kSettings = "settings.json";
constexpr size_t kResultsKept = 30;

void points_to_json(JsonArray a, const std::vector<ColourPoint> &v) {
  for (const auto &p : v) {
    JsonObject o = a.add<JsonObject>();
    if (p.name.length()) o["name"] = p.name;
    o["value"] = p.value;
    if (p.roi.w > 0) store::rect_to_json(o["roi"].to<JsonObject>(), p.roi);
    store::rgb_to_json(o["rgb"].to<JsonArray>(), p.rgb);
    o["at"] = p.at;
  }
}

void points_from_json(JsonArrayConst a, std::vector<ColourPoint> &v) {
  v.clear();
  for (JsonObjectConst o : a) {
    ColourPoint p;
    p.name = o["name"] | "";
    p.value = o["value"] | 0.0f;
    p.roi = store::rect_from_json(o["roi"]);
    p.rgb = store::rgb_from_json(o["rgb"]);
    p.at = o["at"] | 0u;
    v.push_back(p);
  }
}

}  // namespace

// ------------------------------------------------------------------ Station

void Station::to_json(JsonObject o) const {
  o["frame_w"] = frame_w;
  o["frame_h"] = frame_h;
  JsonObject e = o["exposure"].to<JsonObject>();
  e["aec"] = exposure.aec;
  e["gain"] = exposure.gain;
  e["set"] = exposure.set;
  JsonObject v = o["vial"].to<JsonObject>();
  v["cx"] = vial.cx;
  v["cy"] = vial.cy;
  v["r"] = vial.r;
  v["inner"] = vial_inner;
  store::rect_to_json(o["white"].to<JsonObject>(), white);
  JsonArray p = o["patches"].to<JsonArray>();
  for (const auto &n : patches) {
    JsonObject x = p.add<JsonObject>();
    x["name"] = n.name;
    store::rect_to_json(x["roi"].to<JsonObject>(), n.roi);
  }
  o["updated"] = updated;
  if (empty_set) {
    JsonObject e2 = o["empty"].to<JsonObject>();
    store::rgb_to_json(e2["vial"].to<JsonArray>(), empty);
    JsonArray ep = e2["patches"].to<JsonArray>();
    for (const auto &c : empty_patches) store::rgb_to_json(ep.add<JsonArray>(), c);
  }
}

void Station::from_json(JsonObjectConst o) {
  frame_w = o["frame_w"] | 0;
  frame_h = o["frame_h"] | 0;
  exposure.aec = o["exposure"]["aec"] | 300;
  exposure.gain = o["exposure"]["gain"] | 0;
  exposure.set = o["exposure"]["set"] | false;
  vial.cx = o["vial"]["cx"] | 0.0f;
  vial.cy = o["vial"]["cy"] | 0.0f;
  vial.r = o["vial"]["r"] | 0.0f;
  vial_inner = clampf(o["vial"]["inner"] | 0.6f, 0.2f, 0.95f);
  white = store::rect_from_json(o["white"]);
  patches.clear();
  for (JsonObjectConst x : o["patches"].as<JsonArrayConst>()) {
    NamedRect n;
    n.name = x["name"] | "";
    n.roi = store::rect_from_json(x["roi"]);
    if (n.roi.w > 0 && n.roi.h > 0) patches.push_back(n);
  }
  updated = o["updated"] | 0u;
  empty_set = !o["empty"]["vial"].isNull();
  empty_patches.clear();
  if (empty_set) {
    empty = store::rgb_from_json(o["empty"]["vial"]);
    for (JsonVariantConst c : o["empty"]["patches"].as<JsonArrayConst>()) empty_patches.push_back(store::rgb_from_json(c));
  }
}

// ------------------------------------------------------------- Calibration

std::vector<colorcore::Swatch> Calibration::scale() const {
  std::vector<colorcore::Swatch> s;
  if (vial_points.size() >= 2) {
    for (const auto &p : vial_points) s.push_back({p.value, colorcore::linear_to_lab(p.rgb)});
  } else {
    for (const auto &w : swatches) s.push_back({w.value, colorcore::linear_to_lab(w.rgb)});
  }
  std::sort(s.begin(), s.end(), [](const colorcore::Swatch &a, const colorcore::Swatch &b) { return a.value < b.value; });
  return s;
}

void Calibration::to_json(JsonObject o) const {
  o["test_id"] = test_id;
  o["brand"] = brand;
  o["name"] = name;
  o["parameter"] = parameter;
  o["unit"] = unit;
  o["created"] = created;
  o["exposure"]["aec"] = exposure.aec;
  o["exposure"]["gain"] = exposure.gain;
  o["frame_w"] = frame_w;
  o["frame_h"] = frame_h;
  o["complete"] = complete;
  o["min_step"] = min_step;
  o["scale_source"] = scale_source();
  JsonArray sw = o["swatches"].to<JsonArray>();
  for (const auto &s : swatches) {
    JsonObject x = sw.add<JsonObject>();
    x["value"] = s.value;
    JsonArray areas = x["areas"].to<JsonArray>();
    for (const auto &a : s.areas) store::rect_to_json(areas.add<JsonObject>(), a);
    store::rgb_to_json(x["rgb"].to<JsonArray>(), s.rgb);
    x["spread"] = s.spread;
    store::colour_to_json(x["colour"].to<JsonObject>(), s.rgb);
  }
  points_to_json(o["card_patches"].to<JsonArray>(), card_patches);
  points_to_json(o["vial_patches"].to<JsonArray>(), vial_patches);
  points_to_json(o["vial_points"].to<JsonArray>(), vial_points);
  if (ui.length()) {
    JsonDocument u;
    if (deserializeJson(u, ui) == DeserializationError::Ok) o["ui"] = u.as<JsonVariantConst>();
  }
}

void Calibration::from_json(JsonObjectConst o) {
  test_id = o["test_id"] | "";
  brand = o["brand"] | "";
  name = o["name"] | "";
  parameter = o["parameter"] | "";
  unit = o["unit"] | "";
  created = o["created"] | 0u;
  exposure.aec = o["exposure"]["aec"] | 0;
  exposure.gain = o["exposure"]["gain"] | 0;
  exposure.set = true;
  frame_w = o["frame_w"] | 0;
  frame_h = o["frame_h"] | 0;
  complete = o["complete"] | false;
  min_step = o["min_step"] | 0.0f;
  swatches.clear();
  for (JsonObjectConst x : o["swatches"].as<JsonArrayConst>()) {
    CalSwatch s;
    s.value = x["value"] | 0.0f;
    for (JsonVariantConst a : x["areas"].as<JsonArrayConst>()) s.areas.push_back(store::rect_from_json(a));
    s.rgb = store::rgb_from_json(x["rgb"]);
    s.spread = x["spread"] | 0.0f;
    swatches.push_back(s);
  }
  points_from_json(o["card_patches"], card_patches);
  points_from_json(o["vial_patches"], vial_patches);
  points_from_json(o["vial_points"], vial_points);
  ui = "";
  if (!o["ui"].isNull()) serializeJson(o["ui"], ui);
}

// ------------------------------------------------------------------- files

namespace store {

std::string path(const std::string &name) { return platform::storage_root() + "/" + name; }

bool load_json_at(const std::string &file, JsonDocument &doc) {
  size_t len = 0;
  uint8_t *buf = read_at(file, len);
  if (buf == nullptr)
    return false;
  const bool ok = deserializeJson(doc, reinterpret_cast<const char *>(buf), len) == DeserializationError::Ok;
  platform::big_free(buf);
  return ok;
}

bool save_json_at(const std::string &file, const JsonDocument &doc) {
  std::string text;
  serializeJson(doc, text);
  return !text.empty() && write_at(file, reinterpret_cast<const uint8_t *>(text.data()), text.size());
}

bool write_at(const std::string &file, const uint8_t *data, size_t len) {
  // Written under another name first: a power cut never leaves half a file
  const std::string tmp = file + "~";
  FILE *f = fopen(tmp.c_str(), "wb");
  if (f == nullptr)
    return false;
  const size_t n = len ? fwrite(data, 1, len, f) : 0;
  const bool closed = fclose(f) == 0;
  if (n != len || !closed) {
    unlink(tmp.c_str());
    return false;
  }
  unlink(file.c_str());
  return rename(tmp.c_str(), file.c_str()) == 0;
}

uint8_t *read_at(const std::string &file, size_t &len) {
  len = 0;
  struct stat st {};
  if (stat(file.c_str(), &st) != 0)
    return nullptr;
  FILE *f = fopen(file.c_str(), "rb");
  if (f == nullptr)
    return nullptr;
  const size_t n = static_cast<size_t>(st.st_size);
  uint8_t *buf = platform::big_alloc(n ? n : 1);
  if (buf != nullptr && fread(buf, 1, n, f) == n) {
    len = n;
  } else if (buf != nullptr) {
    platform::big_free(buf);
    buf = nullptr;
  }
  fclose(f);
  return buf;
}

bool load_json(const std::string &name, JsonDocument &doc) { return load_json_at(path(name), doc); }
bool save_json(const std::string &name, const JsonDocument &doc) { return save_json_at(path(name), doc); }
bool write_file(const std::string &name, const uint8_t *data, size_t len) { return write_at(path(name), data, len); }
uint8_t *read_file(const std::string &name, size_t &len) { return read_at(path(name), len); }

bool remove_file(const std::string &name) { return unlink(path(name).c_str()) == 0; }

std::vector<std::string> list_files(const std::string &prefix, const std::string &suffix) {
  std::vector<std::string> names;
  DIR *dir = opendir(platform::storage_root().c_str());
  if (dir == nullptr)
    return names;
  while (const dirent *e = readdir(dir)) {
    const std::string n = e->d_name;
    if (n.size() < prefix.size() + suffix.size() || n.back() == '~')
      continue;
    if (n.compare(0, prefix.size(), prefix) != 0 || n.compare(n.size() - suffix.size(), suffix.size(), suffix) != 0)
      continue;
    names.push_back(n);
  }
  closedir(dir);
  std::sort(names.begin(), names.end());
  return names;
}

bool safe_id(const std::string &id) {
  if (id.empty() || id.size() > 40)
    return false;
  for (char c : id) {
    if (!(isalnum(static_cast<unsigned char>(c)) || c == '-' || c == '_'))
      return false;
  }
  return true;
}

// ------------------------------------------------------------------- station, calibrations

bool load_station(Station &s) {
  JsonDocument doc;
  if (!load_json(kStation, doc))
    return false;
  s.from_json(doc.as<JsonObjectConst>());
  return true;
}

bool save_station(const Station &s) {
  JsonDocument doc;
  s.to_json(doc.to<JsonObject>());
  return save_json(kStation, doc);
}

static std::string cal_file(const std::string &id) { return "cal_" + id + ".json"; }
std::string card_photo(const std::string &id) { return "card_" + id + ".jpg"; }
std::string plate_photo(const std::string &id) { return "plate_" + id + ".jpg"; }

bool load_calibration(const std::string &id, Calibration &c) {
  if (!safe_id(id))
    return false;
  JsonDocument doc;
  if (!load_json(cal_file(id), doc))
    return false;
  c.from_json(doc.as<JsonObjectConst>());
  return c.test_id == id;
}

bool save_calibration(const Calibration &c) {
  if (!safe_id(c.test_id))
    return false;
  JsonDocument doc;
  c.to_json(doc.to<JsonObject>());
  return save_json(cal_file(c.test_id), doc);
}

bool delete_calibration(const std::string &id) {
  if (!safe_id(id))
    return false;
  remove_file(card_photo(id));
  remove_file(plate_photo(id));
  return remove_file(cal_file(id));
}

std::vector<std::string> calibrated_tests() {
  std::vector<std::string> ids;
  for (const auto &n : list_files("cal_", ".json")) {
    const std::string id = n.substr(4, n.size() - 9);
    Calibration c;
    if (load_calibration(id, c) && c.complete)
      ids.push_back(id);
  }
  return ids;
}

// ------------------------------------------------------------------- settings

void settings_to_json(const Settings &s, JsonObject o) {
  o["aquarium"] = s.aquarium;
  o["auto_send"] = s.auto_send;
  o["send_warnings"] = s.send_warnings;
  o["frames"] = s.frames;
  o["swap_rb"] = s.swap_rb;
  o["light_level"] = s.light_level;
  o["warmup_ms"] = s.warmup_ms;
  o["hold_s"] = s.hold_s;
  o["identify_margin"] = s.identify_margin;
  JsonObject t = o["thresholds"].to<JsonObject>();
  t["residual_warn"] = s.thresholds.residual_warn;
  t["residual_max"] = s.thresholds.residual_max;
  t["drift_warn"] = s.thresholds.drift_warn;
  t["drift_max"] = s.thresholds.drift_max;
  t["fit_max"] = s.thresholds.fit_max;
  t["spread_warn"] = s.thresholds.spread_warn;
  o["reminder_s"] = s.reminder_s;
  o["reminder_count"] = s.reminder_count;
  o["sound"] = s.sound;
  JsonObject w = o["wait_s"].to<JsonObject>();
  for (const auto &kv : s.wait_s)
    w[kv.first] = kv.second;
  o["catalog_manifest_url"] = s.catalog_manifest_url;
  o["catalog_download_base"] = s.catalog_download_base;
  o["catalog_interval_h"] = s.catalog_interval_h;
  o["debug_keep"] = s.debug_keep;
  o["archive_keep"] = s.archive_keep;
  o["stability_s"] = s.stability_s;
  o["stability_de"] = s.stability_de;
  o["empty_de"] = s.empty_de;
  o["auto_measure"] = s.auto_measure;
  JsonArray hidden = o["hidden_tests"].to<JsonArray>();
  for (const auto &id : s.hidden_tests)
    hidden.add(id);
  o["sleep_after_s"] = s.sleep_after_s;
}

void settings_from_json(Settings &s, JsonObjectConst in) {
  if (in["aquarium"].is<const char *>()) s.aquarium = in["aquarium"].as<std::string>();
  s.auto_send = in["auto_send"] | s.auto_send;
  s.send_warnings = in["send_warnings"] | s.send_warnings;
  s.frames = std::clamp(in["frames"] | s.frames, 1, 10);
  s.swap_rb = in["swap_rb"] | s.swap_rb;
  s.light_level = clampf(in["light_level"] | s.light_level, 0.05f, 1.0f);
  s.warmup_ms = std::clamp(in["warmup_ms"] | s.warmup_ms, 0, 30000);
  s.hold_s = std::clamp(in["hold_s"] | s.hold_s, 0, 3600);
  s.identify_margin = clampf(in["identify_margin"] | s.identify_margin, 0.0f, 20.0f);
  JsonObjectConst t = in["thresholds"];
  if (!t.isNull()) {
    s.thresholds.residual_warn = t["residual_warn"] | s.thresholds.residual_warn;
    s.thresholds.residual_max = t["residual_max"] | s.thresholds.residual_max;
    s.thresholds.drift_warn = t["drift_warn"] | s.thresholds.drift_warn;
    s.thresholds.drift_max = t["drift_max"] | s.thresholds.drift_max;
    s.thresholds.fit_max = t["fit_max"] | s.thresholds.fit_max;
    s.thresholds.spread_warn = t["spread_warn"] | s.thresholds.spread_warn;
  }
  s.reminder_s = std::clamp(in["reminder_s"] | s.reminder_s, 0, 3600);
  s.reminder_count = std::clamp(in["reminder_count"] | s.reminder_count, 0, 100);
  s.sound = in["sound"] | s.sound;
  JsonObjectConst w = in["wait_s"];
  if (!w.isNull()) {
    // Partial update: a value of 0 or less gives the test back to the catalog
    for (JsonPairConst kv : w) {
      const std::string id = kv.key().c_str();
      const int v = kv.value() | 0;
      if (!safe_id(id))
        continue;
      if (v > 0) {
        s.wait_s[id] = std::min(v, 24 * 3600);
      } else {
        s.wait_s.erase(id);
      }
    }
  }
  if (in["catalog_manifest_url"].is<const char *>()) s.catalog_manifest_url = in["catalog_manifest_url"].as<std::string>();
  if (in["catalog_download_base"].is<const char *>()) s.catalog_download_base = in["catalog_download_base"].as<std::string>();
  s.catalog_interval_h = std::clamp(in["catalog_interval_h"] | s.catalog_interval_h, 0, 24 * 30);
  s.debug_keep = std::clamp(in["debug_keep"] | s.debug_keep, 0, 50);
  s.archive_keep = std::clamp(in["archive_keep"] | s.archive_keep, 0, 1000);
  s.stability_s = std::clamp(in["stability_s"] | s.stability_s, 0, 600);
  s.stability_de = clampf(in["stability_de"] | s.stability_de, 0.2f, 20.0f);
  s.empty_de = clampf(in["empty_de"] | s.empty_de, 0.0f, 20.0f);
  s.auto_measure = std::clamp(in["auto_measure"] | s.auto_measure, 0, 2);
  // The whole list when given
  JsonArrayConst hidden = in["hidden_tests"];
  if (!hidden.isNull()) {
    s.hidden_tests.clear();
    for (JsonVariantConst v : hidden) {
      const std::string id = v | "";
      if (safe_id(id) && std::find(s.hidden_tests.begin(), s.hidden_tests.end(), id) == s.hidden_tests.end())
        s.hidden_tests.push_back(id);
    }
  }
  s.sleep_after_s = std::clamp(in["sleep_after_s"] | s.sleep_after_s, -1, 24 * 3600);
}

bool load_settings(Settings &s) {
  JsonDocument doc;
  if (!load_json(kSettings, doc))
    return false;
  settings_from_json(s, doc.as<JsonObjectConst>());
  return true;
}

bool save_settings(const Settings &s) {
  JsonDocument doc;
  settings_to_json(s, doc.to<JsonObject>());
  return save_json(kSettings, doc);
}

// ------------------------------------------------------------------- results, debug

void add_result(JsonObjectConst summary) {
  JsonDocument doc;
  load_json(kResults, doc);
  JsonDocument out;
  JsonArray arr = out.to<JsonArray>();
  arr.add(summary);
  size_t n = 1;
  for (JsonVariantConst v : doc.as<JsonArrayConst>()) {
    if (n++ >= kResultsKept)
      break;
    arr.add(v);
  }
  save_json(kResults, out);
}

void results(JsonArray out) {
  JsonDocument doc;
  if (!load_json(kResults, doc))
    return;
  for (JsonVariantConst v : doc.as<JsonArrayConst>())
    out.add(v);
}

bool last_value(const std::string &parameter, float &value, uint32_t &time) {
  JsonDocument doc;
  if (!load_json(kResults, doc))
    return false;
  for (JsonObjectConst r : doc.as<JsonArrayConst>()) {  // newest first
    const std::string status = r["status"] | "";
    if (parameter != (r["parameter"] | "") || (status != "ok" && status != "warning"))
      continue;
    // A number once read back from the file
    value = r["value"].is<const char *>() ? strtof(r["value"].as<const char *>(), nullptr) : r["value"].as<float>();
    time = r["time"] | 0u;
    return true;
  }
  return false;
}

std::string debug_photo(int seq) { return "dbg_" + std::to_string(seq) + ".jpg"; }
std::string debug_trace(int seq) { return "dbg_" + std::to_string(seq) + ".json"; }

static std::vector<int> debug_seqs() {
  std::vector<int> seqs;
  for (const auto &n : list_files("dbg_", ".json"))
    seqs.push_back(atoi(n.c_str() + 4));
  std::sort(seqs.begin(), seqs.end());
  return seqs;
}

int add_debug(const Jpeg &photo, JsonObjectConst trace, int keep) {
  if (keep <= 0)
    return 0;
  std::vector<int> seqs = debug_seqs();
  const int seq = seqs.empty() ? 1 : seqs.back() + 1;
  while (static_cast<int>(seqs.size()) >= keep) {
    remove_file(debug_trace(seqs.front()));
    remove_file(debug_photo(seqs.front()));
    seqs.erase(seqs.begin());
  }
  if (photo.data != nullptr)
    write_file(debug_photo(seq), photo.data, photo.len);
  JsonDocument doc;
  doc.set(trace);
  doc["seq"] = seq;
  save_json(debug_trace(seq), doc);
  return seq;
}

void debug_list(JsonArray out) {
  std::vector<int> seqs = debug_seqs();
  for (auto it = seqs.rbegin(); it != seqs.rend(); ++it) {
    JsonDocument doc;
    if (!load_json(debug_trace(*it), doc))
      continue;
    JsonObject o = out.add<JsonObject>();
    o["seq"] = *it;
    o["time"] = doc["time"];
    o["test"] = doc["test"];
    o["status"] = doc["status"];
    o["value"] = doc["value"];
    o["unit"] = doc["unit"];
  }
}

void debug_clear() {
  for (int seq : debug_seqs()) {
    remove_file(debug_trace(seq));
    remove_file(debug_photo(seq));
  }
}


void rgb_to_json(JsonArray a, const Rgb &c) {
  a.add(c.r);
  a.add(c.g);
  a.add(c.b);
}

Rgb rgb_from_json(JsonVariantConst v) { return {v[0] | 0.0f, v[1] | 0.0f, v[2] | 0.0f}; }

void rect_to_json(JsonObject o, const RectRoi &r) {
  o["x"] = r.x;
  o["y"] = r.y;
  o["w"] = r.w;
  o["h"] = r.h;
}

RectRoi rect_from_json(JsonVariantConst v) { return {v["x"] | 0.0f, v["y"] | 0.0f, v["w"] | 0.0f, v["h"] | 0.0f}; }

void colour_to_json(JsonObject o, const Rgb &linear) {
  o["hex"] = colorcore::to_hex(linear);
  const colorcore::Lab lab = colorcore::linear_to_lab(linear);
  JsonArray l = o["lab"].to<JsonArray>();
  l.add(serialized(fixed(lab.L, 2)));
  l.add(serialized(fixed(lab.a, 2)));
  l.add(serialized(fixed(lab.b, 2)));
}

}  // namespace store

}  // namespace rc
