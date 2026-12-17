// The machine side of the portable code, for the host tests: a temporary
// directory as storage, a clock the tests move, stb_image as JPEG decoder.
#include "platform_host.h"

#include <sys/statvfs.h>
#include <unistd.h>

#include <cstdarg>
#include <cstdio>
#include <cstdlib>

#define STB_IMAGE_IMPLEMENTATION
#define STBI_ONLY_JPEG
#include "third_party/stb_image.h"

#include "rc_platform.h"

namespace host {
uint64_t now_ms = 1000;
uint32_t now_epoch = 0;
}  // namespace host

namespace rc::platform {

uint8_t *big_alloc(size_t size) { return static_cast<uint8_t *>(malloc(size)); }
void big_free(void *p) { free(p); }

uint64_t millis64() { return host::now_ms; }
void sleep_ms(uint32_t ms) { host::now_ms += ms; }
uint32_t epoch() { return host::now_epoch; }

const std::string &storage_root() {
  static std::string root;
  if (root.empty()) {
    char tmpl[] = "/tmp/reef-colorimeter-test-XXXXXX";
    root = mkdtemp(tmpl);
  }
  return root;
}

bool storage_info(size_t &used, size_t &total) {
  used = 0;
  total = 2 * 1024 * 1024;
  return true;
}

bool decode_jpeg(const uint8_t *jpg, size_t len, int &width, int &height, uint8_t **pixels, bool &bgr) {
  int channels = 0;
  *pixels = stbi_load_from_memory(jpg, static_cast<int>(len), &width, &height, &channels, 3);
  bgr = false;
  return *pixels != nullptr;
}

bool http_get(const std::string &, std::string &, size_t, std::string &error) {
  error = "no network in the host tests";
  return false;
}

void log_info(const char *, ...) {}
void log_warn(const char *fmt, ...) {
  va_list ap;
  va_start(ap, fmt);
  vfprintf(stderr, fmt, ap);
  va_end(ap);
  fputc('\n', stderr);
}

}  // namespace rc::platform
