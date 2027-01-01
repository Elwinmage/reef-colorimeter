// Buttons and small screen: the logic behind them, without any device code.
//
// Whatever the number of buttons (1, 2, 3, an encoder, touch pads), the
// firmware turns them into five inputs: next, previous, ok, timer, back. This
// class turns the inputs into actions and tells what the screen should show.
//
// After a result, Home Assistant may answer with the dose a dosing pump
// proposes: OK on the result opens the question "apply this dose?", OK again
// says yes, any other button says no.
//
// With the menu switched on, the list of tests ends with a MENU entry: OK
// opens a list of pages (measure, timers, results, settings, power off). In
// the menu: next/previous move, OK opens or does, timer goes back one level,
// back leaves the menu.
#pragma once

#include <cstdint>
#include <string>
#include <vector>

#include "timers.h"

namespace colorcore {

enum class UiInput { kNext, kPrevious, kOk, kTimer, kBack };

enum class UiState { kIdle, kMeasuring, kChoose, kResult, kConfirm, kMenu };

struct UiTest {
  std::string id;
  std::string label;    // short, shown large: "NO3"
  std::string name;     // "Red Sea Nitrate"
  uint32_t wait_s = 0;  // reaction time, 0 = none known
  // For the menu
  std::string brand;           // "Red Sea": groups the tests
  bool calibrated = true;      // can be measured
  bool shown = true;           // in the user's list of tests ("My tests")
  uint32_t calibrated_at = 0;  // UNIX time of the calibration, 0 = unknown
  std::string last;            // last value with its unit: "7.4 ppm"
  uint32_t last_at = 0;        // UNIX time of the last value, 0 = unknown
};

// What the menu shows besides the tests, refreshed by the firmware
struct UiInfo {
  size_t queued = 0;           // values waiting for Home Assistant
  bool sound = true;
  bool can_power_off = false;  // a way to sleep is wired (deep sleep)
  int sleep_after_s = 0;       // 0 = never by itself
  std::string ip;              // empty when not connected
  std::string network;         // Wi-Fi name, "hotspot", "none"
  bool ha = false;             // Home Assistant connected
  std::string version;
  int battery = -1;            // percent, -1 = not measured
  float battery_v = 0;         // volts
  bool usb = false;            // on USB power: the cell cannot be measured
  uint32_t now = 0;            // UNIX time, 0 = unknown
};

struct UiAction {
  enum Kind {
    kNone,
    kMeasure,
    kStartTimer,
    kCancelTimer,
    kChoose,
    kDiscard,
    kApplyDose,    // yes to a proposed dose
    kDeclineDose,  // no: nothing is sent to the pump
    // From the menu
    kSendQueue,    // send the values waiting for Home Assistant
    kSetShown,     // test in or out of the user's list: value 1 or 0
    kSetSound,     // value 1 or 0
    kSetSleep,     // value: seconds before sleeping, 0 = never
    kRestart,
    kPowerOff,     // deep sleep until the button is pressed
  } kind = kNone;
  std::string test;  // "auto" or a test id; the id of the proposal for a dose
  int value = 0;
};

// A line of the menu as the screen shows it
struct UiMenuLine {
  std::string text;
  std::string value;    // right-aligned: "On", "5 min", "[x]"
  bool active = true;   // false: information only
};

struct UiResult {
  std::string label;   // "NO3"
  std::string value;   // "7.4"
  std::string unit;    // "ppm"
  std::string status;  // ok, warning, error
  std::string note;    // first reason, or where the value went ("sent", "queued")
  std::string trend;   // against the value before: "-10 (60)", empty when unknown
};

// A dose a dosing pump proposes, waiting for yes or no
struct UiDose {
  std::string id;    // names the proposal
  std::string who;   // "ReefDose 4 #1"
  std::string from;  // "2.1"
  std::string to;    // "2.5"
  std::string unit;  // "mL/d"
};

// Four zones for a 128x64 screen; a 128x32 one shows `big` and `line`
struct UiScreen {
  std::string header;
  std::string big;
  std::string line;
  std::string footer;
  // The same in two short lines, beside `big`, for a 128x32 screen
  std::string side1, side2;
  bool alert = false;  // a vial is waiting to be read
  // In the menu: every line of the page and the one under the cursor
  // (header = title, big = that line, line = its value, footer = "2/5")
  std::vector<UiMenuLine> menu;
  int cursor = -1;
};

class Ui {
 public:
  static constexpr const char *kAuto = "auto";
  // The entry that opens the menu, after the tests (never a test id)
  static constexpr const char *kMenu = "#menu";
  // At most this many tests in a list before they are grouped by brand
  static constexpr size_t kFlatMax = 5;

  // Calibrated tests; "auto" is always the first choice. Keeps the selection when it still exists.
  void set_tests(std::vector<UiTest> tests);
  void set_timers(const TimerQueue *timers) { this->timers_ = timers; }
  // Adds the MENU entry after the tests (off by default)
  void set_menu(bool on);
  void set_info(const UiInfo &info) { this->info_ = info; }
  const UiInfo &info() const { return this->info_; }

  // `stop`: the lists stop at their ends (knob); otherwise they start again,
  // the only way back with one or two buttons
  UiAction input(UiInput in, uint64_t now_ms, bool stop = false);

  // What the firmware tells back
  void on_measure_started();
  void on_result(const UiResult &result, uint64_t now_ms);
  void on_choose(const std::vector<std::string> &candidates);
  void on_message(const std::string &message, uint64_t now_ms);  // error or notice, shown like a result
  // The same with its own header and large text: "DOSE", "2.5", "applied"
  void on_notice(const std::string &header, const std::string &big, const std::string &line, uint64_t now_ms);
  // Home Assistant answered about the value shown: its trend ("-10 (60)")
  void on_trend(const std::string &trend);
  // ...and the doses proposed from it, with what the result screen says about
  // them: "OK: dose 2.1>2.5", "dose 2.1 confirmed", "suspect: test again"
  void on_doses(std::vector<UiDose> doses, const std::string &hint, const std::string &short_hint);
  const std::vector<UiDose> &doses() const { return this->doses_; }
  void on_timer_finished(const std::string &test);
  void tick(uint64_t now_ms);

  UiScreen screen(uint64_t now_ms) const;
  UiState state() const { return this->state_; }
  // The test selected: "auto" while the cursor is on the MENU entry
  const std::string &selected() const;
  bool on_menu_entry() const { return this->selected_ == kMenu; }
  bool select(const std::string &id);
  const std::vector<std::string> &candidates() const { return this->candidates_; }

  // A result or a message goes back to the selection after this long
  void set_result_timeout(uint32_t seconds) { this->result_timeout_s_ = seconds; }
  // The menu closes after this long without a button
  void set_menu_timeout(uint32_t seconds) { this->menu_timeout_s_ = seconds; }

 protected:
  enum class Page {
    kRoot,
    kMeasure,
    kTimers,
    kStartTimer,
    kResults,
    kLastValues,
    kSettings,
    kMyTests,
    kCalibration,
    kSleep,
    kNetwork,
    kSystem,
    kConfirmOff,
    kConfirmRestart,
  };
  // What OK on a line does
  enum class Do { kNone, kOpen, kBack, kMeasure, kStartTimer, kCancelTimer, kSendQueue, kDose, kToggleShown,
                  kCalibration, kSound, kSleep, kRestart, kPowerOff };
  struct Item {
    UiMenuLine line;
    Do what = Do::kNone;
    Page page = Page::kRoot;  // kOpen
    std::string arg;          // brand (kOpen), test id
    int value = 0;
  };
  struct Level {
    Page page;
    std::string brand;  // a test list restricted to one brand
    size_t cursor = 0;
  };

  std::vector<Item> items_(const Level &level, uint64_t now_ms) const;
  std::string title_(const Level &level) const;
  void add_tests_(std::vector<Item> &items, Page page, const std::string &brand) const;
  bool test_in_(Page page, const UiTest &t) const;
  std::string age_(uint32_t at) const;
  UiAction menu_input_(UiInput in, uint64_t now_ms);
  void close_menu_();
  const UiTest *test_(const std::string &id) const;
  std::vector<std::string> choices_() const;
  void move_(int step);
  // Next position in a list of n lines
  size_t step_(size_t at, int step, size_t n) const;
  bool stop_{false};
  std::string label_(const std::string &id) const;

  std::vector<UiTest> tests_;
  const TimerQueue *timers_{nullptr};
  UiState state_{UiState::kIdle};
  std::string selected_{kAuto};
  std::vector<std::string> candidates_;
  UiResult result_;
  bool message_only_{false};
  std::string notice_header_, notice_big_;
  std::vector<UiDose> doses_;  // proposals not answered yet
  std::string dose_hint_, dose_short_hint_;
  uint64_t result_at_ms_{0};
  uint32_t result_timeout_s_{120};
  bool menu_on_{false};
  UiInfo info_;
  std::vector<Level> menu_;     // pages opened, the last one shown
  bool back_to_menu_{false};    // the notice on the screen came from the menu
  uint64_t menu_at_ms_{0};
  uint32_t menu_timeout_s_{60};
};

// Charge of a Li-ion cell from its voltage under a light load: 0 at 3.35 V (the
// device switches off), 100 at 4.17 V. Flat in the middle: +-10 % at best.
int battery_percent(float volts);

// "9d", "3mo", "today"; empty when a time is unknown
std::string format_age(uint32_t at, uint32_t now);

}  // namespace colorcore
