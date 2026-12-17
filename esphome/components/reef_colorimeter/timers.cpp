#include "timers.h"

#include <algorithm>
#include <cstdio>

namespace colorcore {

const ReactionTimer *TimerQueue::find_(const std::string &test) const {
  for (const auto &t : this->timers_) {
    if (t.test == test)
      return &t;
  }
  return nullptr;
}

void TimerQueue::start(const std::string &test, uint32_t duration_s, uint64_t now_ms) {
  this->cancel(test);
  ReactionTimer t;
  t.test = test;
  t.duration_s = duration_s;
  t.end_ms = now_ms + static_cast<uint64_t>(duration_s) * 1000u;
  this->timers_.push_back(t);
}

bool TimerQueue::cancel(const std::string &test) {
  const auto before = this->timers_.size();
  this->timers_.erase(std::remove_if(this->timers_.begin(), this->timers_.end(),
                                     [&](const ReactionTimer &t) { return t.test == test; }),
                      this->timers_.end());
  return this->timers_.size() != before;
}

std::vector<TimerEvent> TimerQueue::tick(uint64_t now_ms) {
  // Ends in the order they happened, so that two timers ending between two
  // ticks are announced the first finished first
  std::vector<ReactionTimer *> order;
  for (auto &t : this->timers_)
    order.push_back(&t);
  std::stable_sort(order.begin(), order.end(),
                   [](const ReactionTimer *a, const ReactionTimer *b) { return a->end_ms < b->end_ms; });
  std::vector<TimerEvent> events;
  for (ReactionTimer *t : order) {
    if (!t->ready) {
      if (now_ms >= t->end_ms) {
        t->ready = true;
        t->last_signal_ms = now_ms;
        events.push_back({TimerEvent::kFinished, t->test});
      }
    } else if (this->reminder_s_ > 0 && t->reminders < this->max_reminders_ &&
               now_ms - t->last_signal_ms >= static_cast<uint64_t>(this->reminder_s_) * 1000u) {
      t->last_signal_ms = now_ms;
      ++t->reminders;
      events.push_back({TimerEvent::kReminder, t->test});
    }
  }
  return events;
}

bool TimerQueue::is_ready(const std::string &test) const {
  const ReactionTimer *t = this->find_(test);
  return t != nullptr && t->ready;
}

bool TimerQueue::is_running(const std::string &test) const {
  const ReactionTimer *t = this->find_(test);
  return t != nullptr && !t->ready;
}

int32_t TimerQueue::remaining_s(const std::string &test, uint64_t now_ms) const {
  const ReactionTimer *t = this->find_(test);
  if (t == nullptr)
    return -1;
  if (t->ready || now_ms >= t->end_ms)
    return 0;
  // Rounded up: a timer shows 0:01 until it really ends
  return static_cast<int32_t>((t->end_ms - now_ms + 999u) / 1000u);
}

std::vector<std::string> TimerQueue::ready() const {
  std::vector<const ReactionTimer *> r;
  for (const auto &t : this->timers_) {
    if (t.ready)
      r.push_back(&t);
  }
  std::stable_sort(r.begin(), r.end(),
                   [](const ReactionTimer *a, const ReactionTimer *b) { return a->end_ms < b->end_ms; });
  std::vector<std::string> ids;
  for (const auto *t : r)
    ids.push_back(t->test);
  return ids;
}

std::vector<ReactionTimer> TimerQueue::running() const {
  std::vector<ReactionTimer> r;
  for (const auto &t : this->timers_) {
    if (!t.ready)
      r.push_back(t);
  }
  std::stable_sort(r.begin(), r.end(),
                   [](const ReactionTimer &a, const ReactionTimer &b) { return a.end_ms < b.end_ms; });
  return r;
}

std::string format_duration(int32_t seconds) {
  // int: int32_t is a long on the ESP32, which %d does not take
  const int s = seconds < 0 ? 0 : static_cast<int>(seconds);
  char buf[16];
  if (s >= 3600) {
    std::snprintf(buf, sizeof buf, "%d:%02d:%02d", s / 3600, (s / 60) % 60, s % 60);
  } else {
    std::snprintf(buf, sizeof buf, "%d:%02d", s / 60, s % 60);
  }
  return buf;
}

}  // namespace colorcore
