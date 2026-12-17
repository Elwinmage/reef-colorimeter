#include "ha.h"

#include <ArduinoJson.h>

#include "config.h"
#include "net.h"

namespace ha {

namespace {

String base_url() {
  String u = g_config.ha_url;
  while (u.endsWith("/")) u.remove(u.length() - 1);
  return u;
}

net::HttpOptions options() {
  net::HttpOptions o;
  o.bearer = g_config.ha_token;
  o.insecure = g_config.ha_insecure_tls;
  o.timeout_ms = 10000;
  o.max_size = 16 * 1024;
  return o;
}

}  // namespace

bool configured() {
  return g_config.ha_url.length() && g_config.ha_token.length() && g_config.ha_aquarium.length();
}

int send_water_test(const String &parameter, float value, String &error) {
  if (!configured()) {
    error = "Home Assistant not configured";
    return -1;
  }
  JsonDocument doc;
  doc["aquarium"] = g_config.ha_aquarium;
  doc["parameter"] = parameter;
  // Three decimals are below the resolution of any colour chart
  doc["value"] = serialized(String(value, 3));
  String body, response;
  serializeJson(doc, body);
  const int code = net::post_json(base_url() + "/api/services/reeftank/water_test", body, response, error, options());
  if (code >= 400 && response.length()) error += ": " + response;
  return code;
}

int check(String &message) {
  net::Buffer buf;
  String err;
  const int code = net::get(base_url() + "/api/", buf, err, options());
  if (code == 200) message = "Home Assistant API reachable, token accepted";
  else if (code == 401) message = "token refused (401)";
  else message = err;
  return code;
}

}  // namespace ha
