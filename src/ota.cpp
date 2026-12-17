#include "ota.h"

#include <Update.h>
#include <esp_ota_ops.h>
#include <SHA2Builder.h>

#include "board_pins.h"
#include "config.h"
#include "net.h"
#include "version_util.h"

namespace ota {

namespace {

uint32_t s_last_check = 0;  // millis of the last check, 0 = never
bool s_checked = false;
Available s_available;
String s_last_error;
String s_state = "idle";

}  // namespace

int compare_versions(const String &a, const String &b) {
  return colorcore::compare_versions(a.c_str(), b.c_str());
}

bool is_release(const String &v) { return colorcore::is_release(v.c_str()); }

bool check(Available &out, String &error) {
  out = Available();
  net::Buffer buf;
  net::HttpOptions opt;
  opt.max_size = 64 * 1024;
  const int code = net::get(g_config.ota_manifest_url, buf, error, opt);
  if (code != 200) return false;
  JsonDocument doc;
  if (deserializeJson(doc, buf.data, buf.len) != DeserializationError::Ok) {
    error = "manifest unreadable";
    return false;
  }
  out.version = doc["version"] | "";
  out.notes = doc["notes"] | "";
  JsonObjectConst build = doc["builds"][BOARD_ID];
  if (build.isNull()) {
    error = String("no build for ") + BOARD_ID;
    return false;
  }
  out.url = build["url"] | "";
  out.sha256 = build["sha256"] | "";
  out.size = build["size"] | 0;
  if (!is_release(out.version) || out.url.isEmpty() || out.sha256.length() != 64 || out.size <= 0) {
    error = "manifest incomplete";
    return false;
  }
  out.newer = compare_versions(out.version, FW_VERSION) > 0;
  return true;
}

bool install(const Available &a, String &error) {
  s_state = "downloading " + a.version;
  if (!Update.begin(a.size, U_FLASH)) {
    error = Update.errorString();
    s_state = "idle";
    return false;
  }
  SHA256Builder sha;
  sha.begin();
  int total = 0;
  size_t written = 0;
  net::HttpOptions opt;
  opt.timeout_ms = 30000;
  const int code = net::get_stream(
      a.url,
      [&](const uint8_t *d, size_t n) {
        sha.add(d, n);
        if (Update.write(const_cast<uint8_t *>(d), n) != n) return false;
        written += n;
        return true;
      },
      total, error, opt);
  sha.calculate();
  String hex = sha.toString();
  hex.toLowerCase();

  if (code != 200 || written != static_cast<size_t>(a.size)) {
    if (error.isEmpty()) error = "incomplete download";
    Update.abort();
    s_state = "idle";
    return false;
  }
  if (!a.sha256.equalsIgnoreCase(hex)) {
    error = "SHA-256 mismatch, image refused";
    Update.abort();
    s_state = "idle";
    return false;
  }
  if (!Update.end(true)) {
    error = Update.errorString();
    s_state = "idle";
    return false;
  }
  s_state = "restarting into " + a.version;
  delay(500);
  ESP.restart();
  return true;
}

void loop(bool idle) {
  if (!g_config.ota_auto_check || !net::connected()) return;
  const uint32_t interval = static_cast<uint32_t>(g_config.ota_interval_h) * 3600000u;
  // First check a few minutes after the start, then every interval
  const bool due = s_last_check == 0 ? millis() > 180000 : millis() - s_last_check > interval;
  if (!due) return;
  s_last_check = millis();
  String error;
  if (!check(s_available, error)) {
    s_last_error = error;
    return;
  }
  s_checked = true;
  s_last_error = "";
  // Development builds are only updated by hand
  if (s_available.newer && g_config.ota_auto_install && idle && is_release(FW_VERSION)) {
    if (!install(s_available, error)) s_last_error = error;
  }
}

void status(JsonObject o) {
  o["version"] = FW_VERSION;
  o["board"] = BOARD_ID;
  o["state"] = s_state;
  o["checked"] = s_checked;
  if (s_checked) {
    o["available"] = s_available.version;
    o["newer"] = s_available.newer;
  }
  if (s_last_error.length()) o["error"] = s_last_error;
  const esp_partition_t *p = esp_ota_get_running_partition();
  if (p) o["partition"] = p->label;
}

bool upload_begin(size_t size, String &error) {
  if (!Update.begin(size ? size : UPDATE_SIZE_UNKNOWN, U_FLASH)) {
    error = Update.errorString();
    return false;
  }
  s_state = "receiving upload";
  return true;
}

bool upload_write(const uint8_t *data, size_t len) {
  return Update.write(const_cast<uint8_t *>(data), len) == len;
}

bool upload_end(String &error) {
  if (!Update.end(true)) {
    error = Update.errorString();
    s_state = "idle";
    return false;
  }
  s_state = "restarting";
  return true;
}

void upload_abort() {
  Update.abort();
  s_state = "idle";
}

}  // namespace ota
