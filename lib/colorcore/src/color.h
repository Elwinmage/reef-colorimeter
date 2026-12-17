// Colour science helpers: sRGB <-> linear RGB <-> CIE XYZ (D65) <-> CIELAB,
// and the CIEDE2000 colour difference.
//
// The camera output is treated as sRGB. The absolute colours are not exact
// (no camera profile), but every comparison is made between pictures taken by
// the same camera under the same light, so only consistency matters.
#pragma once

#include <string>

namespace colorcore {

// Linear or gamma-encoded RGB, components in 0..1
struct Rgb {
  float r = 0, g = 0, b = 0;
};

struct Lab {
  float L = 0, a = 0, b = 0;
};

// sRGB transfer function (IEC 61966-2-1)
float srgb_to_linear(float c);
float linear_to_srgb(float c);

Rgb srgb_to_linear(const Rgb &c);
Rgb linear_to_srgb(const Rgb &c);

// Linear sRGB (D65) -> CIELAB (D65 reference white)
Lab linear_to_lab(const Rgb &lin);
// CIELAB -> linear sRGB, unclamped
Rgb lab_to_linear(const Lab &lab);

// Euclidean distance in Lab (CIE76)
float delta_e76(const Lab &x, const Lab &y);
// CIEDE2000 with kL = kC = kH = 1
float delta_e2000(const Lab &x, const Lab &y);

// "#rrggbb" of a linear colour (clamped), for the user interface
std::string to_hex(const Rgb &lin);

// Relative luminance Y of a linear colour
float luminance(const Rgb &lin);

}  // namespace colorcore
