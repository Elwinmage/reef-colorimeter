#include "catalog.h"

#include <LittleFS.h>

#include <algorithm>
#include <string>

#include "builtin_catalog.h"
#include "config.h"
#include "net.h"
#include "zipread.h"

void TestDef::to_json(JsonObject o) const {
  o["id"] = id;
  o["brand"] = brand;
  o["name"] = name;
  o["parameter"] = parameter;
  o["unit"] = unit;
  o["view"] = view;
  o["verified"] = verified;
  o["range"]["min"] = range_min;
  o["range"]["max"] = range_max;
  o["card"]["width_mm"] = card_w_mm;
  o["card"]["height_mm"] = card_h_mm;
  JsonArray sw = o["swatches"].to<JsonArray>();
  for (const auto &s : swatches) {
    JsonObject x = sw.add<JsonObject>();
    x["value"] = s.value;
    JsonArray areas = x["areas"].to<JsonArray>();
    for (const auto &a : s.areas) {
      JsonObject ao = areas.add<JsonObject>();
      ao["x"] = a.x;
      ao["y"] = a.y;
      ao["w"] = a.w;
      ao["h"] = a.h;
    }
  }
}

namespace catalog {

namespace {

const char *kDir = "/catalog";
const char *kIndex = "/catalog/index.json";

std::vector<TestDef> s_tests;
String s_version = "builtin";
uint32_t s_last_sync = 0;

String entry_path(const String &id) { return String(kDir) + "/" + id + ".json"; }

void sort_tests() {
  std::sort(s_tests.begin(), s_tests.end(), [](const TestDef &a, const TestDef &b) {
    return a.brand == b.brand ? a.name < b.name : a.brand < b.brand;
  });
}

void load_builtin() {
  JsonDocument doc;
  if (deserializeJson(doc, BUILTIN_CATALOG_JSON) != DeserializationError::Ok) return;
  for (JsonPairConst kv : doc.as<JsonObjectConst>()) {
    String json;
    serializeJson(kv.value(), json);
    TestDef t;
    if (parse(kv.key().c_str(), json.c_str(), json.length(), t)) s_tests.push_back(t);
  }
}

bool load_files() {
  File dir = LittleFS.open(kDir);
  if (!dir) return false;
  bool any = false;
  for (File f = dir.openNextFile(); f; f = dir.openNextFile()) {
    String n = f.name();
    if (n.endsWith(".json") && n != "index.json") {
      const String json = f.readString();
      TestDef t;
      if (parse(n.substring(0, n.length() - 5), json.c_str(), json.length(), t)) {
        s_tests.push_back(t);
        any = true;
      }
    }
    f.close();
  }
  return any;
}

void reload() {
  s_tests.clear();
  if (!load_files()) load_builtin();
  sort_tests();
}

}  // namespace

bool parse(const String &id, const char *json, size_t len, TestDef &out) {
  JsonDocument doc;
  if (deserializeJson(doc, json, len) != DeserializationError::Ok) return false;
  JsonObjectConst test = doc["tests"][0];
  JsonObjectConst chart = test["chart"];
  if (chart.isNull() || test["method"] != "direct") return false;
  out = TestDef();
  out.id = id;
  out.brand = doc["brand"] | "";
  out.name = doc["name"] | "";
  out.verified = doc["verified"] | false;
  out.parameter = test["parameter"] | "";
  out.unit = test["unit"] | "";
  out.view = chart["view"] | "top";
  out.card_w_mm = chart["card"]["width_mm"] | 0.0f;
  out.card_h_mm = chart["card"]["height_mm"] | 0.0f;
  for (JsonObjectConst s : chart["swatches"].as<JsonArrayConst>()) {
    ChartSwatch cs;
    cs.value = s["value"] | 0.0f;
    for (JsonObjectConst a : s["areas"].as<JsonArrayConst>()) {
      cs.areas.push_back({a["x"] | 0.5f, a["y"] | 0.5f, a["w"] | 0.05f, a["h"] | 0.05f});
    }
    out.swatches.push_back(cs);
  }
  if (out.swatches.size() < 2 || out.parameter.isEmpty()) return false;
  out.range_min = test["range"]["min"] | out.swatches.front().value;
  out.range_max = test["range"]["max"] | out.swatches.back().value;
  return true;
}

void begin() {
  if (!LittleFS.exists(kDir)) LittleFS.mkdir(kDir);
  File f = LittleFS.open(kIndex, "r");
  if (f) {
    JsonDocument idx;
    if (deserializeJson(idx, f) == DeserializationError::Ok) {
      s_version = idx["version"] | "builtin";
      s_last_sync = idx["synced"] | 0u;
    }
    f.close();
  }
  reload();
}

const std::vector<TestDef> &tests() { return s_tests; }

const TestDef *find(const String &id) {
  for (const auto &t : s_tests) {
    if (t.id == id) return &t;
  }
  return nullptr;
}

String version() { return s_version; }
uint32_t last_sync() { return s_last_sync; }

bool sync(String &report) {
  net::Buffer manifest_buf;
  String err;
  int code = net::get(g_config.catalog_manifest_url, manifest_buf, err);
  if (code != 200) {
    report = "manifest: " + err;
    return false;
  }
  JsonDocument manifest;
  if (deserializeJson(manifest, manifest_buf.data, manifest_buf.len) != DeserializationError::Ok ||
      manifest["section"] != "water_tests") {
    report = "manifest: unreadable";
    return false;
  }
  manifest_buf.clear();

  JsonDocument old_idx;
  {
    File f = LittleFS.open(kIndex, "r");
    if (f) {
      deserializeJson(old_idx, f);
      f.close();
    }
  }
  JsonDocument idx;
  idx["version"] = manifest["version"] | "?";
  idx["synced"] = net::now();
  JsonObject hashes = idx["entries"].to<JsonObject>();

  int added = 0, kept = 0, failed = 0;
  for (JsonPairConst kv : manifest["entries"].as<JsonObjectConst>()) {
    JsonObjectConst e = kv.value();
    if (e["kind"] != "water_test") continue;
    // Older manifests have no chart flag: every entry is looked at
    if (!e["chart"].isNull() && !e["chart"].as<bool>()) continue;
    String name = kv.key().c_str();
    const String id = name.substring(name.indexOf('.') + 1);
    const String hash = e["content_hash"] | "";
    if (old_idx["entries"][id] == hash && LittleFS.exists(entry_path(id))) {
      hashes[id] = hash;
      ++kept;
      continue;
    }
    net::Buffer zip;
    const String url = g_config.catalog_download_base + (e["archive"] | "");
    code = net::get(url, zip, err);
    if (code != 200 || net::sha256_hex(zip.data, zip.len) != (e["sha256"] | "")) {
      log_w("catalog entry %s: %s", id.c_str(), code != 200 ? err.c_str() : "bad sha256");
      ++failed;
      continue;
    }
    colorcore::ZipFile zf;
    std::string json;
    TestDef t;
    if (!colorcore::zip_find(zip.data, zip.len, "water_test.json", zf) ||
        !colorcore::zip_extract(zip.data, zip.len, zf, json, 64 * 1024) || !parse(id, json.data(), json.size(), t)) {
      continue;  // no chart: not for this device
    }
    File f = LittleFS.open(entry_path(id), "w");
    if (!f) {
      ++failed;
      continue;
    }
    f.write(reinterpret_cast<const uint8_t *>(json.data()), json.size());
    f.close();
    hashes[id] = hash;
    ++added;
  }

  // Entries gone from the catalog
  std::vector<String> stale;
  File dir = LittleFS.open(kDir);
  for (File f = dir.openNextFile(); f; f = dir.openNextFile()) {
    String n = f.name();
    f.close();
    if (!n.endsWith(".json") || n == "index.json") continue;
    const String id = n.substring(0, n.length() - 5);
    if (hashes[id].isNull()) stale.push_back(id);
  }
  // A failed download keeps the old file
  int removed = 0;
  for (const auto &id : stale) {
    if (!old_idx["entries"][id].isNull() && failed) {
      hashes[id] = old_idx["entries"][id];
      continue;
    }
    LittleFS.remove(entry_path(id));
    ++removed;
  }

  File f = LittleFS.open(kIndex, "w");
  if (f) {
    serializeJson(idx, f);
    f.close();
  }
  s_version = idx["version"].as<String>();
  s_last_sync = idx["synced"] | 0u;
  reload();
  report = "catalog " + s_version + ": " + added + " downloaded, " + kept + " unchanged, " + failed + " failed, " + removed +
           " removed";
  return failed == 0;
}

}  // namespace catalog
