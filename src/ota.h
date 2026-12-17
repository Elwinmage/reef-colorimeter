// Firmware updates: from the web page (upload of a .bin) or from the GitHub
// release manifest, checked periodically. A downloaded image is written to
// the other OTA partition and only activated when its SHA-256 matches the
// manifest.
#pragma once

#include <Arduino.h>
#include <ArduinoJson.h>

namespace ota {

struct Available {
  bool newer = false;
  String version, url, sha256, notes;
  int size = 0;
};

// Reads the manifest. False on a network or format error.
bool check(Available &out, String &error);
// Downloads and installs; restarts the device on success.
bool install(const Available &a, String &error);
// Called from loop(): periodic check and automatic install (when idle)
void loop(bool idle);
void status(JsonObject out);

// Upload from the web page, chunk by chunk
bool upload_begin(size_t size, String &error);
bool upload_write(const uint8_t *data, size_t len);
bool upload_end(String &error);
void upload_abort();

// "1.2.3" > "1.2.0"; anything that is not a release (dev, git hash) is never newer
int compare_versions(const String &a, const String &b);
bool is_release(const String &v);

}  // namespace ota
