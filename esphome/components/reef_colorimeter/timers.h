// Reaction timers: several tests are prepared in parallel, each with its own
// waiting time. The first reaction to finish is the first vial to read.
// No device code here: the clock is passed in, so the logic runs in the host
// tests as it runs on the ESP32.
#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace colorcore {

struct ReactionTimer {
  std::string test;           // test id
  uint32_t duration_s = 0;
  uint64_t end_ms = 0;        // monotonic clock
  bool ready = false;         // reaction finished, the vial waits to be read
  uint64_t last_signal_ms = 0;
  int reminders = 0;
};

struct TimerEvent {
  enum Kind { kFinished, kReminder } kind;
  std::string test;
};

class TimerQueue {
 public:
  // A ready vial that is not read reminds every `every_s`, `max_count` times
  void set_reminder(uint32_t every_s, int max_count) {
    this->reminder_s_ = every_s;
    this->max_reminders_ = max_count;
  }

  // Starts the timer of a test (again, when it already has one)
  void start(const std::string &test, uint32_t duration_s, uint64_t now_ms);
  // Removes the timer of a test, running or ready. False when it has none.
  bool cancel(const std::string &test);
  void clear() { this->timers_.clear(); }

  // Advances the clock and returns what just happened, oldest first
  std::vector<TimerEvent> tick(uint64_t now_ms);

  bool has(const std::string &test) const { return this->find_(test) != nullptr; }
  bool is_ready(const std::string &test) const;
  bool is_running(const std::string &test) const;
  // Seconds left, 0 once ready, -1 without a timer
  int32_t remaining_s(const std::string &test, uint64_t now_ms) const;

  // Tests whose reaction is finished: the first finished comes first
  std::vector<std::string> ready() const;
  // Running timers: the next to finish comes first
  std::vector<ReactionTimer> running() const;
  const std::vector<ReactionTimer> &all() const { return this->timers_; }
  bool empty() const { return this->timers_.empty(); }

 protected:
  const ReactionTimer *find_(const std::string &test) const;

  std::vector<ReactionTimer> timers_;
  uint32_t reminder_s_{60};
  int max_reminders_{5};
};

// "9:05", "1:02:00"
std::string format_duration(int32_t seconds);

}  // namespace colorcore
