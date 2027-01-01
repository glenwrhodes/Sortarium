#include "render/panel.h"

#include "core/rainbow.h"

namespace sortarium {

namespace {

struct BarGeometry {
    int x, w;
};

// Integer edges so bars tile the area exactly with no drift.
BarGeometry barAt(const SDL_Rect& area, int i, int n) {
    const int x0 = area.x + i * area.w / n;
    const int x1 = area.x + (i + 1) * area.w / n;
    const int gap = (x1 - x0) >= 4 ? 1 : 0;
    return {x0, x1 - x0 - gap};
}

bool isSwapped(const Marks& m, int i) { return m.swapped() && (i == m.swapA || i == m.swapB); }
bool isCompared(const Marks& m, int i) { return m.compared() && (i == m.compareA || i == m.compareB); }

} // namespace

void drawBars(SDL_Renderer* renderer, const SDL_Rect& area,
              const std::vector<int>& values, int maxValue, const Marks& marks) {
    const int n = static_cast<int>(values.size());
    if (n == 0 || maxValue <= 0 || area.w <= 0 || area.h <= 0) return;

    // Swap glow: a translucent full-height column behind each swapped bar.
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
    for (int i = 0; i < n; ++i) {
        if (!isSwapped(marks, i)) continue;
        const BarGeometry g = barAt(area, i, n);
        const Rgb c = rainbow(values[i], maxValue);
        SDL_SetRenderDrawColor(renderer, c.r, c.g, c.b, 70);
        const SDL_Rect glow{g.x - 3, area.y, g.w + 6, area.h};
        SDL_RenderFillRect(renderer, &glow);
    }
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);

    for (int i = 0; i < n; ++i) {
        const BarGeometry g = barAt(area, i, n);
        const int h = values[i] * area.h / maxValue;
        Rgb c;
        if (isSwapped(marks, i))       c = hsvToRgb(rainbowHue(values[i], maxValue), 0.3f, 1.0f);
        else if (isCompared(marks, i)) c = {255, 255, 255};
        else                           c = rainbow(values[i], maxValue);
        SDL_SetRenderDrawColor(renderer, c.r, c.g, c.b, 255);
        const SDL_Rect bar{g.x, area.y + area.h - h, g.w, h};
        SDL_RenderFillRect(renderer, &bar);
    }
}

void drawFrame(SDL_Renderer* renderer, int width, int height,
               const std::vector<int>& values, int maxValue, const Marks& marks) {
    SDL_SetRenderDrawColor(renderer, kBackground.r, kBackground.g, kBackground.b, 255);
    SDL_RenderClear(renderer);
    const int margin = width / 32;
    const SDL_Rect area{margin, margin, width - 2 * margin, height - 2 * margin};
    drawBars(renderer, area, values, maxValue, marks);
    SDL_RenderPresent(renderer);
}

} // namespace sortarium
