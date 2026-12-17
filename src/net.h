// Network: Wi-Fi station with a fallback access point and captive portal,
// mDNS, clock, and HTTP(S) helpers used by the catalog, OTA and Home
// Assistant clients.
#pragma once

#include <Arduino.h>

#include <functional>

namespace net {

void begin();
void loop();

bool connected();        // station connected to the user's Wi-Fi
bool portal_active();    // access point + captive portal running
String ip();
String ap_name();
int rssi();
bool time_valid();
uint32_t now();          // UNIX time, or 0 when the clock is not set

// Tries the stored credentials again (after a change from the web page)
void reconnect();
// Opens the access point and captive portal now (long press on the button)
void open_portal();

// Lowercase hex SHA-256 of a buffer
String sha256_hex(const uint8_t *data, size_t len);

// A buffer in PSRAM, freed by the destructor
struct Buffer {
  uint8_t *data = nullptr;
  size_t len = 0;
  ~Buffer();
  void clear();
};

struct HttpOptions {
  String bearer;             // Authorization: Bearer ...
  bool insecure = false;     // HTTPS without certificate check (self-signed Home Assistant)
  int timeout_ms = 15000;
  size_t max_size = 512 * 1024;
};

// GET with redirects. Returns the HTTP status (or a negative HTTPClient error).
int get(const String &url, Buffer &out, String &error, const HttpOptions &opt = {});
// POST of a JSON body. The response body is returned in `response` (truncated).
int post_json(const String &url, const String &body, String &response, String &error, const HttpOptions &opt = {});
// GET streamed to a callback (OTA). `total` is the announced size (-1 unknown).
int get_stream(const String &url, const std::function<bool(const uint8_t *, size_t)> &sink, int &total,
               String &error, const HttpOptions &opt = {});

}  // namespace net
