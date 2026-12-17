#include "camera.h"

#include <esp_camera.h>
#include <esp_heap_caps.h>
#include <img_converters.h>

#include <algorithm>
#include <cmath>
#include <cstring>

#include "board_pins.h"
#include "config.h"

using colorcore::ImageView;

void Jpeg::clear() {
  if (data) heap_caps_free(data);
  data = nullptr;
  len = 0;
  width = height = 0;
}

bool Jpeg::assign(const uint8_t *src, size_t n, int w, int h) {
  clear();
  data = static_cast<uint8_t *>(heap_caps_malloc(n, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT));
  if (!data) return false;
  memcpy(data, src, n);
  len = n;
  width = w;
  height = h;
  return true;
}

namespace camera {

namespace {

bool s_ready = false;
bool s_locked = false;
Exposure s_exposure;
// Frames to throw away before the next analysed one (settings just changed)
int s_discard = 2;

uint8_t *s_rgb = nullptr;
size_t s_rgb_cap = 0;

bool s_light = false;
uint32_t s_light_since = 0;
uint32_t s_light_off_at = 0;
constexpr uint8_t kLedChannel = 4;

framesize_t frame_size_of(const String &name) {
  if (name == "VGA") return FRAMESIZE_VGA;
  if (name == "XGA") return FRAMESIZE_XGA;
  if (name == "HD") return FRAMESIZE_HD;
  if (name == "SXGA") return FRAMESIZE_SXGA;
  if (name == "UXGA") return FRAMESIZE_UXGA;
  return FRAMESIZE_SVGA;
}

bool ensure_rgb(size_t bytes) {
  if (bytes <= s_rgb_cap) return true;
  if (s_rgb) heap_caps_free(s_rgb);
  s_rgb = static_cast<uint8_t *>(heap_caps_malloc(bytes, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT));
  s_rgb_cap = s_rgb ? bytes : 0;
  return s_rgb != nullptr;
}

// Width and height from the SOF marker of a JPEG
bool jpeg_size(const uint8_t *p, size_t n, int &w, int &h) {
  if (n < 4 || p[0] != 0xFF || p[1] != 0xD8) return false;
  size_t i = 2;
  while (i + 9 < n) {
    if (p[i] != 0xFF) {
      ++i;
      continue;
    }
    const uint8_t marker = p[i + 1];
    if (marker == 0xD8 || marker == 0x01 || (marker >= 0xD0 && marker <= 0xD7) || marker == 0xFF) {
      ++i;
      continue;
    }
    const size_t seg = (static_cast<size_t>(p[i + 2]) << 8) | p[i + 3];
    if (marker >= 0xC0 && marker <= 0xCF && marker != 0xC4 && marker != 0xC8 && marker != 0xCC) {
      h = (p[i + 5] << 8) | p[i + 6];
      w = (p[i + 7] << 8) | p[i + 8];
      return w > 0 && h > 0;
    }
    i += 2 + seg;
  }
  return false;
}

void write_light(bool on) {
  const int pin = g_config.led_gpio;
  if (pin < 0) return;
  int duty = on ? g_config.led_level : 0;
  if (!g_config.led_active_high) duty = 255 - duty;
  ledcWrite(pin, duty);
}

}  // namespace

bool begin() {
  camera_config_t c = {};
  c.pin_pwdn = CAM_PIN_PWDN;
  c.pin_reset = CAM_PIN_RESET;
  c.pin_xclk = CAM_PIN_XCLK;
  c.pin_sccb_sda = CAM_PIN_SIOD;
  c.pin_sccb_scl = CAM_PIN_SIOC;
  c.pin_d7 = CAM_PIN_D7;
  c.pin_d6 = CAM_PIN_D6;
  c.pin_d5 = CAM_PIN_D5;
  c.pin_d4 = CAM_PIN_D4;
  c.pin_d3 = CAM_PIN_D3;
  c.pin_d2 = CAM_PIN_D2;
  c.pin_d1 = CAM_PIN_D1;
  c.pin_d0 = CAM_PIN_D0;
  c.pin_vsync = CAM_PIN_VSYNC;
  c.pin_href = CAM_PIN_HREF;
  c.pin_pclk = CAM_PIN_PCLK;
  c.xclk_freq_hz = 20000000;
  // Away from the channels the Arduino LEDC driver hands out first
  c.ledc_timer = LEDC_TIMER_3;
  c.ledc_channel = LEDC_CHANNEL_7;
  c.pixel_format = PIXFORMAT_JPEG;
  c.frame_size = frame_size_of(g_config.frame_size);
  c.jpeg_quality = g_config.jpeg_quality;
  c.fb_count = 1;
  c.fb_location = CAMERA_FB_IN_PSRAM;
  c.grab_mode = CAMERA_GRAB_LATEST;

  if (esp_camera_init(&c) != ESP_OK) {
    log_e("camera init failed");
    return false;
  }
  sensor_t *s = esp_camera_sensor_get();
  s->set_vflip(s, g_config.vflip ? 1 : 0);
  s->set_hmirror(s, g_config.hmirror ? 1 : 0);
  // Neutral processing: no effect, default contrast/saturation, lens correction on
  s->set_special_effect(s, 0);
  s->set_brightness(s, 0);
  s->set_contrast(s, 0);
  s->set_saturation(s, 0);
  s->set_lenc(s, 1);
  s->set_bpc(s, 1);
  s->set_wpc(s, 1);
  s->set_raw_gma(s, 1);
  s_ready = true;
  s_discard = 3;
  return true;
}

bool ready() { return s_ready; }

const char *sensor_name() {
  if (!s_ready) return "none";
  sensor_t *s = esp_camera_sensor_get();
  camera_sensor_info_t *info = s ? esp_camera_sensor_get_info(&s->id) : nullptr;
  return info && info->name ? info->name : "unknown";
}

void light_begin() {
  if (g_config.led_gpio < 0) return;
  ledcAttachChannel(g_config.led_gpio, 20000, 8, kLedChannel);
  write_light(false);
}

void light_on(bool wait_warmup) {
  if (g_config.led_gpio < 0) return;
  s_light_off_at = 0;
  if (!s_light) {
    write_light(true);
    s_light = true;
    s_light_since = millis();
  }
  if (wait_warmup) {
    const uint32_t lit = millis() - s_light_since;
    if (lit < static_cast<uint32_t>(g_config.led_warmup_ms)) delay(g_config.led_warmup_ms - lit);
  }
}

void light_off_later() {
  if (!s_light) return;
  s_light_off_at = millis() + static_cast<uint32_t>(g_config.led_hold_s) * 1000u;
  if (s_light_off_at == 0) s_light_off_at = 1;
}

void light_loop() {
  if (s_light && s_light_off_at && static_cast<int32_t>(millis() - s_light_off_at) >= 0) {
    write_light(false);
    s_light = false;
    s_light_off_at = 0;
  }
}

bool light_is_on() { return s_light; }

void lock(const Exposure &e) {
  if (!s_ready) return;
  sensor_t *s = esp_camera_sensor_get();
  s->set_exposure_ctrl(s, 0);
  s->set_aec2(s, 0);
  s->set_gain_ctrl(s, 0);
  s->set_whitebal(s, 0);
  s->set_awb_gain(s, 0);
  if (!s_locked || e.aec != s_exposure.aec || e.gain != s_exposure.gain) {
    s->set_aec_value(s, e.aec);
    s->set_agc_gain(s, e.gain);
    s_discard = 2;
  }
  s_exposure = e;
  s_locked = true;
}

void auto_mode() {
  if (!s_ready) return;
  sensor_t *s = esp_camera_sensor_get();
  s->set_exposure_ctrl(s, 1);
  s->set_aec2(s, 1);
  s->set_gain_ctrl(s, 1);
  s->set_whitebal(s, 1);
  s->set_awb_gain(s, 1);
  if (s_locked) s_discard = 3;
  s_locked = false;
}

bool decode(const uint8_t *jpg, size_t len, const FrameCallback &fn) {
  int w = 0, h = 0;
  if (!jpeg_size(jpg, len, w, h)) return false;
  const size_t need = static_cast<size_t>(w) * h * 3;
  if (!ensure_rgb(need)) {
    log_e("no PSRAM for a %dx%d picture", w, h);
    return false;
  }
  if (!fmt2rgb888_bounded(jpg, len, PIXFORMAT_JPEG, s_rgb, s_rgb_cap)) return false;
  ImageView v;
  v.data = s_rgb;
  v.width = w;
  v.height = h;
  // The esp32-camera decoder writes B, G, R (BMP order); swap_rb flips it if
  // a version of the decoder does otherwise.
  v.bgr = !g_config.swap_rb;
  fn(v);
  return true;
}

bool capture(int frames, const FrameCallback &per_frame, Jpeg *last) {
  if (!s_ready) return false;
  for (; s_discard > 0; --s_discard) {
    camera_fb_t *fb = esp_camera_fb_get();
    if (fb) esp_camera_fb_return(fb);
  }
  frames = std::max(frames, 1);
  for (int i = 0; i < frames; ++i) {
    camera_fb_t *fb = esp_camera_fb_get();
    if (!fb) {
      log_e("frame capture failed");
      return false;
    }
    bool ok = fb->format == PIXFORMAT_JPEG;
    if (ok && per_frame) ok = decode(fb->buf, fb->len, per_frame);
    if (ok && last && i == frames - 1) ok = last->assign(fb->buf, fb->len, fb->width, fb->height);
    esp_camera_fb_return(fb);
    if (!ok) return false;
  }
  return true;
}

bool auto_expose(const colorcore::RectRoi &white, int target, Exposure &out, String &log) {
  if (!s_ready) return false;
  light_on(true);
  auto level_at = [&](int aec, int gain, float &level) {
    lock({aec, gain, true});
    colorcore::RoiStats st;
    const bool ok = capture(1, [&](const ImageView &img) { st = colorcore::sample_rect(img, white); }, nullptr);
    if (!ok || st.total == 0) return false;
    // Clipped pixels count as saturated: the exposure is too long
    if (!st.ok || st.rejected * 2 > st.total) {
      level = 255;
      return true;
    }
    level = 255.0f * colorcore::linear_to_srgb(st.linear.g);
    return true;
  };

  int gain = 0;
  int lo = 1, hi = 1200;
  float level = 0;
  // Too dark even at the longest exposure: raise the gain
  while (true) {
    if (!level_at(hi, gain, level)) return false;
    log += "aec " + String(hi) + " gain " + String(gain) + " -> " + String(level, 1) + "\n";
    if (level >= target || gain >= 30) break;
    gain = std::min(gain + 4, 30);
  }
  int best = hi;
  float best_level = level;
  for (int it = 0; it < 11 && lo <= hi; ++it) {
    const int mid = (lo + hi) / 2;
    if (!level_at(mid, gain, level)) return false;
    log += "aec " + String(mid) + " gain " + String(gain) + " -> " + String(level, 1) + "\n";
    if (std::fabs(level - target) < std::fabs(best_level - target)) {
      best = mid;
      best_level = level;
    }
    if (std::fabs(level - target) <= 2.0f) break;
    if (level < target) lo = mid + 1;
    else hi = mid - 1;
  }
  out = {best, gain, true};
  lock(out);
  log += "chosen aec " + String(best) + " gain " + String(gain) + " level " + String(best_level, 1);
  light_off_later();
  return true;
}

}  // namespace camera
