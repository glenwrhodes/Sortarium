#include "render/text.h"

#include <vector>

#include "core/font.h"

namespace sortarium {

int drawText(SDL_Renderer* renderer, int x, int y, const std::string& utf8,
             int scale, SDL_Color color) {
    std::vector<SDL_Rect> rects;
    int penX = x;
    for (char32_t cp : decodeUtf8(utf8)) {
        const Glyph& g = glyphFor(cp);
        const int w = g.width();
        for (int row = 0; row < kGlyphHeight; ++row) {
            // One rectangle per horizontal run of lit pixels.
            for (int col = 0; col < w;) {
                if (!g.lit(col, row)) { ++col; continue; }
                int end = col;
                while (end < w && g.lit(end, row)) ++end;
                rects.push_back({penX + col * scale, y + row * scale, (end - col) * scale, scale});
                col = end;
            }
        }
        penX += (w + kGlyphSpacing) * scale;
    }
    if (!rects.empty()) {
        SDL_SetRenderDrawColor(renderer, color.r, color.g, color.b, color.a);
        SDL_RenderFillRects(renderer, rects.data(), static_cast<int>(rects.size()));
    }
    return textWidth(utf8, scale);
}

} // namespace sortarium
