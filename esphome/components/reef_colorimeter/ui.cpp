#include "ui.h"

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
  const UiTest *t = this->test_(id);
  return t != nullptr ? t->label : id;
}

std::vector<std::string> Ui::choices_() const {
  if (this->state_ == UiState::kChoose)
    return this->candidates_;
  std::vector<std::string> c = {kAuto};
  for (const auto &t : this->tests_)
    c.push_back(t.id);
  return c;
}

void Ui::set_tests(std::vector<UiTest> tests) {
  this->tests_ = std::move(tests);
  if (this->selected_ != kAuto && this->test_(this->selected_) == nullptr)
    this->selected_ = kAuto;
}

bool Ui::select(const std::string &id) {
  if (id != kAuto && this->test_(id) == nullptr)
    return false;
  this->selected_ = id;
  if (this->state_ == UiState::kResult)
    this->state_ = UiState::kIdle;
  return true;
}

void Ui::move_(int step) {
  const std::vector<std::string> c = this->choices_();
  if (c.empty())
    return;
  const auto it = std::find(c.begin(), c.end(), this->selected_);
  const int n = static_cast<int>(c.size());
  const int i = it == c.end() ? 0 : (static_cast<int>(it - c.begin()) + step + n) % n;
  this->selected_ = c[i];
}

UiAction Ui::input(UiInput in, uint64_t now_ms) {
  switch (this->state_) {
    case UiState::kMeasuring:
      return {};  // wait for the result

    case UiState::kResult:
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
          return {UiAction::kMeasure, this->selected_};
        case UiInput::kTimer: {
          if (this->selected_ == kAuto)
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
  // Another vial: the question about the value before is closed here (the
  // proposal stays pending in Home Assistant)
  this->doses_.clear();
  this->dose_hint_.clear();
  this->dose_short_hint_.clear();
}

void Ui::on_result(const UiResult &result, uint64_t now_ms) {
  this->result_ = result;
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
  if (this->state_ == UiState::kMeasuring || this->state_ == UiState::kChoose)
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
  // A question left unanswered is a no: the proposal stays pending
  if ((this->state_ == UiState::kResult || this->state_ == UiState::kConfirm) && this->result_timeout_s_ > 0 &&
      now_ms - this->result_at_ms_ >= static_cast<uint64_t>(this->result_timeout_s_) * 1000u) {
    this->state_ = UiState::kIdle;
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
      const std::vector<std::string> c = this->choices_();
      const auto it = std::find(c.begin(), c.end(), this->selected_);
      s.header = "TEST " + std::to_string(it == c.end() ? 1 : (it - c.begin()) + 1) + "/" + std::to_string(c.size());
      s.big = this->label_(this->selected_);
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
  }
  return s;
}

}  // namespace colorcore
