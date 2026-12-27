#include "image.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdlib>
#include <memory>

#ifdef ESP_PLATFORM
#include <esp_heap_caps.h>
#endif

namespace colorcore {

namespace {

// 8-bit sRGB -> linear lookup
const std::array<float, 256> &linear_lut() {
  static const std::array<float, 256> lut = [] {
    std::array<float, 256> t{};
    for (int i = 0; i < 256; ++i) t[i] = srgb_to_linear(i / 255.0f);
    return t;
  }();
  return lut;
}

struct Px {
  float r, g, b, y;
};

// The pixels of an area take up to 320 KB: in the PSRAM on the device. The
// internal memory is too small, and a std::vector that cannot grow aborts.
struct PxFree {
  void operator()(Px *p) const { free(p); }
};
using PxBuffer = std::unique_ptr<Px[], PxFree>;

PxBuffer alloc_pixels(size_t count) {
#ifdef ESP_PLATFORM
  return PxBuffer(static_cast<Px *>(heap_caps_malloc_prefer(count * sizeof(Px), 2, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT,
                                                            MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT)));
#else
  return PxBuffer(static_cast<Px *>(malloc(count * sizeof(Px))));
#endif
}

template <class Inside>
RoiStats sample(const ImageView &img, int x0, int y0, int x1, int y1, Inside inside, const SampleOptions &opt) {
  RoiStats st;
  x0 = std::max(x0, 0);
  y0 = std::max(y0, 0);
  x1 = std::min(x1, img.width);
  y1 = std::min(y1, img.height);
  if (!img.data || x1 <= x0 || y1 <= y0) return st;

  const long area = static_cast<long>(x1 - x0) * (y1 - y0);
  int step = 1;
  while (area / (static_cast<long>(step) * step) > opt.max_pixels) ++step;

  const auto &lut = linear_lut();
  // Exactly what the grid below can give
  const PxBuffer px = alloc_pixels(static_cast<size_t>((x1 - x0 + step - 1) / step) * ((y1 - y0 + step - 1) / step));
  if (!px) return st;
  size_t n = 0;
  for (int y = y0; y < y1; y += step) {
    for (int x = x0; x < x1; x += step) {
      if (!inside(x + 0.5f, y + 0.5f)) continue;
      uint8_t r, g, b;
      img.pixel(x, y, r, g, b);
      ++st.total;
      if (r >= opt.clip_high || g >= opt.clip_high || b >= opt.clip_high ||
          (r <= opt.clip_low && g <= opt.clip_low && b <= opt.clip_low)) {
        ++st.rejected;
        continue;
      }
      Px p{lut[r], lut[g], lut[b], 0};
      p.y = luminance({p.r, p.g, p.b});
      px[n++] = p;
    }
  }
  if (n < 4) return st;

  std::sort(px.get(), px.get() + n, [](const Px &a, const Px &b) { return a.y < b.y; });
  size_t lo = static_cast<size_t>(std::floor(opt.keep_low * n));
  size_t hi = static_cast<size_t>(std::ceil(opt.keep_high * n));
  hi = std::min(std::max(hi, lo + 1), n);

  double sr = 0, sg = 0, sb = 0;
  for (size_t i = lo; i < hi; ++i) {
    sr += px[i].r;
    sg += px[i].g;
    sb += px[i].b;
  }
  const double k = static_cast<double>(hi - lo);
  st.linear = {static_cast<float>(sr / k), static_cast<float>(sg / k), static_cast<float>(sb / k)};
  // Spread over every unclipped pixel, not only the kept band: the band
  // hides the texture (edges, text) refine_rect looks for.
  double ay = 0, ayy = 0;
  for (size_t i = 0; i < n; ++i) {
    ay += px[i].y;
    ayy += static_cast<double>(px[i].y) * px[i].y;
  }
  const double all_mean = ay / n;
  const double all_var = std::max(0.0, ayy / n - all_mean * all_mean);
  st.spread = all_mean > 1e-6 ? static_cast<float>(std::sqrt(all_var) / all_mean) : 0.0f;
  st.count = static_cast<int>(hi - lo);
  st.ok = true;
  return st;
}

}  // namespace

RoiStats sample_rect(const ImageView &img, const RectRoi &roi, const SampleOptions &opt) {
  const int x0 = static_cast<int>(std::floor(roi.x)), y0 = static_cast<int>(std::floor(roi.y));
  const int x1 = static_cast<int>(std::ceil(roi.x + roi.w)), y1 = static_cast<int>(std::ceil(roi.y + roi.h));
  return sample(img, x0, y0, x1, y1, [](float, float) { return true; }, opt);
}

RoiStats sample_circle(const ImageView &img, const CircleRoi &roi, float inner, const SampleOptions &opt) {
  const float r = roi.r * inner;
  const float r2 = r * r;
  const int x0 = static_cast<int>(std::floor(roi.cx - r)), y0 = static_cast<int>(std::floor(roi.cy - r));
  const int x1 = static_cast<int>(std::ceil(roi.cx + r)), y1 = static_cast<int>(std::ceil(roi.cy + r));
  return sample(
      img, x0, y0, x1, y1,
      [&](float x, float y) {
        const float dx = x - roi.cx, dy = y - roi.cy;
        return dx * dx + dy * dy <= r2;
      },
      opt);
}

bool clamp_rect(const ImageView &img, RectRoi &roi) {
  const float x0 = std::max(roi.x, 0.0f), y0 = std::max(roi.y, 0.0f);
  const float x1 = std::min(roi.x + roi.w, static_cast<float>(img.width));
  const float y1 = std::min(roi.y + roi.h, static_cast<float>(img.height));
  if (x1 - x0 < 1.0f || y1 - y0 < 1.0f) return false;
  roi = {x0, y0, x1 - x0, y1 - y0};
  return true;
}

RectRoi refine_rect(const ImageView &img, const RectRoi &roi, int radius, int step) {
  SampleOptions opt;
  opt.max_pixels = 1500;  // many candidates: keep each one cheap
  RectRoi best = roi;
  float best_score = 1e9f;
  step = std::max(step, 1);
  // Colour of the core of the starting area: the centre is assumed to be on
  // the swatch, only the edges spill over. Without this pull, the plain card
  // background (as uniform as a swatch) would attract the area.
  const RoiStats core = sample_rect(img, {roi.x + roi.w / 3, roi.y + roi.h / 3, roi.w / 3, roi.h / 3}, opt);
  const Lab core_lab = linear_to_lab(core.linear);
  for (int dy = -radius; dy <= radius; dy += step) {
    for (int dx = -radius; dx <= radius; dx += step) {
      RectRoi c{roi.x + dx, roi.y + dy, roi.w, roi.h};
      if (c.x < 0 || c.y < 0 || c.x + c.w > img.width || c.y + c.h > img.height) continue;
      const RoiStats st = sample_rect(img, c, opt);
      if (!st.ok || st.rejected * 4 > st.total) continue;
      // Uniformity first; a slight pull towards the starting point breaks ties
      float score = st.spread + 0.0005f * std::sqrt(static_cast<float>(dx * dx + dy * dy));
      if (core.ok) score += 0.005f * delta_e2000(linear_to_lab(st.linear), core_lab);
      if (score < best_score) {
        best_score = score;
        best = c;
      }
    }
  }
  return best;
}

}  // namespace colorcore
