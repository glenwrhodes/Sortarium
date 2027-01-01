#include "render/panel.h"

#include <algorithm>

#include "core/font.h"
#include "core/rainbow.h"
#include "render/text.h"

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

PanelInfo panelFor(const std::string& name, const Track& track, int maxValue, const Marks& marks) {
    PanelInfo info;
    info.name = name;
    info.values = &track.values();
    info.maxValue = maxValue;
    info.comparisons = track.comparisons();
    info.swaps = track.swaps();
    info.marks = marks;
    return info;
}

void drawPanel(SDL_Renderer* renderer, const SDL_Rect& area, const PanelInfo& info) {
    // Text scale follows the panel size: 4 for the title on a 720p frame.
    const int s = std::max(1, area.h / 200);
    const int titleScale = s + 1;
    const int headerH = kGlyphHeight * titleScale + 5 * s;

    drawText(renderer, area.x, area.y, info.name, titleScale, kTitleColor);

    // Counters sit on the title's baseline. Their positions are fixed from the
    // right, with room for 6-digit counts, so they don't shift as numbers grow.
    const int counterY = area.y + kGlyphBaseline * (titleScale - s);
    const int gap = 3 * kGlyphHeight * s;
    const std::string cmpLabel = "Comparisons ";
    const std::string swpLabel = "Swaps ";
    const int swapsX = area.x + area.w - textWidth(swpLabel + "000,000", s);
    const int cmpX = swapsX - gap - textWidth(cmpLabel + "000,000", s);
    int x = cmpX + drawText(renderer, cmpX, counterY, cmpLabel, s, kLabelColor) + (kGlyphSpacing * s);
    drawText(renderer, x, counterY, formatCount(info.comparisons), s, kTitleColor);
    x = swapsX + drawText(renderer, swapsX, counterY, swpLabel, s, kLabelColor) + (kGlyphSpacing * s);
    drawText(renderer, x, counterY, formatCount(info.swaps), s, kTitleColor);

    if (info.values) {
        const SDL_Rect chart{area.x, area.y + headerH, area.w, area.h - headerH};
        drawBars(renderer, chart, *info.values, info.maxValue, info.marks);
    }
}

void drawFrame(SDL_Renderer* renderer, int width, int height, const PanelInfo& info) {
    SDL_SetRenderDrawColor(renderer, kBackground.r, kBackground.g, kBackground.b, 255);
    SDL_RenderClear(renderer);

    const int margin = width / 32;
    const int footerScale = std::max(1, height / 360);
    const int footerH = kGlyphHeight * footerScale;
    const int footerY = height - footerH - margin / 3;
    drawText(renderer, (width - textWidth(kCopyright, footerScale)) / 2, footerY,
             kCopyright, footerScale, kFooterColor);

    const int top = margin * 2 / 3;
    const SDL_Rect area{margin, top, width - 2 * margin, footerY - margin / 2 - top};
    drawPanel(renderer, area, info);
    SDL_RenderPresent(renderer);
}

} // namespace sortarium
