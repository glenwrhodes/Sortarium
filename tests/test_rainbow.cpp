#include "doctest.h"

#include "core/rainbow.h"

using namespace sortarium;

TEST_CASE("hsvToRgb hits the primary colours and wraps hue") {
    CHECK(hsvToRgb(0, 1, 1) == Rgb{255, 0, 0});
    CHECK(hsvToRgb(120, 1, 1) == Rgb{0, 255, 0});
    CHECK(hsvToRgb(240, 1, 1) == Rgb{0, 0, 255});
    CHECK(hsvToRgb(360, 1, 1) == Rgb{255, 0, 0});
    CHECK(hsvToRgb(-120, 1, 1) == Rgb{0, 0, 255});
    CHECK(hsvToRgb(77, 0, 1) == Rgb{255, 255, 255}); // no saturation is grey/white
    CHECK(hsvToRgb(200, 1, 0) == Rgb{0, 0, 0});      // no value is black
}

TEST_CASE("rainbow runs red to violet across the value range") {
    CHECK(rainbowHue(1, 100) == doctest::Approx(0.0f));
    CHECK(rainbowHue(100, 100) == doctest::Approx(280.0f));
    CHECK(rainbow(1, 100).r == 255); // smallest bar is red
    CHECK(rainbow(1, 100).b < 60);
    const Rgb top = rainbow(100, 100); // largest bar is violet: blue strongest, some red, little green
    CHECK(top.b == 255);
    CHECK(top.r > top.g);

    // Hue rises strictly with value, so a sorted array is a smooth gradient.
    for (int v = 2; v <= 100; ++v) CHECK(rainbowHue(v, 100) > rainbowHue(v - 1, 100));
}

TEST_CASE("rainbowHue clamps out-of-range values and tiny ranges") {
    CHECK(rainbowHue(0, 100) == doctest::Approx(0.0f));
    CHECK(rainbowHue(500, 100) == doctest::Approx(280.0f));
    CHECK(rainbowHue(1, 1) == doctest::Approx(0.0f));
}
