#pragma once
#include <cstdint>

namespace sortarium {

struct Rgb {
    std::uint8_t r, g, b;
    bool operator==(const Rgb& o) const { return r == o.r && g == o.g && b == o.b; }
};

// Hue in degrees (wrapped into [0,360)), saturation and value in [0,1].
Rgb hsvToRgb(float hueDegrees, float saturation, float value);

// Hue for a bar value in 1..maxValue: 1 is red, maxValue is violet.
float rainbowHue(int value, int maxValue);

// Colour of a bar holding `value` (1..maxValue). A sorted array is a smooth rainbow.
Rgb rainbow(int value, int maxValue);

} // namespace sortarium
