// Actions and triggers of the reef colorimeter for ESPHome automations.
#pragma once

#include "esphome/core/automation.h"

#include "reef_colorimeter.h"

namespace esphome::reef_colorimeter {

template<typename... Ts> class MeasureAction : public Action<Ts...>, public Parented<ReefColorimeter> {
 public:
  TEMPLATABLE_VALUE(std::string, test)
  void play(const Ts &...x) override { this->parent_->measure(this->test_.value(x...)); }
};

template<typename... Ts> class InputAction : public Action<Ts...>, public Parented<ReefColorimeter> {
 public:
  TEMPLATABLE_VALUE(std::string, input)
  void play(const Ts &...x) override { this->parent_->input(this->input_.value(x...)); }
};

template<typename... Ts> class SelectAction : public Action<Ts...>, public Parented<ReefColorimeter> {
 public:
  TEMPLATABLE_VALUE(std::string, test)
  void play(const Ts &...x) override { this->parent_->select_test(this->test_.value(x...)); }
};

template<typename... Ts> class StartTimerAction : public Action<Ts...>, public Parented<ReefColorimeter> {
 public:
  TEMPLATABLE_VALUE(std::string, test)
  TEMPLATABLE_VALUE(uint32_t, seconds)
  void play(const Ts &...x) override {
    this->parent_->start_timer(this->test_.value(x...), this->seconds_.value(x...));
  }
};

template<typename... Ts> class CancelTimerAction : public Action<Ts...>, public Parented<ReefColorimeter> {
 public:
  TEMPLATABLE_VALUE(std::string, test)
  void play(const Ts &...x) override { this->parent_->cancel_timer(this->test_.value(x...)); }
};

template<typename... Ts> class ChooseAction : public Action<Ts...>, public Parented<ReefColorimeter> {
 public:
  TEMPLATABLE_VALUE(std::string, test)
  void play(const Ts &...x) override { this->parent_->choose(this->test_.value(x...)); }
};

template<typename... Ts> class DiscardAction : public Action<Ts...>, public Parented<ReefColorimeter> {
 public:
  void play(const Ts &...x) override { this->parent_->discard(); }
};

template<typename... Ts> class SendQueueAction : public Action<Ts...>, public Parented<ReefColorimeter> {
 public:
  void play(const Ts &...x) override { this->parent_->send_queue(); }
};

// Deep sleep now (low battery...): the on_sleep automations run
template<typename... Ts> class PowerOffAction : public Action<Ts...>, public Parented<ReefColorimeter> {
 public:
  void play(const Ts &...x) override { this->parent_->power_off("action"); }
};

template<typename... Ts> class AnswerDoseAction : public Action<Ts...>, public Parented<ReefColorimeter> {
 public:
  TEMPLATABLE_VALUE(std::string, advice)
  TEMPLATABLE_VALUE(bool, apply)
  void play(const Ts &...x) override {
    this->parent_->answer_dose(this->advice_.value(x...), this->apply_.value(x...));
  }
};

template<typename... Ts> class BusyCondition : public Condition<Ts...>, public Parented<ReefColorimeter> {
 public:
  bool check(const Ts &...x) override { return this->parent_->is_busy(); }
};

// test, label, parameter, value, unit, status
class ResultTrigger : public Trigger<std::string, std::string, std::string, float, std::string, std::string> {
 public:
  explicit ResultTrigger(ReefColorimeter *parent) {
    parent->add_on_event([this](const Event &e) {
      if (e.kind == Event::kResult)
        this->trigger(e.test, e.label, e.parameter, e.value, e.unit, e.status);
    });
  }
};

// test, label, seconds (of the timer when it starts, else 0)
class TimerTrigger : public Trigger<std::string, std::string, uint32_t> {
 public:
  TimerTrigger(ReefColorimeter *parent, Event::Kind kind) {
    parent->add_on_event([this, kind](const Event &e) {
      if (e.kind == kind)
        this->trigger(e.test, e.label, e.seconds);
    });
  }
};

// label of the test, pump, status, current dose, proposed dose, unit
class DoseTrigger : public Trigger<std::string, std::string, std::string, float, float, std::string> {
 public:
  explicit DoseTrigger(ReefColorimeter *parent) {
    parent->add_on_event([this](const Event &e) {
      if (e.kind == Event::kDose)
        this->trigger(e.label, e.text, e.status, e.from, e.value, e.unit);
    });
  }
};

// One text: the error, the possible tests, the state
class TextTrigger : public Trigger<std::string> {
 public:
  TextTrigger(ReefColorimeter *parent, Event::Kind kind) {
    parent->add_on_event([this, kind](const Event &e) {
      if (e.kind == kind)
        this->trigger(e.text);
    });
  }
};

}  // namespace esphome::reef_colorimeter
