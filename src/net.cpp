#include "net.h"

#include <DNSServer.h>
#include <ESPmDNS.h>
#include <HTTPClient.h>
#include <NetworkClientSecure.h>
#include <WiFi.h>
#include <esp_heap_caps.h>
#include <SHA2Builder.h>

#include <memory>

#include "board_pins.h"
#include "config.h"
#include "generated/ca_roots.h"

namespace net {

namespace {

DNSServer s_dns;
bool s_portal = false;
bool s_mdns = false;
bool s_time_started = false;
uint32_t s_last_attempt = 0;
uint32_t s_connected_since = 0;
uint32_t s_disconnected_since = 0;
String s_ap_name;

const char *kApPassword = "reefcolorimeter";
constexpr uint32_t kRetryMs = 60000;       // new station attempt while disconnected
constexpr uint32_t kPortalAfterMs = 30000;  // disconnected this long: open the portal
constexpr uint32_t kPortalCloseMs = 60000;  // connected this long: close the portal

String hostname() {
  String h;
  for (char c : g_config.device_name) {
    if (isalnum(static_cast<unsigned char>(c))) h += static_cast<char>(tolower(c));
    else if (c == '-' || c == ' ' || c == '_') h += '-';
  }
  return h.length() ? h : String("reef-colorimeter");
}

void start_portal() {
  if (s_portal) return;
  WiFi.mode(WIFI_AP_STA);
  WiFi.softAP(s_ap_name.c_str(), kApPassword);
  s_dns.setErrorReplyCode(DNSReplyCode::NoError);
  s_dns.start(53, "*", WiFi.softAPIP());
  s_portal = true;
  log_i("portal %s on %s", s_ap_name.c_str(), WiFi.softAPIP().toString().c_str());
}

void stop_portal() {
  if (!s_portal) return;
  s_dns.stop();
  WiFi.softAPdisconnect(true);
  WiFi.mode(WIFI_STA);
  s_portal = false;
}

void try_station() {
  s_last_attempt = millis();
  if (g_config.wifi_ssid.isEmpty()) return;
  WiFi.begin(g_config.wifi_ssid.c_str(), g_config.wifi_password.c_str());
}

void on_connected() {
  if (!s_mdns && MDNS.begin(hostname().c_str())) {
    MDNS.addService("http", "tcp", 80);
    s_mdns = true;
  }
  if (!s_time_started) {
    configTime(0, 0, "pool.ntp.org", "time.google.com");
    s_time_started = true;
  }
}

std::unique_ptr<NetworkClient> make_client(const String &url, bool insecure) {
  if (url.startsWith("https://")) {
    auto *c = new NetworkClientSecure();
    if (insecure) c->setInsecure();
    else c->setCACert(CA_ROOTS_PEM);
    return std::unique_ptr<NetworkClient>(c);
  }
  return std::unique_ptr<NetworkClient>(new NetworkClient());
}

void prepare(HTTPClient &http, const HttpOptions &opt) {
  http.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS);
  http.setRedirectLimit(5);
  http.setTimeout(opt.timeout_ms);
  http.setConnectTimeout(opt.timeout_ms);
  http.setUserAgent(String("reef-colorimeter/") + FW_VERSION);
  if (opt.bearer.length()) http.addHeader("Authorization", "Bearer " + opt.bearer);
}

}  // namespace

void begin() {
  uint8_t mac[6];
  WiFi.macAddress(mac);
  char suffix[8];
  snprintf(suffix, sizeof suffix, "%02X%02X", mac[4], mac[5]);
  s_ap_name = String("ReefColorimeter-") + suffix;

  WiFi.persistent(false);
  WiFi.mode(WIFI_STA);
  WiFi.setHostname(hostname().c_str());
  WiFi.setAutoReconnect(true);
  if (g_config.wifi_ssid.isEmpty()) {
    start_portal();
    return;
  }
  try_station();
  const uint32_t t0 = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - t0 < 15000) delay(100);
  if (WiFi.status() == WL_CONNECTED) {
    s_connected_since = millis();
    on_connected();
  } else {
    s_disconnected_since = millis();
    start_portal();
  }
}

void loop() {
  if (s_portal) s_dns.processNextRequest();
  const bool up = WiFi.status() == WL_CONNECTED;
  const uint32_t t = millis();
  if (up) {
    if (!s_connected_since) {
      s_connected_since = t;
      on_connected();
    }
    s_disconnected_since = 0;
    if (s_portal && t - s_connected_since > kPortalCloseMs) stop_portal();
  } else {
    s_connected_since = 0;
    if (!s_disconnected_since) s_disconnected_since = t;
    if (!s_portal && t - s_disconnected_since > kPortalAfterMs) start_portal();
    if (t - s_last_attempt > kRetryMs) try_station();
  }
}

bool connected() { return WiFi.status() == WL_CONNECTED; }
bool portal_active() { return s_portal; }
String ip() { return connected() ? WiFi.localIP().toString() : WiFi.softAPIP().toString(); }
String ap_name() { return s_ap_name; }
int rssi() { return connected() ? WiFi.RSSI() : 0; }

bool time_valid() { return time(nullptr) > 1700000000; }
uint32_t now() { return time_valid() ? static_cast<uint32_t>(time(nullptr)) : 0; }

void open_portal() {
  start_portal();
  // Stays open at least kPortalCloseMs, even when the station is connected
  s_connected_since = millis();
}

void reconnect() {
  WiFi.disconnect(false);
  s_disconnected_since = millis();
  try_station();
}

String sha256_hex(const uint8_t *data, size_t len) {
  SHA256Builder sha;
  sha.begin();
  sha.add(data, len);
  sha.calculate();
  String hex = sha.toString();
  hex.toLowerCase();
  return hex;
}

Buffer::~Buffer() { clear(); }

void Buffer::clear() {
  if (data) heap_caps_free(data);
  data = nullptr;
  len = 0;
}

int get_stream(const String &url, const std::function<bool(const uint8_t *, size_t)> &sink, int &total,
               String &error, const HttpOptions &opt) {
  total = -1;
  if (!connected()) {
    error = "no network";
    return -1;
  }
  auto client = make_client(url, opt.insecure);
  HTTPClient http;
  if (!http.begin(*client, url)) {
    error = "bad url";
    return -1;
  }
  prepare(http, opt);
  const int code = http.GET();
  if (code != HTTP_CODE_OK) {
    error = code < 0 ? HTTPClient::errorToString(code) : String("HTTP ") + code;
    http.end();
    return code;
  }
  total = http.getSize();
  NetworkClient *stream = http.getStreamPtr();
  std::unique_ptr<uint8_t[]> chunk(new uint8_t[2048]);
  int got = 0;
  uint32_t last = millis();
  while (total < 0 || got < total) {
    const int avail = stream->available();
    if (avail > 0) {
      const int n = stream->readBytes(chunk.get(), std::min(avail, 2048));
      if (n <= 0) continue;
      if (!sink(chunk.get(), n)) {
        error = "aborted";
        http.end();
        return -2;
      }
      got += n;
      last = millis();
    } else if (!stream->connected() && total < 0) {
      break;  // unknown length: the end of the connection is the end of the body
    } else if (millis() - last > static_cast<uint32_t>(opt.timeout_ms)) {
      error = "timeout";
      http.end();
      return -3;
    } else {
      delay(2);
    }
  }
  http.end();
  return code;
}

int get(const String &url, Buffer &out, String &error, const HttpOptions &opt) {
  out.clear();
  size_t cap = 0;
  int total = -1;
  bool too_big = false;
  const int code = get_stream(
      url,
      [&](const uint8_t *d, size_t n) {
        if (out.len + n > opt.max_size) {
          too_big = true;
          return false;
        }
        if (out.len + n > cap) {
          const size_t want = std::max(cap * 2, out.len + n + 4096);
          auto *p = static_cast<uint8_t *>(heap_caps_realloc(out.data, want, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT));
          if (!p) return false;
          out.data = p;
          cap = want;
        }
        memcpy(out.data + out.len, d, n);
        out.len += n;
        return true;
      },
      total, error, opt);
  if (too_big) error = "too big";
  if (code != HTTP_CODE_OK) out.clear();
  return code;
}

int post_json(const String &url, const String &body, String &response, String &error, const HttpOptions &opt) {
  if (!connected()) {
    error = "no network";
    return -1;
  }
  auto client = make_client(url, opt.insecure);
  HTTPClient http;
  if (!http.begin(*client, url)) {
    error = "bad url";
    return -1;
  }
  prepare(http, opt);
  http.addHeader("Content-Type", "application/json");
  const int code = http.POST(body);
  if (code < 0) error = HTTPClient::errorToString(code);
  else {
    response = http.getString();
    if (response.length() > 512) response = response.substring(0, 512);
    if (code < 200 || code >= 300) error = String("HTTP ") + code;
  }
  http.end();
  return code;
}

}  // namespace net
