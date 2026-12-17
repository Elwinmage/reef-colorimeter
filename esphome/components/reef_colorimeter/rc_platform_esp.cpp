// The machine side of the portable code, on the ESP32 (ESP-IDF).
#include "rc_platform.h"

#include <sys/time.h>

#include <cstdarg>
#include <cstdio>
#include <ctime>

#include <esp_crt_bundle.h>
#include <esp_heap_caps.h>
#include <esp_http_client.h>
#include <esp_spiffs.h>
#include <esp_timer.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <img_converters.h>

#include "esphome/core/log.h"

#include "rc_types.h"

namespace rc::platform {

static const char *const TAG = "reef_colorimeter";

uint8_t *big_alloc(size_t size) {
  auto *p = static_cast<uint8_t *>(heap_caps_malloc(size, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT));
  if (p == nullptr)
    p = static_cast<uint8_t *>(heap_caps_malloc(size, MALLOC_CAP_8BIT));
  return p;
}

void big_free(void *p) { heap_caps_free(p); }

uint64_t millis64() { return static_cast<uint64_t>(esp_timer_get_time() / 1000); }

void sleep_ms(uint32_t ms) { vTaskDelay(pdMS_TO_TICKS(ms)); }

uint32_t epoch() {
  const time_t t = ::time(nullptr);
  // Before the clock is set, the time counts from 1970
  return t > 1600000000 ? static_cast<uint32_t>(t) : 0;
}

const std::string &storage_root() {
  static const std::string root = "/storage";
  return root;
}

bool storage_info(size_t &used, size_t &total) { return esp_spiffs_info("storage", &total, &used) == ESP_OK; }

bool decode_jpeg(const uint8_t *jpg, size_t len, int &width, int &height, uint8_t **pixels, bool &bgr) {
  *pixels = nullptr;
  if (!rc::jpeg_size(jpg, len, width, height))
    return false;
  uint8_t *out = big_alloc(static_cast<size_t>(width) * height * 3);
  if (out == nullptr)
    return false;
  if (!fmt2rgb888(jpg, len, PIXFORMAT_JPEG, out)) {
    big_free(out);
    return false;
  }
  *pixels = out;
  // The decoder of esp32-camera writes blue first
  bgr = true;
  return true;
}

namespace {

struct Download {
  std::string *body;
  size_t max;
  bool overflow;
};

esp_err_t on_http_event(esp_http_client_event_t *evt) {
  auto *d = static_cast<Download *>(evt->user_data);
  switch (evt->event_id) {
    case HTTP_EVENT_REDIRECT:
      d->body->clear();
      break;
    case HTTP_EVENT_ON_DATA:
      // A redirection has a body too: only the final answer is kept
      if (esp_http_client_get_status_code(evt->client) != 200)
        break;
      if (d->body->size() + evt->data_len > d->max) {
        d->overflow = true;
      } else {
        d->body->append(static_cast<const char *>(evt->data), evt->data_len);
      }
      break;
    default:
      break;
  }
  return ESP_OK;
}

}  // namespace

bool http_get(const std::string &url, std::string &body, size_t max, std::string &error) {
  body.clear();
  Download d{&body, max, false};
  esp_http_client_config_t config = {};
  config.url = url.c_str();
  config.event_handler = on_http_event;
  config.user_data = &d;
  config.timeout_ms = 15000;
  config.crt_bundle_attach = esp_crt_bundle_attach;
  config.max_redirection_count = 5;
  // Release downloads redirect to long signed URLs
  config.buffer_size = 4096;
  config.buffer_size_tx = 4096;
  esp_http_client_handle_t client = esp_http_client_init(&config);
  if (client == nullptr) {
    error = "cannot start the request";
    return false;
  }
  const esp_err_t err = esp_http_client_perform(client);
  const int code = esp_http_client_get_status_code(client);
  esp_http_client_cleanup(client);
  if (err != ESP_OK) {
    error = std::string("connection failed: ") + esp_err_to_name(err);
    return false;
  }
  if (code != 200) {
    error = "HTTP " + std::to_string(code);
    return false;
  }
  if (d.overflow) {
    error = "answer too large";
    return false;
  }
  return true;
}

void log_info(const char *fmt, ...) {
  char buf[192];
  va_list ap;
  va_start(ap, fmt);
  vsnprintf(buf, sizeof buf, fmt, ap);
  va_end(ap);
  ESP_LOGI(TAG, "%s", buf);
}

void log_warn(const char *fmt, ...) {
  char buf[192];
  va_list ap;
  va_start(ap, fmt);
  vsnprintf(buf, sizeof buf, fmt, ap);
  va_end(ap);
  ESP_LOGW(TAG, "%s", buf);
}

}  // namespace rc::platform
