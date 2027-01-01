#include "core/rainbow.h"

#include <algorithm>
#include <cmath>

namespace sortarium {

namespace {
constexpr float kLastHue = 280.0f; // stop at violet rather than wrapping back to red

std::uint8_t toByte(float v) {
    return static_cast<std::uint8_t>(std::lround(std::clamp(v, 0.0f, 1.0f) * 255.0f));
}
} // namespace

Rgb hsvToRgb(float h, float s, float v) {
    h = std::fmod(h, 360.0f);
    if (h < 0) h += 360.0f;
    const float c = v * s;
    const float hp = h / 60.0f;
    const float x = c * (1.0f - std::fabs(std::fmod(hp, 2.0f) - 1.0f));
    float r = 0, g = 0, b = 0;
    switch (static_cast<int>(hp)) {
    case 0: r = c; g = x; break;
    case 1: r = x; g = c; break;
    case 2: g = c; b = x; break;
    case 3: g = x; b = c; break;
    case 4: r = x; b = c; break;
    default: r = c; b = x; break;
    }
    const float m = v - c;
    return {toByte(r + m), toByte(g + m), toByte(b + m)};
}

float rainbowHue(int value, int maxValue) {
    if (maxValue <= 1) return 0.0f;
    const int clamped = std::clamp(value, 1, maxValue);
    return kLastHue * static_cast<float>(clamped - 1) / static_cast<float>(maxValue - 1);
}

Rgb rainbow(int value, int maxValue) {
    return hsvToRgb(rainbowHue(value, maxValue), 0.85f, 1.0f);
}

} // namespace sortarium
