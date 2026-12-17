#include "rc_advice.h"

#include <cctype>
#include <cmath>
#include <cstdio>
#include <cstdlib>

namespace rc {

// ------------------------------------------------------------------- texts

std::string trimmed(float value, int decimals) {
  char buf[32];
  std::snprintf(buf, sizeof buf, "%.*f", decimals < 0 ? 0 : decimals, static_cast<double>(value));
  std::string s = buf;
  if (s.find('.') != std::string::npos) {
    while (!s.empty() && s.back() == '0')
      s.pop_back();
    if (!s.empty() && s.back() == '.')
      s.pop_back();
  }
  if (s == "-0")
    s = "0";
  return s;
}

int shown_decimals(float value) {
  const float a = std::fabs(value);
  return a >= 100 ? 0 : (a >= 10 ? 1 : 2);
}

std::string format_delta(float delta, int decimals) {
  const std::string s = trimmed(delta, decimals);
  if (s == "0")
    return "=";
  return delta > 0 ? "+" + s : s;
}

namespace {

// Days since 1970-01-01 of a date of the Gregorian calendar
int64_t days_from_civil(int y, int m, int d) {
  y -= m <= 2;
  const int64_t era = (y >= 0 ? y : y - 399) / 400;
  const int yoe = static_cast<int>(y - era * 400);
  const int doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1;
  const int doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
  return era * 146097 + doe - 719468;
}

// `n` digits at `p`, -1 when there are not
int digits(const char *p, int n) {
  int v = 0;
  for (int i = 0; i < n; ++i) {
    if (!std::isdigit(static_cast<unsigned char>(p[i])))
      return -1;
    v = v * 10 + (p[i] - '0');
  }
  return v;
}

bool is_number(JsonVariantConst v) { return v.is<float>() || v.is<int>(); }

std::string text(JsonVariantConst v) { return v.is<const char *>() ? std::string(v.as<const char *>()) : std::string(); }

}  // namespace

uint32_t iso_to_epoch(const char *s) {
  if (s == nullptr)
    return 0;
  size_t len = 0;
  while (s[len] != '\0')
    ++len;
  if (len < 19 || s[4] != '-' || s[7] != '-' || (s[10] != 'T' && s[10] != ' ') || s[13] != ':' || s[16] != ':')
    return 0;
  const int y = digits(s, 4), mo = digits(s + 5, 2), d = digits(s + 8, 2);
  const int h = digits(s + 11, 2), mi = digits(s + 14, 2), se = digits(s + 17, 2);
  if (y < 1970 || mo < 1 || mo > 12 || d < 1 || d > 31 || h < 0 || h > 23 || mi < 0 || mi > 59 || se < 0 || se > 60)
    return 0;
  int64_t t = days_from_civil(y, mo, d) * 86400 + h * 3600 + mi * 60 + se;
  const char *p = s + 19;
  if (*p == '.') {  // fraction of a second
    ++p;
    while (std::isdigit(static_cast<unsigned char>(*p)))
      ++p;
  }
  if (*p == '+' || *p == '-') {
    const int sign = *p == '-' ? -1 : 1;
    const int oh = digits(p + 1, 2);
    if (oh < 0)
      return 0;
    const char *q = p + 3;
    if (*q == ':')
      ++q;
    const int om = *q != '\0' ? digits(q, 2) : 0;
    if (om < 0)
      return 0;
    t -= sign * (oh * 3600 + om * 60);
  }
  return t > 0 ? static_cast<uint32_t>(t) : 0;
}

std::string screen_text(const std::string &text) {
  // Letters of Latin-1 and Latin Extended-A most names use, without their accent
  static const char *const kC3 = "AAAAAAACEEEEIIIIDNOOOOOxOUUUUYTsaaaaaaaceeeeiiiidnooooo/ouuuuyty";
  std::string out;
  for (size_t i = 0; i < text.size(); ++i) {
    const unsigned char c = static_cast<unsigned char>(text[i]);
    if (c < 0x80) {
      out += c >= 0x20 && c < 0x7F ? static_cast<char>(c) : ' ';
      continue;
    }
    // A UTF-8 sequence: its length from the first byte
    const size_t len = c >= 0xF0 ? 4 : (c >= 0xE0 ? 3 : (c >= 0xC0 ? 2 : 1));
    const unsigned char next = i + 1 < text.size() ? static_cast<unsigned char>(text[i + 1]) : 0;
    if (c == 0xC3 && next >= 0x80 && next <= 0xBF) {
      out += kC3[next - 0x80];
    } else if (c == 0xC5 && (next == 0x92 || next == 0x93)) {
      out += next == 0x92 ? "OE" : "oe";
    } else if (c == 0xC2 && next == 0xA0) {
      out += ' ';  // no-break space
    } else {
      out += '?';
    }
    i += len - 1;
  }
  return out;
}

// ------------------------------------------------------------------- trend

void Trend::to_json(JsonObject o) const {
  o["previous"] = serialized(trimmed(this->previous, 3));
  o["previous_time"] = this->previous_time;
  o["delta"] = serialized(trimmed(this->delta, 3));
  o["direction"] = this->direction;
  o["source"] = this->source;
}

Trend local_trend(float value, float previous, uint32_t previous_time, int decimals) {
  Trend t;
  t.known = true;
  t.previous = previous;
  t.previous_time = previous_time;
  t.delta = value - previous;
  t.source = "device";
  // Same value once shown: stable
  const std::string shown = format_delta(t.delta, decimals);
  t.direction = shown == "=" ? "stable" : (t.delta > 0 ? "up" : "down");
  return t;
}

// ------------------------------------------------------------------- advice

std::string DoseAdvice::who() const {
  std::string s = this->device.empty() ? this->source : this->device;
  if (this->head > 0)
    s += " #" + std::to_string(this->head);
  return s;
}

void DoseAdvice::to_json(JsonObject o) const {
  o["id"] = this->id;
  o["source"] = this->source;
  o["device"] = this->device;
  o["head"] = this->head;
  o["name"] = this->name;
  o["unit"] = this->unit;
  o["status"] = this->status;
  o["current"] = serialized(trimmed(this->current, 3));
  if (this->status == "suspect") {
    o["proposed"] = nullptr;
  } else {
    o["proposed"] = serialized(trimmed(this->proposed, 3));
  }
  o["limited"] = this->limited;
  o["outcome"] = this->outcome;
  if (!this->message.empty())
    o["message"] = this->message;
}

void Advice::clear() {
  this->items_.clear();
  this->parameter_.clear();
}

bool Advice::set_report(JsonObjectConst report, const std::string &parameter, Trend &trend) {
  if (report.isNull() || !report["advice"].is<JsonArrayConst>())
    return false;
  const std::string told = text(report["parameter"]);
  if (!told.empty() && told != parameter)
    return false;

  JsonObjectConst previous = report["previous"];
  if (!previous.isNull() && is_number(previous["value"]) && is_number(report["delta"])) {
    trend.known = true;
    trend.previous = previous["value"].as<float>();
    trend.previous_time = iso_to_epoch(previous["at"] | "");
    trend.delta = report["delta"].as<float>();
    trend.direction = text(report["trend"]);
    if (trend.direction != "up" && trend.direction != "down")
      trend.direction = "stable";
    trend.source = "ha";
  }

  this->items_.clear();
  this->parameter_ = parameter;
  for (JsonObjectConst raw : report["advice"].as<JsonArrayConst>()) {
    if (this->items_.size() >= kMax)
      break;
    DoseAdvice a;
    a.id = text(raw["id"]);
    a.status = text(raw["status"]);
    if (a.id.empty() || (a.status != "proposal" && a.status != "confirmed" && a.status != "suspect"))
      continue;
    const bool suspect = a.status == "suspect";
    // A dose to show needs both ends
    if (!suspect && (!is_number(raw["current"]) || !is_number(raw["proposed"])))
      continue;
    a.source = text(raw["source"]);
    a.device = text(raw["device"]);
    a.name = text(raw["name"]);
    a.unit = text(raw["unit"]);
    if (a.unit.empty())
      a.unit = "mL/d";
    a.head = raw["head"] | 0;
    a.current = is_number(raw["current"]) ? raw["current"].as<float>() : 0.0f;
    a.proposed = suspect ? 0.0f : raw["proposed"].as<float>();
    a.limited = raw["limited"] | false;
    this->items_.push_back(a);
  }
  return true;
}

DoseAdvice *Advice::find_(const std::string &id) {
  for (auto &a : this->items_) {
    if (a.id == id)
      return &a;
  }
  return nullptr;
}

const DoseAdvice *Advice::find(const std::string &id) const {
  for (const auto &a : this->items_) {
    if (a.id == id)
      return &a;
  }
  return nullptr;
}

std::vector<const DoseAdvice *> Advice::open() const {
  std::vector<const DoseAdvice *> out;
  for (const auto &a : this->items_) {
    if (a.open())
      out.push_back(&a);
  }
  return out;
}

bool Advice::decline(const std::string &id) {
  DoseAdvice *a = this->find_(id);
  if (a == nullptr || !a->open())
    return false;
  a->outcome = "declined";
  return true;
}

bool Advice::begin_apply(const std::string &id) {
  DoseAdvice *a = this->find_(id);
  // A proposal declined here, or that could not be sent, is still pending in
  // Home Assistant: it can be accepted after all, as long as no newer value
  // replaced it
  if (a == nullptr || a->status != "proposal" ||
      (!a->outcome.empty() && a->outcome != "declined" && a->outcome != "failed"))
    return false;
  a->outcome = "applying";
  a->message.clear();
  return true;
}

void Advice::applied(const std::string &id, bool ok, const std::string &error, JsonObjectConst answer) {
  DoseAdvice *a = this->find_(id);
  if (a == nullptr || a->outcome != "applying")
    return;
  if (!ok || answer.isNull()) {
    a->outcome = "failed";
    a->message = error.empty() ? "no answer" : error;
    return;
  }
  const std::string status = text(answer["status"]);
  const bool applied = answer["applied"] | false;
  if (applied) {
    a->outcome = "applied";
    if (is_number(answer["dose"]))
      a->proposed = answer["dose"].as<float>();
  } else if (status == "confirmed" || status == "stale" || status == "unknown") {
    a->outcome = status;
  } else {
    a->outcome = "failed";
  }
  a->message = text(answer["message"]);
}

void Advice::apply_lost(const std::string &id, const std::string &why) {
  DoseAdvice *a = this->find_(id);
  if (a == nullptr || a->outcome != "applying")
    return;
  a->outcome = "failed";
  a->message = why;
}

void Advice::to_json(JsonArray out) const {
  for (const auto &a : this->items_)
    a.to_json(out.add<JsonObject>());
}

}  // namespace rc
