#include "store.h"

#include <LittleFS.h>
#include <esp_heap_caps.h>

#include <algorithm>

using colorcore::RectRoi;
using colorcore::Rgb;

namespace {

const char *kStation = "/station.json";
const char *kResults = "/results.json";
const char *kCalDir = "/cal";
const char *kDebugDir = "/debug";
constexpr size_t kResultsKept = 30;

bool load_json(const String &path, JsonDocument &doc) {
  File f = LittleFS.open(path, "r");
  if (!f) return false;
  const bool ok = deserializeJson(doc, f) == DeserializationError::Ok;
  f.close();
  return ok;
}

bool save_json(const String &path, const JsonDocument &doc) {
  File f = LittleFS.open(path, "w");
  if (!f) return false;
  const size_t n = serializeJson(doc, f);
  f.close();
  return n > 0;
}

// Test ids come from the catalog ([a-z0-9-]); refuse anything else in a path
bool safe_id(const String &id) {
  if (id.isEmpty() || id.length() > 64) return false;
  for (char c : id) {
    if (!(isalnum(static_cast<unsigned char>(c)) || c == '-' || c == '_')) return false;
  }
  return true;
}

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
  vial_inner = constrain(o["vial"]["inner"] | 0.6f, 0.2f, 0.95f);
  white = store::rect_from_json(o["white"]);
  patches.clear();
  for (JsonObjectConst x : o["patches"].as<JsonArrayConst>()) {
    NamedRect n;
    n.name = x["name"] | "";
    n.roi = store::rect_from_json(x["roi"]);
    if (n.roi.w > 0 && n.roi.h > 0) patches.push_back(n);
  }
  updated = o["updated"] | 0u;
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

std::vector<Rgb> Calibration::patch_refs() const {
  std::vector<Rgb> v;
  for (const auto &p : vial_patches) v.push_back(p.rgb);
  return v;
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

// ------------------------------------------------------------------- store

namespace store {

bool begin() {
  if (!LittleFS.begin(true)) return false;
  if (!LittleFS.exists(kCalDir)) LittleFS.mkdir(kCalDir);
  if (!LittleFS.exists(kDebugDir)) LittleFS.mkdir(kDebugDir);
  return true;
}

bool load_station(Station &s) {
  JsonDocument doc;
  if (!load_json(kStation, doc)) return false;
  s.from_json(doc.as<JsonObjectConst>());
  return true;
}

bool save_station(const Station &s) {
  JsonDocument doc;
  s.to_json(doc.to<JsonObject>());
  return save_json(kStation, doc);
}

static String cal_path(const String &id) { return String(kCalDir) + "/" + id + ".json"; }
String card_photo_path(const String &id) { return String(kCalDir) + "/" + id + ".jpg"; }
String plate_photo_path(const String &id) { return String(kCalDir) + "/" + id + "_plate.jpg"; }

bool load_calibration(const String &id, Calibration &c) {
  if (!safe_id(id)) return false;
  JsonDocument doc;
  if (!load_json(cal_path(id), doc)) return false;
  c.from_json(doc.as<JsonObjectConst>());
  return c.test_id == id;
}

bool save_calibration(const Calibration &c) {
  if (!safe_id(c.test_id)) return false;
  JsonDocument doc;
  c.to_json(doc.to<JsonObject>());
  return save_json(cal_path(c.test_id), doc);
}

bool delete_calibration(const String &id) {
  if (!safe_id(id)) return false;
  LittleFS.remove(card_photo_path(id));
  LittleFS.remove(plate_photo_path(id));
  return LittleFS.remove(cal_path(id));
}

std::vector<String> calibrated_tests() {
  std::vector<String> ids;
  File dir = LittleFS.open(kCalDir);
  if (!dir) return ids;
  for (File f = dir.openNextFile(); f; f = dir.openNextFile()) {
    String n = f.name();
    f.close();
    if (!n.endsWith(".json")) continue;
    const String id = n.substring(0, n.length() - 5);
    Calibration c;
    if (load_calibration(id, c) && c.complete) ids.push_back(id);
  }
  std::sort(ids.begin(), ids.end(), [](const String &a, const String &b) { return a < b; });
  return ids;
}

bool write_file(const String &path, const uint8_t *data, size_t len) {
  File f = LittleFS.open(path, "w");
  if (!f) return false;
  const size_t n = f.write(data, len);
  f.close();
  return n == len;
}

uint8_t *read_file(const String &path, size_t &len) {
  len = 0;
  File f = LittleFS.open(path, "r");
  if (!f) return nullptr;
  const size_t n = f.size();
  auto *buf = static_cast<uint8_t *>(heap_caps_malloc(n ? n : 1, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT));
  if (buf && f.read(buf, n) == n) {
    len = n;
  } else if (buf) {
    heap_caps_free(buf);
    buf = nullptr;
  }
  f.close();
  return buf;
}

void add_result(JsonObjectConst summary) {
  JsonDocument doc;
  load_json(kResults, doc);
  JsonDocument out;
  JsonArray arr = out.to<JsonArray>();
  arr.add(summary);
  size_t n = 1;
  for (JsonVariantConst v : doc.as<JsonArrayConst>()) {
    if (n++ >= kResultsKept) break;
    arr.add(v);
  }
  save_json(kResults, out);
}

void results(JsonArray out) {
  JsonDocument doc;
  if (!load_json(kResults, doc)) return;
  for (JsonVariantConst v : doc.as<JsonArrayConst>()) out.add(v);
}

static std::vector<int> debug_seqs() {
  std::vector<int> seqs;
  File dir = LittleFS.open(kDebugDir);
  if (!dir) return seqs;
  for (File f = dir.openNextFile(); f; f = dir.openNextFile()) {
    String n = f.name();
    f.close();
    if (n.endsWith(".json")) seqs.push_back(n.toInt());
  }
  std::sort(seqs.begin(), seqs.end());
  return seqs;
}

int add_debug(const Jpeg &photo, JsonObjectConst trace, int keep) {
  if (keep <= 0) return 0;
  std::vector<int> seqs = debug_seqs();
  const int seq = seqs.empty() ? 1 : seqs.back() + 1;
  while (static_cast<int>(seqs.size()) >= keep) {
    const String base = String(kDebugDir) + "/" + String(seqs.front());
    LittleFS.remove(base + ".json");
    LittleFS.remove(base + ".jpg");
    seqs.erase(seqs.begin());
  }
  const String base = String(kDebugDir) + "/" + String(seq);
  if (photo.data) write_file(base + ".jpg", photo.data, photo.len);
  JsonDocument doc;
  doc.set(trace);
  doc["seq"] = seq;
  save_json(base + ".json", doc);
  return seq;
}

void debug_list(JsonArray out) {
  std::vector<int> seqs = debug_seqs();
  for (auto it = seqs.rbegin(); it != seqs.rend(); ++it) {
    JsonDocument doc;
    if (!load_json(String(kDebugDir) + "/" + String(*it) + ".json", doc)) continue;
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
    const String base = String(kDebugDir) + "/" + String(seq);
    LittleFS.remove(base + ".json");
    LittleFS.remove(base + ".jpg");
  }
}

size_t fs_used() { return LittleFS.usedBytes(); }
size_t fs_total() { return LittleFS.totalBytes(); }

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
  l.add(serialized(String(lab.L, 2)));
  l.add(serialized(String(lab.a, 2)));
  l.add(serialized(String(lab.b, 2)));
}

}  // namespace store
