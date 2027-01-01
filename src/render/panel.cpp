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
bool isWritten(const Marks& m, int i) {
    return std::find(m.written.begin(), m.written.end(), i) != m.written.end();
}

} // namespace

// A filled upward triangle with its tip at (cx, top).
static void drawTriangleUp(SDL_Renderer* renderer, int cx, int top, int halfWidth, int height) {
    for (int row = 0; row < height; ++row) {
        const int half = (row * halfWidth + height / 2) / std::max(1, height - 1);
        const SDL_Rect line{cx - half, top + row, 2 * half + 1, 1};
        SDL_RenderFillRect(renderer, &line);
    }
}

void drawBars(SDL_Renderer* renderer, const SDL_Rect& fullArea,
              const std::vector<int>& values, int maxValue, const Marks& marks, int pivot) {
    const int n = static_cast<int>(values.size());
    if (n == 0 || maxValue <= 0 || fullArea.w <= 0 || fullArea.h <= 0) return;

    // Keep a strip under the bars for the pivot marker, sized to the bar width.
    const int slot = fullArea.w / n;
    const int markerH = std::max(5, slot);
    const int markerGap = std::max(2, markerH / 3);
    const SDL_Rect area{fullArea.x, fullArea.y, fullArea.w, fullArea.h - markerH - markerGap};
    if (area.h <= 0) return;

    if (pivot >= 0 && pivot < n) {
        const BarGeometry g = barAt(area, pivot, n);
        SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
        drawTriangleUp(renderer, g.x + g.w / 2, area.y + area.h + markerGap,
                       std::max(3, slot * 3 / 4), markerH);
    }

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
        const float hue = rainbowHue(values[i], maxValue);
        const bool written = !isSwapped(marks, i) && isWritten(marks, i);
        Rgb c;
        if (isSwapped(marks, i))       c = hsvToRgb(hue, 0.3f, 1.0f);
        else if (written)              c = hsvToRgb(hue, 0.5f, 1.0f);
        else if (isCompared(marks, i)) c = {255, 255, 255};
        else                           c = rainbow(values[i], maxValue);
        SDL_SetRenderDrawColor(renderer, c.r, c.g, c.b, 255);
        const SDL_Rect bar{g.x, area.y + area.h - h, g.w, h};
        SDL_RenderFillRect(renderer, &bar);

        if (written) {
            // A white cap where the value landed.
            const int capH = std::min(h, std::max(3, g.w / 2));
            SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
            const SDL_Rect cap{g.x, area.y + area.h - h, g.w, capH};
            SDL_RenderFillRect(renderer, &cap);
        }
    }
}

PanelInfo panelFor(const std::string& name, const Track& track, int maxValue, const Marks& marks) {
    PanelInfo info;
    info.name = name;
    info.values = &track.values();
    info.maxValue = maxValue;
    info.comparisons = track.comparisons();
    info.swaps = track.swaps();
    info.writes = track.writes();
    info.marks = marks;
    info.pivot = track.pivot();
    info.gap = track.gap();
    return info;
}

void drawPanel(SDL_Renderer* renderer, const SDL_Rect& area, const PanelInfo& info) {
    // Text scale follows the panel size: 4 for the title on a 720p frame.
    const int s = std::max(1, area.h / 200);
    const int titleScale = s + 1;
    const int counterY = area.y + kGlyphHeight * titleScale + s; // below the title's descenders
    const int headerH = counterY - area.y + kGlyphBaseline * s + 5 * s;

    drawText(renderer, area.x, area.y, info.name, titleScale, kTitleColor);

    // Shell sort's gap, small, at the right end of the title row on its baseline.
    if (info.gap > 0) {
        const std::string label = "Gap ";
        const std::string value = std::to_string(info.gap);
        const int y = area.y + kGlyphBaseline * (titleScale - s);
        const int x = area.x + area.w - textWidth(label + value, s);
        const int labelW = drawText(renderer, x, y, label, s, kLabelColor) + kGlyphSpacing * s;
        drawText(renderer, x + labelW, y, value, s, kTitleColor);
    }

    // Counters on their own row. Each column is wide enough for a 6-digit
    // count, so labels never shift as the numbers grow.
    struct Counter { const char* label; long value; };
    const Counter counters[] = {
        {"Comparisons ", info.comparisons}, {"Swaps ", info.swaps}, {"Writes ", info.writes}};
    const int gap = 2 * kGlyphHeight * s;
    int x = area.x;
    for (const Counter& c : counters) {
        const int labelW = drawText(renderer, x, counterY, c.label, s, kLabelColor) + kGlyphSpacing * s;
        drawText(renderer, x + labelW, counterY, formatCount(c.value), s, kTitleColor);
        x += labelW + textWidth("000,000", s) + gap;
    }

    if (info.values) {
        const SDL_Rect chart{area.x, area.y + headerH, area.w, area.h - headerH};
        drawBars(renderer, chart, *info.values, info.maxValue, info.marks, info.pivot);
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
