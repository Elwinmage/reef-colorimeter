// Region-of-interest sampling on an 8-bit RGB image.
#pragma once

#include <cstdint>

#include "color.h"

namespace colorcore {

// Read-only view of an interleaved 8-bit image (3 bytes per pixel).
// The JPEG decoder of esp32-camera writes B, G, R: set bgr accordingly.
struct ImageView {
  const uint8_t *data = nullptr;
  int width = 0;
  int height = 0;
  int stride = 0;  // bytes per row, 0 = width * 3
  bool bgr = false;

  int row_bytes() const { return stride ? stride : width * 3; }
  void pixel(int x, int y, uint8_t &r, uint8_t &g, uint8_t &b) const {
    const uint8_t *p = data + static_cast<long>(y) * row_bytes() + x * 3;
    if (bgr) {
      b = p[0], g = p[1], r = p[2];
    } else {
      r = p[0], g = p[1], b = p[2];
    }
  }
};

// Axis aligned rectangle, top-left corner and size, in pixels
struct RectRoi {
  float x = 0, y = 0, w = 0, h = 0;
};

// Disc, centre and radius, in pixels
struct CircleRoi {
  float cx = 0, cy = 0, r = 0;
};

struct SampleOptions {
  // Pixels with a channel at or above this value are clipped or specular
  // reflections (vial rim, meniscus): they are left out.
  int clip_high = 250;
  // Pixels with every channel at or below this value are shadows or dust.
  int clip_low = 3;
  // Robust mean: only the pixels between these luminance quantiles are kept,
  // which drops glints, dust and the darker edge of a swatch.
  float keep_low = 0.15f;
  float keep_high = 0.85f;
  // At most this many pixels are read (the area is sub-sampled on a grid)
  int max_pixels = 20000;
};

struct RoiStats {
  bool ok = false;
  Rgb linear;           // mean of the kept pixels, linear RGB 0..1
  float spread = 0;     // relative standard deviation of the kept luminance
  int count = 0;        // pixels kept
  int rejected = 0;     // pixels clipped (too bright or too dark)
  int total = 0;        // pixels read
};

RoiStats sample_rect(const ImageView &img, const RectRoi &roi, const SampleOptions &opt = {});
// Inner disc of a circle: only r * inner of the radius is read (the vial wall
// and the meniscus ring stay out).
RoiStats sample_circle(const ImageView &img, const CircleRoi &roi, float inner = 0.6f,
                       const SampleOptions &opt = {});

// Moves a rectangle of the same size within +/- radius pixels to where the
// image is the most uniform (lowest luminance spread), to put a sampling area
// that was placed by hand or from the catalog back inside the swatch.
RectRoi refine_rect(const ImageView &img, const RectRoi &roi, int radius, int step = 2);

// Clamps a rectangle inside the image. Returns false when nothing is left.
bool clamp_rect(const ImageView &img, RectRoi &roi);

}  // namespace colorcore
