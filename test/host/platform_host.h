#pragma once

#include <cstdint>

namespace host {
extern uint64_t now_ms;     // monotonic clock, moved by the tests and by sleep_ms
extern uint32_t now_epoch;  // 0 = clock unknown
}  // namespace host
