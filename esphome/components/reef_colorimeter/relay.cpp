#include "relay.h"

namespace colorcore {

namespace {

int hex(char c) {
  if (c >= '0' && c <= '9')
    return c - '0';
  if (c >= 'a' && c <= 'f')
    return c - 'a' + 10;
  if (c >= 'A' && c <= 'F')
    return c - 'A' + 10;
  return -1;
}

std::string decode(const std::string &s) {
  std::string out;
  out.reserve(s.size());
  for (size_t i = 0; i < s.size(); ++i) {
    if (s[i] == '%' && i + 2 < s.size() && hex(s[i + 1]) >= 0 && hex(s[i + 2]) >= 0) {
      out += static_cast<char>(hex(s[i + 1]) * 16 + hex(s[i + 2]));
      i += 2;
    } else {
      out += s[i] == '+' ? ' ' : s[i];
    }
  }
  return out;
}

}  // namespace

RelayPath parse_path(const std::string &path) {
  const size_t q = path.find('?');
  if (q == std::string::npos)
    return {path, ""};
  return {path.substr(0, q), path.substr(q + 1)};
}

std::string RelayPath::param(const std::string &name) const {
  size_t at = 0;
  while (at < this->query.size()) {
    size_t end = this->query.find('&', at);
    if (end == std::string::npos)
      end = this->query.size();
    const std::string item = this->query.substr(at, end - at);
    const size_t eq = item.find('=');
    if (item.substr(0, eq) == name)
      return eq == std::string::npos ? std::string() : decode(item.substr(eq + 1));
    at = end + 1;
  }
  return "";
}

std::string base64(const uint8_t *data, size_t len) {
  static const char *const DIGITS = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
  std::string out;
  out.reserve((len + 2) / 3 * 4);
  for (size_t i = 0; i < len; i += 3) {
    const size_t n = len - i;
    const uint32_t v = (static_cast<uint32_t>(data[i]) << 16) | (n > 1 ? static_cast<uint32_t>(data[i + 1]) << 8 : 0u) |
                       (n > 2 ? static_cast<uint32_t>(data[i + 2]) : 0u);
    out += DIGITS[(v >> 18) & 63];
    out += DIGITS[(v >> 12) & 63];
    out += n > 1 ? DIGITS[(v >> 6) & 63] : '=';
    out += n > 2 ? DIGITS[v & 63] : '=';
  }
  return out;
}

}  // namespace colorcore
