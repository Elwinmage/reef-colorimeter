#include "rc_catalog.h"

#include <algorithm>
#include <cctype>
#include <cstring>

#include "rc_builtin_catalog.h"
#include "rc_platform.h"
#include "rc_store.h"
#include "zipread.h"

namespace rc {

void TestDef::to_json(JsonObject o) const {
  o["id"] = id;
  o["brand"] = brand;
  o["name"] = name;
  o["label"] = label;
  o["parameter"] = parameter;
  o["unit"] = unit;
  o["view"] = view;
  o["verified"] = verified;
  o["reaction_s"] = reaction_s;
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

namespace {

const char *const kIndex = "catalog.json";

std::string entry_file(const std::string &id) { return "cat_" + id + ".json"; }

}  // namespace

bool Catalog::parse(const std::string &id, const char *json, size_t len, TestDef &out) {
  JsonDocument doc;
  if (deserializeJson(doc, json, len) != DeserializationError::Ok)
    return false;
  JsonObjectConst test = doc["tests"][0];
  JsonObjectConst chart = test["chart"];
  if (chart.isNull() || test["method"] != "direct")
    return false;
  out = TestDef();
  out.id = id;
  out.brand = doc["brand"] | "";
  out.name = doc["name"] | "";
  out.verified = doc["verified"] | false;
  out.parameter = test["parameter"] | "";
  out.unit = test["unit"] | "";
  out.reaction_s = test["reaction_time_s"] | 0;
  out.view = chart["view"] | "top";
  out.card_w_mm = chart["card"]["width_mm"] | 0.0f;
  out.card_h_mm = chart["card"]["height_mm"] | 0.0f;
  for (JsonObjectConst s : chart["swatches"].as<JsonArrayConst>()) {
    ChartSwatch cs;
    cs.value = s["value"] | 0.0f;
    for (JsonObjectConst a : s["areas"].as<JsonArrayConst>())
      cs.areas.push_back({a["x"] | 0.5f, a["y"] | 0.5f, a["w"] | 0.05f, a["h"] | 0.05f});
    out.swatches.push_back(cs);
  }
  if (out.swatches.size() < 2 || out.parameter.empty())
    return false;
  out.range_min = test["range"]["min"] | out.swatches.front().value;
  out.range_max = test["range"]["max"] | out.swatches.back().value;
  // Short name for a small screen: the parameter in capitals (no3 -> NO3)
  out.label = out.parameter;
  for (char &c : out.label)
    c = static_cast<char>(toupper(static_cast<unsigned char>(c)));
  return true;
}

void Catalog::reload_() {
  this->tests_.clear();
  for (const auto &n : store::list_files("cat_", ".json")) {
    size_t len = 0;
    uint8_t *buf = store::read_file(n, len);
    if (buf == nullptr)
      continue;
    TestDef t;
    if (parse(n.substr(4, n.size() - 9), reinterpret_cast<const char *>(buf), len, t))
      this->tests_.push_back(t);
    platform::big_free(buf);
  }
  if (this->tests_.empty()) {
    JsonDocument doc;
    if (deserializeJson(doc, BUILTIN_CATALOG_JSON) == DeserializationError::Ok) {
      for (JsonPairConst kv : doc.as<JsonObjectConst>()) {
        std::string json;
        serializeJson(kv.value(), json);
        TestDef t;
        if (parse(kv.key().c_str(), json.c_str(), json.size(), t))
          this->tests_.push_back(t);
      }
    }
  }
  std::sort(this->tests_.begin(), this->tests_.end(), [](const TestDef &a, const TestDef &b) {
    return a.brand == b.brand ? a.name < b.name : a.brand < b.brand;
  });
}

void Catalog::begin() {
  JsonDocument idx;
  if (store::load_json(kIndex, idx)) {
    this->version_ = idx["version"] | "builtin";
    this->last_sync_ = idx["synced"] | 0u;
  }
  this->reload_();
}

const TestDef *Catalog::find(const std::string &id) const {
  for (const auto &t : this->tests_) {
    if (t.id == id)
      return &t;
  }
  return nullptr;
}

bool Catalog::sync(const Settings &settings, std::string &report) {
  std::string body, err;
  if (!platform::http_get(settings.catalog_manifest_url, body, 256 * 1024, err)) {
    report = "manifest: " + err;
    return false;
  }
  JsonDocument manifest;
  if (deserializeJson(manifest, body) != DeserializationError::Ok || manifest["section"] != "water_tests") {
    report = "manifest: unreadable";
    return false;
  }
  JsonDocument old_idx;
  store::load_json(kIndex, old_idx);

  JsonDocument idx;
  idx["version"] = manifest["version"] | "?";
  idx["synced"] = platform::epoch();
  JsonObject hashes = idx["entries"].to<JsonObject>();
  int added = 0, kept = 0, failed = 0;
  for (JsonPairConst kv : manifest["entries"].as<JsonObjectConst>()) {
    JsonObjectConst e = kv.value();
    if (e["kind"] != "water_test")
      continue;
    // Older manifests have no chart flag: every entry is looked at
    if (!e["chart"].isNull() && !e["chart"].as<bool>())
      continue;
    const std::string name = kv.key().c_str();
    const std::string id = name.substr(name.find('.') + 1);
    if (!store::safe_id(id))
      continue;
    const std::string hash = e["content_hash"] | "";
    size_t have = 0;
    uint8_t *existing = store::read_file(entry_file(id), have);
    platform::big_free(existing);
    if (existing != nullptr && old_idx["entries"][id] == hash) {
      hashes[id] = hash;
      ++kept;
      continue;
    }
    std::string zip;
    const std::string url = settings.catalog_download_base + (e["archive"] | "");
    const bool got = platform::http_get(url, zip, 1024 * 1024, err);
    const auto *zdata = reinterpret_cast<const uint8_t *>(zip.data());
    if (!got || sha256_hex(zdata, zip.size()) != (e["sha256"] | "")) {
      platform::log_warn("catalog entry %s: %s", id.c_str(), got ? "bad sha256" : err.c_str());
      ++failed;
      continue;
    }
    colorcore::ZipFile zf;
    std::string json;
    TestDef t;
    if (!colorcore::zip_find(zdata, zip.size(), "water_test.json", zf) ||
        !colorcore::zip_extract(zdata, zip.size(), zf, json, 64 * 1024) || !parse(id, json.data(), json.size(), t)) {
      continue;  // no chart: not for this device
    }
    if (!store::write_file(entry_file(id), reinterpret_cast<const uint8_t *>(json.data()), json.size())) {
      ++failed;
      continue;
    }
    hashes[id] = hash;
    ++added;
  }

  // Entries gone from the catalog; a failed download keeps the old files
  int removed = 0;
  for (const auto &n : store::list_files("cat_", ".json")) {
    const std::string id = n.substr(4, n.size() - 9);
    if (!hashes[id].isNull())
      continue;
    if (failed && !old_idx["entries"][id].isNull()) {
      hashes[id] = old_idx["entries"][id];
      continue;
    }
    store::remove_file(n);
    ++removed;
  }
  store::save_json(kIndex, idx);
  this->version_ = idx["version"].as<std::string>();
  this->last_sync_ = idx["synced"] | 0u;
  this->reload_();
  report = "catalog " + this->version_ + ": " + std::to_string(added) + " downloaded, " + std::to_string(kept) +
           " unchanged, " + std::to_string(failed) + " failed, " + std::to_string(removed) + " removed";
  return failed == 0;
}

// ------------------------------------------------------------------- SHA-256

namespace {

const uint32_t kSha[64] = {
    0x428a2f98, 0x71374491, 0xb5c0fbcf, 0xe9b5dba5, 0x3956c25b, 0x59f111f1, 0x923f82a4, 0xab1c5ed5,
    0xd807aa98, 0x12835b01, 0x243185be, 0x550c7dc3, 0x72be5d74, 0x80deb1fe, 0x9bdc06a7, 0xc19bf174,
    0xe49b69c1, 0xefbe4786, 0x0fc19dc6, 0x240ca1cc, 0x2de92c6f, 0x4a7484aa, 0x5cb0a9dc, 0x76f988da,
    0x983e5152, 0xa831c66d, 0xb00327c8, 0xbf597fc7, 0xc6e00bf3, 0xd5a79147, 0x06ca6351, 0x14292967,
    0x27b70a85, 0x2e1b2138, 0x4d2c6dfc, 0x53380d13, 0x650a7354, 0x766a0abb, 0x81c2c92e, 0x92722c85,
    0xa2bfe8a1, 0xa81a664b, 0xc24b8b70, 0xc76c51a3, 0xd192e819, 0xd6990624, 0xf40e3585, 0x106aa070,
    0x19a4c116, 0x1e376c08, 0x2748774c, 0x34b0bcb5, 0x391c0cb3, 0x4ed8aa4a, 0x5b9cca4f, 0x682e6ff3,
    0x748f82ee, 0x78a5636f, 0x84c87814, 0x8cc70208, 0x90befffa, 0xa4506ceb, 0xbef9a3f7, 0xc67178f2};

inline uint32_t rotr(uint32_t x, int n) { return (x >> n) | (x << (32 - n)); }

void sha_block(uint32_t h[8], const uint8_t *p) {
  uint32_t w[64];
  for (int i = 0; i < 16; ++i)
    w[i] = (uint32_t(p[i * 4]) << 24) | (uint32_t(p[i * 4 + 1]) << 16) | (uint32_t(p[i * 4 + 2]) << 8) | p[i * 4 + 3];
  for (int i = 16; i < 64; ++i) {
    const uint32_t s0 = rotr(w[i - 15], 7) ^ rotr(w[i - 15], 18) ^ (w[i - 15] >> 3);
    const uint32_t s1 = rotr(w[i - 2], 17) ^ rotr(w[i - 2], 19) ^ (w[i - 2] >> 10);
    w[i] = w[i - 16] + s0 + w[i - 7] + s1;
  }
  uint32_t a = h[0], b = h[1], c = h[2], d = h[3], e = h[4], f = h[5], g = h[6], hh = h[7];
  for (int i = 0; i < 64; ++i) {
    const uint32_t t1 = hh + (rotr(e, 6) ^ rotr(e, 11) ^ rotr(e, 25)) + ((e & f) ^ (~e & g)) + kSha[i] + w[i];
    const uint32_t t2 = (rotr(a, 2) ^ rotr(a, 13) ^ rotr(a, 22)) + ((a & b) ^ (a & c) ^ (b & c));
    hh = g; g = f; f = e; e = d + t1; d = c; c = b; b = a; a = t1 + t2;
  }
  h[0] += a; h[1] += b; h[2] += c; h[3] += d; h[4] += e; h[5] += f; h[6] += g; h[7] += hh;
}

}  // namespace

std::string sha256_hex(const uint8_t *data, size_t len) {
  uint32_t h[8] = {0x6a09e667, 0xbb67ae85, 0x3c6ef372, 0xa54ff53a, 0x510e527f, 0x9b05688c, 0x1f83d9ab, 0x5be0cd19};
  size_t i = 0;
  for (; i + 64 <= len; i += 64)
    sha_block(h, data + i);
  uint8_t tail[128] = {0};
  const size_t rest = len - i;
  if (rest)
    memcpy(tail, data + i, rest);
  tail[rest] = 0x80;
  const size_t total = rest + 9 <= 64 ? 64 : 128;
  const uint64_t bits = static_cast<uint64_t>(len) * 8;
  for (int k = 0; k < 8; ++k)
    tail[total - 1 - k] = static_cast<uint8_t>(bits >> (8 * k));
  sha_block(h, tail);
  if (total == 128)
    sha_block(h, tail + 64);
  static const char *const kHex = "0123456789abcdef";
  std::string out;
  for (uint32_t v : h) {
    for (int k = 28; k >= 0; k -= 4)
      out.push_back(kHex[(v >> k) & 0xF]);
  }
  return out;
}

}  // namespace rc
