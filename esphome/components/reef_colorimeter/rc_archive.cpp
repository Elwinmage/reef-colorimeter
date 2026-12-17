#include "rc_archive.h"

#include <dirent.h>
#include <sys/stat.h>
#include <unistd.h>

#include <algorithm>
#include <cstdio>
#include <cstdlib>

#include "rc_platform.h"

namespace rc::archive {

namespace {

std::string g_root;
// Calibrations are rare: a few years of them
constexpr size_t kCalibrationsKept = 30;

void make_dirs(const std::string &dir) {
  for (size_t i = 1; i <= dir.size(); ++i) {
    if (i == dir.size() || dir[i] == '/')
      mkdir(dir.substr(0, i).c_str(), 0775);
  }
}

std::string number(int seq, int digits) {
  char buf[16];
  snprintf(buf, sizeof buf, "%0*d", digits, seq);
  return buf;
}

// Entries of a directory whose name is a number followed by `suffix`, sorted
std::vector<int> numbers(const std::string &dir, const std::string &suffix) {
  std::vector<int> found;
  DIR *d = opendir(dir.c_str());
  if (d == nullptr)
    return found;
  while (const dirent *e = readdir(d)) {
    const std::string n = e->d_name;
    if (n.size() <= suffix.size() || n.compare(n.size() - suffix.size(), suffix.size(), suffix) != 0)
      continue;
    const std::string stem = n.substr(0, n.size() - suffix.size());
    if (stem.empty() || stem.find_first_not_of("0123456789") != std::string::npos)
      continue;
    found.push_back(atoi(stem.c_str()));
  }
  closedir(d);
  std::sort(found.begin(), found.end());
  return found;
}

std::vector<std::string> folders(const std::string &dir) {
  std::vector<std::string> names;
  DIR *d = opendir(dir.c_str());
  if (d == nullptr)
    return names;
  while (const dirent *e = readdir(d)) {
    const std::string n = e->d_name;
    if (store::safe_id(n))
      names.push_back(n);
  }
  closedir(d);
  return names;
}

std::string measurements_dir(const std::string &test) { return g_root + "/measurements/" + test; }
std::string calibrations_dir(const std::string &test) { return g_root + "/calibrations/" + test; }

}  // namespace

void set_root(const std::string &dir) {
  g_root = dir;
  if (!dir.empty())
    make_dirs(dir);
}

bool available() { return !g_root.empty(); }

std::string measurement_photo(const std::string &test, int seq) {
  return measurements_dir(test) + "/" + number(seq, 6) + ".jpg";
}

std::string measurement_trace(const std::string &test, int seq) {
  return measurements_dir(test) + "/" + number(seq, 6) + ".json";
}

int add_measurement(const std::string &test, const Jpeg &photo, JsonObjectConst trace, int keep) {
  if (!available() || keep <= 0 || !store::safe_id(test))
    return 0;
  const std::string dir = measurements_dir(test);
  make_dirs(dir);
  // The index lists what is kept, newest first: the page reads one file
  JsonDocument index;
  if (!store::load_json_at(dir + "/index.json", index) || !index.is<JsonArray>()) {
    JsonArray rebuilt = index.to<JsonArray>();
    const std::vector<int> seqs = numbers(dir, ".json");
    for (auto it = seqs.rbegin(); it != seqs.rend(); ++it)
      rebuilt.add<JsonObject>()["seq"] = *it;
  }
  int seq = 1;
  for (JsonObjectConst e : index.as<JsonArrayConst>())
    seq = std::max(seq, (e["seq"] | 0) + 1);

  JsonDocument doc;
  doc.set(trace);
  doc["archive_seq"] = seq;
  if (!store::save_json_at(measurement_trace(test, seq), doc))
    return 0;
  if (photo.data != nullptr)
    store::write_at(measurement_photo(test, seq), photo.data, photo.len);

  JsonDocument next;
  JsonArray list = next.to<JsonArray>();
  JsonObject head = list.add<JsonObject>();
  head["seq"] = seq;
  for (const char *k : {"time", "value", "unit", "status"})
    head[k] = trace[k];
  int kept = 1;
  for (JsonObjectConst e : index.as<JsonArrayConst>()) {
    const int old = e["seq"] | 0;
    if (kept < keep) {
      list.add(e);
      ++kept;
    } else if (old > 0) {
      unlink(measurement_trace(test, old).c_str());
      unlink(measurement_photo(test, old).c_str());
    }
  }
  store::save_json_at(dir + "/index.json", next);
  return seq;
}

void list_measurements(const std::string &test, JsonArray out) {
  if (!available() || !store::safe_id(test))
    return;
  JsonDocument index;
  if (!store::load_json_at(measurements_dir(test) + "/index.json", index))
    return;
  for (JsonVariantConst e : index.as<JsonArrayConst>())
    out.add(e);
}

std::string calibration_file(const std::string &test, int seq, const std::string &name) {
  return calibrations_dir(test) + "/" + number(seq, 4) + "/" + name;
}

int add_calibration(const Calibration &c) {
  if (!available() || !store::safe_id(c.test_id))
    return 0;
  const std::string dir = calibrations_dir(c.test_id);
  make_dirs(dir);
  std::vector<int> seqs = numbers(dir, "");
  const int seq = seqs.empty() ? 1 : seqs.back() + 1;
  make_dirs(dir + "/" + number(seq, 4));
  JsonDocument doc;
  c.to_json(doc.to<JsonObject>());
  if (!store::save_json_at(calibration_file(c.test_id, seq, "calibration.json"), doc))
    return 0;
  // The two photos are copied from the flash of the device
  const std::pair<std::string, const char *> photos[] = {{store::card_photo(c.test_id), "card.jpg"},
                                                         {store::plate_photo(c.test_id), "plate.jpg"}};
  for (const auto &photo : photos) {
    size_t len = 0;
    uint8_t *data = store::read_file(photo.first, len);
    if (data == nullptr)
      continue;
    store::write_at(calibration_file(c.test_id, seq, photo.second), data, len);
    platform::big_free(data);
  }
  seqs.push_back(seq);
  while (seqs.size() > kCalibrationsKept) {
    for (const char *name : {"card.jpg", "plate.jpg", "calibration.json"})
      unlink(calibration_file(c.test_id, seqs.front(), name).c_str());
    rmdir((dir + "/" + number(seqs.front(), 4)).c_str());
    seqs.erase(seqs.begin());
  }
  return seq;
}

void list_calibrations(const std::string &test, JsonArray out) {
  if (!available() || !store::safe_id(test))
    return;
  const std::vector<int> seqs = numbers(calibrations_dir(test), "");
  for (auto it = seqs.rbegin(); it != seqs.rend(); ++it) {
    JsonDocument doc;
    JsonObject o = out.add<JsonObject>();
    o["seq"] = *it;
    if (!store::load_json_at(calibration_file(test, *it, "calibration.json"), doc))
      continue;
    o["created"] = doc["created"];
    o["swatches"] = doc["swatches"].size();
    o["min_step"] = doc["min_step"];
  }
}

std::vector<std::string> tests() {
  std::vector<std::string> names;
  if (!available())
    return names;
  for (const char *kind : {"/measurements", "/calibrations"}) {
    for (const auto &n : folders(g_root + kind)) {
      if (std::find(names.begin(), names.end(), n) == names.end())
        names.push_back(n);
    }
  }
  std::sort(names.begin(), names.end());
  return names;
}

}  // namespace rc::archive
