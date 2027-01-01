#include "doctest.h"

#include "core/font.h"

#include <cstring>
#include <set>

using namespace sortarium;

TEST_CASE("every glyph is well formed and unique") {
    std::set<char32_t> seen;
    for (const Glyph& g : allGlyphs()) {
        CAPTURE(static_cast<unsigned>(g.code));
        CHECK(seen.insert(g.code).second);
        const int w = g.width();
        CHECK((w == 5 || (g.code == U'\u00A9' && w == 7)));
        for (int row = 0; row < kGlyphHeight; ++row) {
            if (!g.rows[row]) continue;
            CHECK(static_cast<int>(std::strlen(g.rows[row])) == w);
            for (const char* p = g.rows[row]; *p; ++p) CHECK((*p == '#' || *p == '.'));
        }
    }
}

TEST_CASE("the font covers what the app draws") {
    const std::string needed = std::string("Bubble sort Comparisons Swaps 0123456789,") + kCopyright;
    for (char32_t cp : decodeUtf8(needed)) {
        CAPTURE(static_cast<unsigned>(cp));
        CHECK(glyphFor(cp).code == cp);
    }
    CHECK(glyphFor(U'\u20AC').code == U'?'); // euro sign isn't in the font
}

TEST_CASE("decodeUtf8 handles ASCII, the copyright sign and bad bytes") {
    CHECK(decodeUtf8("Ab") == U"Ab");
    CHECK(decodeUtf8("\xC2\xA9 2027") == U"\u00A9 2027");
    CHECK(decodeUtf8("\xE2\x82\xAC") == U"\u20AC");
    CHECK(decodeUtf8("a\xC2") == U"a\uFFFD");      // truncated sequence
    CHECK(decodeUtf8("\xFFz") == U"\uFFFDz");      // invalid lead byte
    CHECK(decodeUtf8("\xC2z") == U"\uFFFDz");      // missing continuation
}

TEST_CASE("textWidth counts glyph widths plus spacing, times scale") {
    CHECK(textWidth("", 3) == 0);
    CHECK(textWidth("A", 1) == 5);
    CHECK(textWidth("AB", 1) == 11);
    CHECK(textWidth("AB", 3) == 33);
    CHECK(textWidth("\xC2\xA9", 2) == 14);
}

TEST_CASE("formatCount groups thousands") {
    CHECK(formatCount(0) == "0");
    CHECK(formatCount(999) == "999");
    CHECK(formatCount(1000) == "1,000");
    CHECK(formatCount(4872) == "4,872");
    CHECK(formatCount(1234567) == "1,234,567");
    CHECK(formatCount(-1234) == "-1,234");
}
