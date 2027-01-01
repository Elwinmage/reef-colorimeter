#include "ui.h"

#include <cstdio>
#include <algorithm>

namespace colorcore {

const UiTest *Ui::test_(const std::string &id) const {
  for (const auto &t : this->tests_) {
    if (t.id == id)
      return &t;
  }
  return nullptr;
}

std::string Ui::label_(const std::string &id) const {
  if (id == kAuto)
    return "AUTO";
  if (id == kMenu)
    return "MENU";
  const UiTest *t = this->test_(id);
  return t != nullptr ? t->label : id;
}

// Tests the buttons go through: calibrated and in the user's list
static bool usable(const UiTest &t) { return t.calibrated && t.shown; }

std::vector<std::string> Ui::choices_() const {
  if (this->state_ == UiState::kChoose)
    return this->candidates_;
  std::vector<std::string> c = {kAuto};
  for (const auto &t : this->tests_) {
    if (usable(t))
      c.push_back(t.id);
  }
  if (this->menu_on_)
    c.push_back(kMenu);
  return c;
}

const std::string &Ui::selected() const {
  static const std::string automatic = kAuto;
  return this->selected_ == kMenu ? automatic : this->selected_;
}

void Ui::set_menu(bool on) {
  this->menu_on_ = on;
  if (!on && this->selected_ == kMenu)
    this->selected_ = kAuto;
}

void Ui::set_tests(std::vector<UiTest> tests) {
  this->tests_ = std::move(tests);
  if (this->selected_ != kAuto && this->selected_ != kMenu) {
    const UiTest *t = this->test_(this->selected_);
    if (t == nullptr || !usable(*t))
      this->selected_ = kAuto;
  }
}

bool Ui::select(const std::string &id) {
  const UiTest *t = this->test_(id);
  if (id != kAuto && (t == nullptr || !t->calibrated))
    return false;
  this->selected_ = id;
  if (this->state_ == UiState::kResult)
    this->state_ = UiState::kIdle;
  return true;
}

size_t Ui::step_(size_t at, int step, size_t n) const {
  if (step > 0)
    return at + 1 < n ? at + 1 : (this->stop_ ? n - 1 : 0);
  return at > 0 ? at - 1 : (this->stop_ ? 0 : n - 1);
}

void Ui::move_(int step) {
  const std::vector<std::string> c = this->choices_();
  if (c.empty())
    return;
  const auto it = std::find(c.begin(), c.end(), this->selected_);
  this->selected_ = c[it == c.end() ? 0 : this->step_(it - c.begin(), step, c.size())];
}

UiAction Ui::input(UiInput in, uint64_t now_ms, bool stop) {
  this->stop_ = stop;
  switch (this->state_) {
    case UiState::kMeasuring:
      return {};  // wait for the result

    case UiState::kMenu:
      return this->menu_input_(in, now_ms);

    case UiState::kResult:
      // A notice opened from the menu goes back to it
      if (this->back_to_menu_ && !this->menu_.empty()) {
        this->back_to_menu_ = false;
        this->state_ = UiState::kMenu;
        this->menu_at_ms_ = now_ms;
        return {};
      }
      // A dose is proposed: OK opens the question
      if (in == UiInput::kOk && !this->doses_.empty()) {
        this->state_ = UiState::kConfirm;
        this->result_at_ms_ = now_ms;
        return {};
      }
      // Any button acknowledges the result
      this->state_ = UiState::kIdle;
      return {};

    case UiState::kConfirm: {
      if (this->doses_.empty()) {
        this->state_ = UiState::kIdle;
        return {};
      }
      // OK says yes, any other button says no; then the next proposal
      const std::string id = this->doses_.front().id;
      this->doses_.erase(this->doses_.begin());
      this->result_at_ms_ = now_ms;
      if (this->doses_.empty())
        this->state_ = UiState::kIdle;
      return {in == UiInput::kOk ? UiAction::kApplyDose : UiAction::kDeclineDose, id};
    }

    case UiState::kChoose:
      switch (in) {
        case UiInput::kNext:
          this->move_(1);
          return {};
        case UiInput::kPrevious:
          this->move_(-1);
          return {};
        case UiInput::kOk:
          return {UiAction::kChoose, this->selected_};
        default: {
          this->state_ = UiState::kIdle;
          this->selected_ = kAuto;
          return {UiAction::kDiscard, ""};
        }
      }

    case UiState::kIdle:
      switch (in) {
        case UiInput::kNext:
          this->move_(1);
          return {};
        case UiInput::kPrevious:
          this->move_(-1);
          return {};
        case UiInput::kOk:
          if (this->selected_ == kMenu) {
            this->menu_ = {Level{Page::kRoot, "", 0}};
            this->menu_at_ms_ = now_ms;
            this->state_ = UiState::kMenu;
            return {};
          }
          return {UiAction::kMeasure, this->selected_};
        case UiInput::kTimer: {
          if (this->selected_ == kAuto || this->selected_ == kMenu)
            return {};  // a timer belongs to a test
          if (this->timers_ != nullptr && this->timers_->has(this->selected_))
            return {UiAction::kCancelTimer, this->selected_};
          const UiTest *t = this->test_(this->selected_);
          if (t == nullptr || t->wait_s == 0)
            return {};
          return {UiAction::kStartTimer, this->selected_};
        }
        case UiInput::kBack:
          // A vial that waits is dismissed; otherwise back to the automatic choice
          if (this->timers_ != nullptr && this->timers_->is_ready(this->selected_))
            return {UiAction::kCancelTimer, this->selected_};
          this->selected_ = kAuto;
          return {};
      }
  }
  return {};
}

void Ui::on_measure_started() {
  this->state_ = UiState::kMeasuring;
  this->menu_.clear();
  this->back_to_menu_ = false;
  // Another vial: the question about the value before is closed here (the
  // proposal stays pending in Home Assistant)
  this->doses_.clear();
  this->dose_hint_.clear();
  this->dose_short_hint_.clear();
}

void Ui::on_result(const UiResult &result, uint64_t now_ms) {
  this->result_ = result;
  this->back_to_menu_ = false;
  this->message_only_ = false;
  // The doses proposed belonged to the value before
  this->doses_.clear();
  this->dose_hint_.clear();
  this->dose_short_hint_.clear();
  this->result_at_ms_ = now_ms;
  this->state_ = UiState::kResult;
  if (this->test_(this->selected_) == nullptr)
    this->selected_ = kAuto;  // leaves the list of candidates
}

void Ui::on_choose(const std::vector<std::string> &candidates) {
  this->candidates_ = candidates;
  if (candidates.empty()) {
    this->state_ = UiState::kIdle;
    return;
  }
  this->state_ = UiState::kChoose;
  this->selected_ = candidates.front();
}

void Ui::on_trend(const std::string &trend) { this->result_.trend = trend; }

void Ui::on_doses(std::vector<UiDose> doses, const std::string &hint, const std::string &short_hint) {
  this->doses_ = std::move(doses);
  this->dose_hint_ = hint;
  this->dose_short_hint_ = short_hint;
  if (this->state_ == UiState::kConfirm && this->doses_.empty())
    this->state_ = UiState::kIdle;
}

void Ui::on_notice(const std::string &header, const std::string &big, const std::string &line, uint64_t now_ms) {
  this->on_message(line, now_ms);
  this->notice_header_ = header;
  this->notice_big_ = big;
}

void Ui::on_message(const std::string &message, uint64_t now_ms) {
  this->result_ = UiResult();
  this->back_to_menu_ = false;
  this->result_.note = message;
  this->message_only_ = true;
  this->notice_header_ = "!";
  this->notice_big_ = "--";
  this->result_at_ms_ = now_ms;
  this->state_ = UiState::kResult;
  if (this->selected_ != kAuto && this->test_(this->selected_) == nullptr)
    this->selected_ = kAuto;
}

void Ui::on_timer_finished(const std::string &test) {
  // The vial to read next is known: its test is selected, unless the user is
  // in the middle of something
  if (this->state_ == UiState::kMeasuring || this->state_ == UiState::kChoose || this->state_ == UiState::kMenu)
    return;
  if (this->test_(test) == nullptr)
    return;
  // An older vial that still waits keeps the selection
  if (this->timers_ != nullptr && this->timers_->is_ready(this->selected_) && this->selected_ != test)
    return;
  this->selected_ = test;
  this->state_ = UiState::kIdle;
}

void Ui::tick(uint64_t now_ms) {
  // A menu left alone closes
  if (this->state_ == UiState::kMenu && this->menu_timeout_s_ > 0 &&
      now_ms - this->menu_at_ms_ >= static_cast<uint64_t>(this->menu_timeout_s_) * 1000u) {
    this->close_menu_();
    return;
  }
  // A question left unanswered is a no: the proposal stays pending
  if ((this->state_ == UiState::kResult || this->state_ == UiState::kConfirm) && this->result_timeout_s_ > 0 &&
      now_ms - this->result_at_ms_ >= static_cast<uint64_t>(this->result_timeout_s_) * 1000u) {
    this->state_ = UiState::kIdle;
    this->menu_.clear();
    this->back_to_menu_ = false;
  }
}

UiScreen Ui::screen(uint64_t now_ms) const {
  UiScreen s;
  const std::vector<std::string> ready = this->timers_ != nullptr ? this->timers_->ready() : std::vector<std::string>();
  s.alert = !ready.empty();

  // Footer: the vial that waits, else the next timer to finish
  if (this->timers_ != nullptr) {
    const auto running = this->timers_->running();
    if (!ready.empty()) {
      s.footer = "READY " + this->label_(ready.front());
      if (ready.size() > 1)
        s.footer += " +" + std::to_string(ready.size() - 1);
    } else if (!running.empty()) {
      s.footer = this->label_(running.front().test) + " " +
                 format_duration(this->timers_->remaining_s(running.front().test, now_ms));
      if (running.size() > 1)
        s.footer += " +" + std::to_string(running.size() - 1);
    }
  }

  switch (this->state_) {
    case UiState::kMeasuring:
      s.header = this->label_(this->selected_);
      s.big = "...";
      s.line = "Measuring";
      s.side1 = s.line;
      s.side2 = s.footer;
      break;

    case UiState::kChoose: {
      const UiTest *t = this->test_(this->selected_);
      s.header = "WHICH TEST?";
      s.big = this->label_(this->selected_);
      s.line = t != nullptr ? t->name : "";
      s.footer = "OK = confirm";
      s.side1 = "which test?";
      s.side2 = s.line;
      break;
    }

    case UiState::kResult:
      if (this->message_only_) {
        s.header = this->notice_header_;
        s.big = this->notice_big_;
        s.line = this->result_.note;
        s.side1 = s.line;
        if (!this->doses_.empty()) {
          // Another proposal still waits
          s.footer = this->dose_hint_;
          s.side2 = this->dose_short_hint_;
        }
      } else {
        s.header = this->result_.label + " " + this->result_.status;
        s.big = this->result_.value;
        s.line = this->result_.unit;
        s.side1 = this->result_.label + " " + this->result_.unit;
        s.side2 = this->result_.status + (this->result_.note.empty() ? "" : " " + this->result_.note);
        if (!this->result_.trend.empty()) {
          // The trend takes the line, where the value went moves to the header
          s.line += " " + this->result_.trend;
          if (!this->result_.note.empty())
            s.header += " " + this->result_.note;
          s.side2 = this->result_.trend;
        } else if (!this->result_.note.empty()) {
          s.line += " " + this->result_.note;
        }
        if (!this->dose_hint_.empty()) {
          s.footer = this->dose_hint_;
          s.side2 = this->dose_short_hint_;
        }
      }
      break;

    case UiState::kConfirm: {
      if (this->doses_.empty())
        break;
      const UiDose &d = this->doses_.front();
      s.header = d.who;
      s.big = d.to;
      s.line = d.from + " > " + d.to + " " + d.unit;
      s.footer = "OK = apply";
      s.side1 = d.from + ">" + d.to + " " + d.unit;
      s.side2 = s.footer;
      break;
    }

    case UiState::kIdle: {
      std::vector<std::string> c = this->choices_();
      if (this->menu_on_)
        c.pop_back();  // the MENU entry is not a test
      s.big = this->label_(this->selected_);
      if (this->selected_ == kMenu) {
        s.header = "MENU";
        s.line = "OK = open";
        s.side1 = s.line;
        s.side2 = s.footer;
        break;
      }
      const auto it = std::find(c.begin(), c.end(), this->selected_);
      s.header = "TEST " + std::to_string(it == c.end() ? 1 : (it - c.begin()) + 1) + "/" + std::to_string(c.size());
      const UiTest *t = this->test_(this->selected_);
      s.side2 = s.footer;
      if (t == nullptr) {
        s.line = "by colour";
      } else if (this->timers_ != nullptr && this->timers_->is_ready(t->id)) {
        s.line = "ready: OK to read";
        s.side1 = "ready: OK";
      } else if (this->timers_ != nullptr && this->timers_->is_running(t->id)) {
        s.line = format_duration(this->timers_->remaining_s(t->id, now_ms)) + " left";
      } else {
        s.line = t->name;
      }
      if (s.side1.empty())
        s.side1 = s.line;
      break;
    }

    case UiState::kMenu: {
      if (this->menu_.empty())
        break;
      const Level &level = this->menu_.back();
      const std::vector<Item> items = this->items_(level, now_ms);
      s.header = this->title_(level);
      for (const auto &i : items)
        s.menu.push_back(i.line);
      if (items.empty())
        break;
      s.cursor = static_cast<int>(std::min(level.cursor, items.size() - 1));
      s.big = items[s.cursor].line.text;
      s.line = items[s.cursor].line.value;
      s.footer = std::to_string(s.cursor + 1) + "/" + std::to_string(items.size());
      s.side1 = s.big;
      s.side2 = s.line;
      break;
    }
  }
  return s;
}

// ===================================================================== menu

std::string format_age(uint32_t at, uint32_t now) {
  if (at == 0 || now == 0 || now < at)
    return "";
  const uint32_t days = (now - at) / 86400u;
  if (days == 0)
    return "today";
  if (days < 60)
    return std::to_string(days) + "d";
  return std::to_string(days / 30) + "mo";
}

// "Never", "5 min", "1 h"
static std::string sleep_text(int s) {
  if (s <= 0)
    return "Never";
  if (s < 3600)
    return std::to_string((s + 59) / 60) + " min";
  return std::to_string(s / 3600) + " h";
}

std::string Ui::age_(uint32_t at) const { return format_age(at, this->info_.now); }

void Ui::close_menu_() {
  this->menu_.clear();
  this->back_to_menu_ = false;
  if (this->state_ == UiState::kMenu)
    this->state_ = UiState::kIdle;
}

// Which tests a page lists
bool Ui::test_in_(Page page, const UiTest &t) const {
  switch (page) {
    case Page::kMeasure:
      return usable(t);
    case Page::kStartTimer:
      return usable(t) && t.wait_s > 0 && (this->timers_ == nullptr || !this->timers_->has(t.id));
    case Page::kLastValues:
      return t.shown && !t.last.empty();
    case Page::kMyTests:
    case Page::kCalibration:
      return true;
    default:
      return false;
  }
}

// The tests of a page: one line each when they are few (or when a brand is
// open), else one line per brand that opens its tests
void Ui::add_tests_(std::vector<Item> &items, Page page, const std::string &brand) const {
  std::vector<const UiTest *> list;
  std::vector<std::string> brands;
  for (const auto &t : this->tests_) {
    if (!this->test_in_(page, t) || (!brand.empty() && t.brand != brand))
      continue;
    list.push_back(&t);
    if (std::find(brands.begin(), brands.end(), t.brand) == brands.end())
      brands.push_back(t.brand);
  }
  if (brand.empty() && list.size() > kFlatMax && brands.size() > 1) {
    for (const auto &b : brands) {
      const auto n = std::count_if(list.begin(), list.end(), [&b](const UiTest *t) { return t->brand == b; });
      Item i;
      i.line.text = b.empty() ? "Other" : b;
      i.line.value = std::to_string(n);
      i.what = Do::kOpen;
      i.page = page;
      i.arg = b;
      items.push_back(i);
    }
    return;
  }
  // The brand is in the title, or the same for every line: the label alone
  const bool with_brand = brand.empty() && brands.size() > 1;
  for (const UiTest *t : list) {
    Item i;
    i.line.text = with_brand && !t->brand.empty() ? t->brand + " " + t->label : t->label;
    i.arg = t->id;
    switch (page) {
      case Page::kMeasure:
        i.what = Do::kMeasure;
        break;
      case Page::kStartTimer:
        i.what = Do::kStartTimer;
        i.line.value = format_duration(static_cast<int32_t>(t->wait_s));
        break;
      case Page::kLastValues: {
        const std::string age = this->age_(t->last_at);
        i.line.value = t->last + (age.empty() ? "" : " " + age);
        i.line.active = false;
        break;
      }
      case Page::kMyTests:
        i.what = Do::kToggleShown;
        i.line.value = t->shown ? "[x]" : "[ ]";
        break;
      case Page::kCalibration:
        i.what = Do::kCalibration;
        if (!t->calibrated) {
          i.line.value = "--";
        } else {
          // Calibrated more than a year ago: the card may have faded
          const std::string age = this->age_(t->calibrated_at);
          const bool old = t->calibrated_at != 0 && this->info_.now > t->calibrated_at &&
                           this->info_.now - t->calibrated_at > 365u * 86400u;
          i.line.value = (old ? "!" : "") + (age.empty() ? std::string("ok") : age);
        }
        break;
      default:
        break;
    }
    items.push_back(i);
  }
}

std::vector<Ui::Item> Ui::items_(const Level &level, uint64_t now_ms) const {
  std::vector<Item> items;
  auto open = [&items](const std::string &text, Page page, const std::string &value = "") {
    Item i;
    i.line.text = text;
    i.line.value = value;
    i.what = Do::kOpen;
    i.page = page;
    items.push_back(i);
  };
  auto act = [&items](const std::string &text, Do what, const std::string &value = "", const std::string &arg = "",
                      int v = 0) {
    Item i;
    i.line.text = text;
    i.line.value = value;
    i.what = what;
    i.arg = arg;
    i.value = v;
    items.push_back(i);
  };
  auto info = [&items](const std::string &text, const std::string &value) {
    Item i;
    i.line.text = text;
    i.line.value = value;
    i.line.active = false;
    items.push_back(i);
  };
  const size_t timers = this->timers_ != nullptr ? this->timers_->all().size() : 0;

  switch (level.page) {
    case Page::kRoot: {
      open("Measure", Page::kMeasure);
      open("Timers", Page::kTimers, timers > 0 ? std::to_string(timers) : "");
      const size_t waiting = this->info_.queued + this->doses_.size();
      open("Results", Page::kResults, waiting > 0 ? std::to_string(waiting) : "");
      open("Settings", Page::kSettings);
      if (this->info_.can_power_off)
        open("Power off", Page::kConfirmOff);
      act("< Close", Do::kBack);
      return items;
    }
    case Page::kMeasure:
      if (level.brand.empty())
        act("Auto", Do::kMeasure, "colour", kAuto);
      this->add_tests_(items, level.page, level.brand);
      break;
    case Page::kTimers:
      if (this->timers_ != nullptr) {
        // OK on a running timer cancels it
        for (const auto &t : this->timers_->all()) {
          act(this->label_(t.test), Do::kCancelTimer,
              t.ready ? "ready" : format_duration(this->timers_->remaining_s(t.test, now_ms)), t.test);
        }
      }
      for (const auto &t : this->tests_) {
        if (this->test_in_(Page::kStartTimer, t)) {
          open("Start...", Page::kStartTimer);
          break;
        }
      }
      break;
    case Page::kStartTimer:
    case Page::kLastValues:
    case Page::kMyTests:
    case Page::kCalibration:
      this->add_tests_(items, level.page, level.brand);
      break;
    case Page::kResults:
      if (this->info_.queued > 0)
        act("Send waiting", Do::kSendQueue, std::to_string(this->info_.queued));
      if (!this->doses_.empty())
        act("Dose to confirm", Do::kDose, std::to_string(this->doses_.size()));
      open("Last values", Page::kLastValues);
      break;
    case Page::kSettings: {
      const auto shown = std::count_if(this->tests_.begin(), this->tests_.end(), [](const UiTest &t) { return t.shown; });
      open("My tests", Page::kMyTests, std::to_string(shown) + "/" + std::to_string(this->tests_.size()));
      open("Calibration", Page::kCalibration);
      act("Sound", Do::kSound, this->info_.sound ? "On" : "Off");
      if (this->info_.can_power_off) {
        const int s = this->info_.sleep_after_s;
        open("Sleep after", Page::kSleep, sleep_text(s));
      }
      open("Network", Page::kNetwork);
      open("System", Page::kSystem);
      break;
    }
    case Page::kSleep:
      for (const int s : {0, 60, 120, 300, 600, 1800, 3600}) {
        act(sleep_text(s), Do::kSleep,
            s == this->info_.sleep_after_s ? "*" : "", "", s);
      }
      break;
    case Page::kNetwork:
      info("IP", this->info_.ip.empty() ? "--" : this->info_.ip);
      info("Wi-Fi", this->info_.network.empty() ? "none" : this->info_.network);
      info("Home Assistant", this->info_.ha ? "yes" : "no");
      break;
    case Page::kSystem:
      info("Version", this->info_.version);
      if (this->info_.usb) {
        info("Battery", "on USB");
      } else if (this->info_.battery >= 0) {
        char text[24];
        snprintf(text, sizeof(text), "%.2fV %d%%", this->info_.battery_v, this->info_.battery);
        info("Battery", text);
      }
      open("Restart", Page::kConfirmRestart);
      break;
    case Page::kConfirmOff:
      act("No", Do::kBack);
      act("Yes", Do::kPowerOff);
      if (timers > 0)
        info("Timers are lost", "");
      info("Wake: press", "");
      return items;
    case Page::kConfirmRestart:
      act("No", Do::kBack);
      act("Yes", Do::kRestart);
      return items;
  }
  act("< Back", Do::kBack);
  return items;
}

std::string Ui::title_(const Level &level) const {
  if (!level.brand.empty())
    return level.brand;
  switch (level.page) {
    case Page::kRoot:
      // The version of the firmware, seen as soon as the menu opens
      return this->info_.version.empty() ? "MENU" : "MENU v" + this->info_.version;
    case Page::kMeasure:
      return "MEASURE";
    case Page::kTimers:
      return "TIMERS";
    case Page::kStartTimer:
      return "START TIMER";
    case Page::kResults:
      return "RESULTS";
    case Page::kLastValues:
      return "LAST VALUES";
    case Page::kSettings:
      return "SETTINGS";
    case Page::kMyTests:
      return "MY TESTS";
    case Page::kCalibration:
      return "CALIBRATION";
    case Page::kSleep:
      return "SLEEP AFTER";
    case Page::kNetwork:
      return "NETWORK";
    case Page::kSystem:
      return "SYSTEM";
    case Page::kConfirmOff:
      return "POWER OFF?";
    case Page::kConfirmRestart:
      return "RESTART?";
  }
  return "";
}

UiAction Ui::menu_input_(UiInput in, uint64_t now_ms) {
  this->menu_at_ms_ = now_ms;
  if (this->menu_.empty()) {
    this->state_ = UiState::kIdle;
    return {};
  }
  Level &level = this->menu_.back();
  const std::vector<Item> items = this->items_(level, now_ms);
  const size_t n = items.size();
  if (n == 0) {
    this->close_menu_();
    return {};
  }
  level.cursor = std::min(level.cursor, n - 1);
  switch (in) {
    case UiInput::kNext:
      level.cursor = this->step_(level.cursor, 1, n);
      return {};
    case UiInput::kPrevious:
      level.cursor = this->step_(level.cursor, -1, n);
      return {};
    case UiInput::kTimer:  // long press: one level up
      this->menu_.pop_back();
      if (this->menu_.empty())
        this->close_menu_();
      return {};
    case UiInput::kBack:  // hold: out of the menu
      this->close_menu_();
      return {};
    case UiInput::kOk:
      break;
  }

  const Item item = items[level.cursor];
  switch (item.what) {
    case Do::kNone:
      return {};
    case Do::kOpen:
      this->menu_.push_back(Level{item.page, item.page == level.page ? item.arg : "", 0});
      return {};
    case Do::kBack:
      this->menu_.pop_back();
      if (this->menu_.empty())
        this->close_menu_();
      return {};
    case Do::kMeasure:
      // The measurement takes the screen; its test stays selected afterwards
      this->selected_ = item.arg;
      this->close_menu_();
      return {UiAction::kMeasure, item.arg};
    case Do::kStartTimer:
      // Back to the test, whose screen counts down
      this->selected_ = item.arg;
      this->close_menu_();
      return {UiAction::kStartTimer, item.arg};
    case Do::kCancelTimer:
      return {UiAction::kCancelTimer, item.arg};
    case Do::kSendQueue:
      return {UiAction::kSendQueue, ""};
    case Do::kDose:
      if (this->doses_.empty())
        return {};
      this->close_menu_();
      this->state_ = UiState::kConfirm;
      this->result_at_ms_ = now_ms;
      return {};
    case Do::kToggleShown: {
      for (auto &t : this->tests_) {
        if (t.id != item.arg)
          continue;
        t.shown = !t.shown;  // at once on the screen; the firmware keeps it
        if (!t.shown && this->selected_ == t.id)
          this->selected_ = kAuto;
        return {UiAction::kSetShown, t.id, t.shown ? 1 : 0};
      }
      return {};
    }
    case Do::kCalibration: {
      // A calibration places the swatches on a photo: only the page can do it
      const UiTest *t = this->test_(item.arg);
      this->on_notice("CALIBRATE", t != nullptr ? t->label : item.arg,
                      this->info_.ip.empty() ? "on the web page" : "on " + this->info_.ip, now_ms);
      this->back_to_menu_ = true;
      return {};
    }
    case Do::kSound:
      this->info_.sound = !this->info_.sound;
      return {UiAction::kSetSound, "", this->info_.sound ? 1 : 0};
    case Do::kSleep:
      this->info_.sleep_after_s = item.value;
      this->menu_.pop_back();
      return {UiAction::kSetSleep, "", item.value};
    case Do::kRestart:
      this->close_menu_();
      return {UiAction::kRestart, ""};
    case Do::kPowerOff:
      this->close_menu_();
      return {UiAction::kPowerOff, ""};
  }
  return {};
}

int battery_percent(float volts) {
  static constexpr struct { float v; int pct; } kCurve[] = {
      {3.35f, 0},  {3.50f, 4},  {3.60f, 8},  {3.68f, 15}, {3.73f, 25}, {3.77f, 35}, {3.80f, 45},
      {3.84f, 55}, {3.89f, 65}, {3.95f, 74}, {4.02f, 83}, {4.10f, 92}, {4.17f, 100}};
  if (!(volts > kCurve[0].v))
    return 0;
  for (size_t i = 1; i < sizeof(kCurve) / sizeof(kCurve[0]); ++i) {
    const auto &a = kCurve[i - 1], &b = kCurve[i];
    if (volts < b.v)
      return static_cast<int>(a.pct + (volts - a.v) / (b.v - a.v) * (b.pct - a.pct) + 0.5f);
  }
  return 100;
}

}  // namespace colorcore
