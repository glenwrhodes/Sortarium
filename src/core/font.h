#pragma once
#include <string>
#include <vector>

namespace sortarium {

// A tiny bitmap font. Glyphs are 5 pixels wide (the copyright sign is 7) and
// 9 rows tall: rows 0-6 sit on the baseline, rows 7-8 hold descenders.
constexpr int kGlyphHeight = 9;
constexpr int kGlyphBaseline = 7; // rows above the baseline
constexpr int kGlyphSpacing = 1;  // blank columns between glyphs

struct Glyph {
    char32_t code;
    const char* rows[kGlyphHeight]; // '#' = lit; missing rows are blank

    int width() const;
    bool lit(int x, int y) const;
};

// The glyph for a code point; anything the font lacks draws as '?'.
const Glyph& glyphFor(char32_t code);
const std::vector<Glyph>& allGlyphs();

// Code points of a UTF-8 string; malformed bytes become U+FFFD.
std::u32string decodeUtf8(const std::string& utf8);

// Width in pixels of the text drawn at `scale`, with no trailing spacing.
int textWidth(const std::string& utf8, int scale);

// 4872 -> "4,872".
std::string formatCount(long n);

// The copyright line shown on every frame.
extern const char* const kCopyright;

} // namespace sortarium
