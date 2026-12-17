// What a value means once it is recorded: how it compares with the one
// before, and the dose each dosing pump proposes from it.
//
// The device asks the reeftank integration of Home Assistant to record the
// value and gets this back in the same answer (action reeftank.water_test
// called with a response). A proposed dose is then accepted or declined here
// (screen and buttons, page, Lovelace card): accepted, reeftank.dose_apply
// sets it on the pump; declined, nothing is sent and the proposal stays
// pending in Home Assistant.
//
// No device code: the firmware passes the JSON it received.
#pragma once

#include <cstdint>
#include <string>
#include <vector>

#include "rc_json.h"

namespace rc {

// A value against the one before it
struct Trend {
  bool known = false;          // there is an earlier value
  float previous = 0;
  uint32_t previous_time = 0;  // UNIX time, 0 = unknown
  float delta = 0;
  std::string direction;       // up, down, stable
  std::string source;          // "ha": the history of reeftank; "device": the last results kept here
  void to_json(JsonObject o) const;
};

// Trend from the last value the device kept; `decimals`: digits the value is shown with
Trend local_trend(float value, float previous, uint32_t previous_time, int decimals);

// What a dosing pump makes of the value
struct DoseAdvice {
  std::string id;      // names the proposal for reeftank.dose_apply
  std::string source;  // integration: redsea, aquamedic
  std::string device;  // "ReefDose 4"
  std::string name;    // what the head doses, may be empty
  std::string unit;    // "mL/d"
  // proposal: `proposed` instead of `current`; confirmed: the current dose is
  // right; suspect: the value does not fit the history, test again
  std::string status;
  int head = 0;
  float current = 0, proposed = 0;
  bool limited = false;  // the change was capped by the pump's own limit
  // What became of a proposal: "" (no answer yet), applying, applied,
  // declined, confirmed, stale, unknown, failed
  std::string outcome;
  std::string message;  // why it failed

  // A proposal still waiting for yes or no
  bool open() const { return this->status == "proposal" && this->outcome.empty(); }
  std::string who() const;  // "ReefDose 4 #1"
  void to_json(JsonObject o) const;
};

class Advice {
 public:
  static constexpr size_t kMax = 4;

  void clear();
  bool empty() const { return this->items_.empty(); }
  const std::vector<DoseAdvice> &items() const { return this->items_; }
  const std::string &parameter() const { return this->parameter_; }

  // The answer of reeftank for a value of `parameter`. False when it is not
  // one (older reeftank, another parameter): nothing changes then.
  // Fills `trend` when the answer has an earlier value.
  bool set_report(JsonObjectConst report, const std::string &parameter, Trend &trend);

  const DoseAdvice *find(const std::string &id) const;
  // Proposals waiting for an answer, in order
  std::vector<const DoseAdvice *> open() const;

  // The user said no: nothing is sent. False when it is not an open proposal.
  bool decline(const std::string &id);
  // The user said yes: true when reeftank.dose_apply is to be called
  bool begin_apply(const std::string &id);
  // The answer of reeftank.dose_apply (`ok` false: the call itself failed)
  void applied(const std::string &id, bool ok, const std::string &error, JsonObjectConst answer);
  // No answer came
  void apply_lost(const std::string &id, const std::string &why);

  void to_json(JsonArray out) const;

 protected:
  DoseAdvice *find_(const std::string &id);

  std::vector<DoseAdvice> items_;
  std::string parameter_;
};

// "2.5", "20", "0.35": a number without useless zeros
std::string trimmed(float value, int decimals);
// "+0.3", "-10", "=": a change, with the digits the value is shown with
std::string format_delta(float delta, int decimals);
// Digits a value is shown with on the device
int shown_decimals(float value);
// UNIX time of "2026-12-08T10:00:00+00:00" (fraction and offset optional), 0 when not a date
uint32_t iso_to_epoch(const char *text);
// A name for the small screen, whose font only has plain letters: accents
// are dropped ("Doseur récif" -> "Doseur recif"), anything else unknown
// becomes "?"
std::string screen_text(const std::string &text);

}  // namespace rc
