// What the portable code needs from the machine it runs on. Implemented for
// the ESP32 (rc_platform_esp.cpp) and for the host tests.
#pragma once

#include <cstddef>
#include <cstdint>
#include <string>

namespace rc::platform {

// Large buffers (pictures): PSRAM on the device
uint8_t *big_alloc(size_t size);
void big_free(void *p);

uint64_t millis64();           // monotonic
void sleep_ms(uint32_t ms);
// UNIX time, 0 while the clock is unknown (no network yet, no RTC)
uint32_t epoch();

// Directory of the files, without trailing slash
const std::string &storage_root();
bool storage_info(size_t &used, size_t &total);

// JPEG to 24-bit pixels. `*pixels` is allocated with big_alloc; `bgr` tells
// the channel order of the decoder.
bool decode_jpeg(const uint8_t *jpg, size_t len, int &width, int &height, uint8_t **pixels, bool &bgr);

// GET of a small text or of a file (catalog). `body` receives at most `max` bytes.
bool http_get(const std::string &url, std::string &body, size_t max, std::string &error);

void log_info(const char *fmt, ...) __attribute__((format(printf, 1, 2)));
void log_warn(const char *fmt, ...) __attribute__((format(printf, 1, 2)));

}  // namespace rc::platform
