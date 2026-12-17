#include "color.h"

#include <algorithm>
#include <cmath>
#include <cstdio>

namespace colorcore {

namespace {
constexpr double kPi = 3.14159265358979323846;
// D65 reference white, Y normalised to 1
constexpr double kXn = 0.95047, kYn = 1.0, kZn = 1.08883;

double lab_f(double t) {
  constexpr double d = 6.0 / 29.0;
  return t > d * d * d ? std::cbrt(t) : t / (3.0 * d * d) + 4.0 / 29.0;
}

double lab_f_inv(double t) {
  constexpr double d = 6.0 / 29.0;
  return t > d ? t * t * t : 3.0 * d * d * (t - 4.0 / 29.0);
}

double deg(double rad) { return rad * 180.0 / kPi; }
double rad(double deg) { return deg * kPi / 180.0; }
}  // namespace

float srgb_to_linear(float c) {
  if (c <= 0.04045f) return c / 12.92f;
  return std::pow((c + 0.055f) / 1.055f, 2.4f);
}

float linear_to_srgb(float c) {
  if (c <= 0.0031308f) return 12.92f * c;
  return 1.055f * std::pow(c, 1.0f / 2.4f) - 0.055f;
}

Rgb srgb_to_linear(const Rgb &c) {
  return {srgb_to_linear(c.r), srgb_to_linear(c.g), srgb_to_linear(c.b)};
}

Rgb linear_to_srgb(const Rgb &c) {
  return {linear_to_srgb(c.r), linear_to_srgb(c.g), linear_to_srgb(c.b)};
}

Lab linear_to_lab(const Rgb &lin) {
  const double r = lin.r, g = lin.g, b = lin.b;
  const double x = 0.4124564 * r + 0.3575761 * g + 0.1804375 * b;
  const double y = 0.2126729 * r + 0.7151522 * g + 0.0721750 * b;
  const double z = 0.0193339 * r + 0.1191920 * g + 0.9503041 * b;
  const double fx = lab_f(x / kXn), fy = lab_f(y / kYn), fz = lab_f(z / kZn);
  return {static_cast<float>(116.0 * fy - 16.0), static_cast<float>(500.0 * (fx - fy)),
          static_cast<float>(200.0 * (fy - fz))};
}

Rgb lab_to_linear(const Lab &lab) {
  const double fy = (lab.L + 16.0) / 116.0;
  const double fx = fy + lab.a / 500.0;
  const double fz = fy - lab.b / 200.0;
  const double x = kXn * lab_f_inv(fx), y = kYn * lab_f_inv(fy), z = kZn * lab_f_inv(fz);
  return {static_cast<float>(3.2404542 * x - 1.5371385 * y - 0.4985314 * z),
          static_cast<float>(-0.9692660 * x + 1.8760108 * y + 0.0415560 * z),
          static_cast<float>(0.0556434 * x - 0.2040259 * y + 1.0572252 * z)};
}

float delta_e76(const Lab &x, const Lab &y) {
  const float dl = x.L - y.L, da = x.a - y.a, db = x.b - y.b;
  return std::sqrt(dl * dl + da * da + db * db);
}

// Sharma, Wu, Dalal (2005), "The CIEDE2000 color-difference formula"
float delta_e2000(const Lab &c1, const Lab &c2) {
  const double L1 = c1.L, a1 = c1.a, b1 = c1.b;
  const double L2 = c2.L, a2 = c2.a, b2 = c2.b;
  const double C1 = std::hypot(a1, b1), C2 = std::hypot(a2, b2);
  const double Cbar = (C1 + C2) / 2.0;
  const double Cbar7 = std::pow(Cbar, 7.0);
  const double G = 0.5 * (1.0 - std::sqrt(Cbar7 / (Cbar7 + std::pow(25.0, 7.0))));
  const double a1p = (1.0 + G) * a1, a2p = (1.0 + G) * a2;
  const double C1p = std::hypot(a1p, b1), C2p = std::hypot(a2p, b2);
  auto hue = [](double b, double ap) {
    if (b == 0.0 && ap == 0.0) return 0.0;
    double h = deg(std::atan2(b, ap));
    return h < 0.0 ? h + 360.0 : h;
  };
  const double h1p = hue(b1, a1p), h2p = hue(b2, a2p);

  const double dLp = L2 - L1;
  const double dCp = C2p - C1p;
  double dhp = 0.0;
  if (C1p * C2p != 0.0) {
    dhp = h2p - h1p;
    if (dhp > 180.0) dhp -= 360.0;
    else if (dhp < -180.0) dhp += 360.0;
  }
  const double dHp = 2.0 * std::sqrt(C1p * C2p) * std::sin(rad(dhp / 2.0));

  const double Lbarp = (L1 + L2) / 2.0;
  const double Cbarp = (C1p + C2p) / 2.0;
  double hbarp = h1p + h2p;
  if (C1p * C2p != 0.0) {
    if (std::fabs(h1p - h2p) <= 180.0) hbarp /= 2.0;
    else if (h1p + h2p < 360.0) hbarp = (h1p + h2p + 360.0) / 2.0;
    else hbarp = (h1p + h2p - 360.0) / 2.0;
  }
  const double T = 1.0 - 0.17 * std::cos(rad(hbarp - 30.0)) + 0.24 * std::cos(rad(2.0 * hbarp)) +
                   0.32 * std::cos(rad(3.0 * hbarp + 6.0)) - 0.20 * std::cos(rad(4.0 * hbarp - 63.0));
  const double dTheta = 30.0 * std::exp(-std::pow((hbarp - 275.0) / 25.0, 2.0));
  const double Cbarp7 = std::pow(Cbarp, 7.0);
  const double Rc = 2.0 * std::sqrt(Cbarp7 / (Cbarp7 + std::pow(25.0, 7.0)));
  const double Lm = (Lbarp - 50.0) * (Lbarp - 50.0);
  const double Sl = 1.0 + 0.015 * Lm / std::sqrt(20.0 + Lm);
  const double Sc = 1.0 + 0.045 * Cbarp;
  const double Sh = 1.0 + 0.015 * Cbarp * T;
  const double Rt = -std::sin(rad(2.0 * dTheta)) * Rc;
  const double l = dLp / Sl, c = dCp / Sc, h = dHp / Sh;
  return static_cast<float>(std::sqrt(l * l + c * c + h * h + Rt * c * h));
}

std::string to_hex(const Rgb &lin) {
  const Rgb s = linear_to_srgb(lin);
  auto byte = [](float v) {
    return static_cast<int>(std::lround(std::clamp(v, 0.0f, 1.0f) * 255.0f));
  };
  char buf[8];
  std::snprintf(buf, sizeof buf, "#%02x%02x%02x", byte(s.r), byte(s.g), byte(s.b));
  return buf;
}

float luminance(const Rgb &lin) { return 0.2126729f * lin.r + 0.7151522f * lin.g + 0.0721750f * lin.b; }

}  // namespace colorcore
