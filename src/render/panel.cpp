#include "render/panel.h"

#include <algorithm>

#include "core/font.h"
#include "core/lineup.h"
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
    info.done = track.finished();
    return info;
}

// A big place badge ("1st", ...) in a coloured box, centred on (cx, cy).
// `scale` is the font scale; the box grows with it.
static void drawBadge(SDL_Renderer* renderer, int cx, int cy, int place, int scale) {
    const std::string label = ordinal(place);
    const SDL_Color fill = place == 1 ? kGoldColor : place == 2 ? kSilverColor
                         : place == 3 ? kBronzeColor : kSteelColor;
    const int textW = textWidth(label, scale);
    const int textH = kGlyphBaseline * scale;
    const int pad = 2 * scale;
    const SDL_Rect box{cx - textW / 2 - pad, cy - textH / 2 - pad, textW + 2 * pad, textH + 2 * pad};
    // A dark drop shadow so the badge stands off the bars behind it.
    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
    const SDL_Rect shadow{box.x + scale / 2 + 1, box.y + scale / 2 + 1, box.w, box.h};
    SDL_RenderFillRect(renderer, &shadow);
    SDL_SetRenderDrawColor(renderer, fill.r, fill.g, fill.b, 255);
    SDL_RenderFillRect(renderer, &box);
    drawText(renderer, box.x + pad, box.y + pad, label, scale, kBackground);
}

void drawPanel(SDL_Renderer* renderer, const SDL_Rect& area, const PanelInfo& info) {
    // Text scale follows the panel size: 3 for the counters on a full 720p
    // frame, 1 in a 720p grid cell, 2 in a 1080p grid cell.
    const int s = std::max(1, std::min(area.h / 200, area.w / 200));
    const int titleScale = s + 1;
    const int counterY = area.y + kGlyphHeight * titleScale + s; // below the title's descenders

    drawText(renderer, area.x, area.y, info.name, titleScale, kTitleColor);

    if (info.done) {
        // Finished: a green "Done" at the right end of the title row.
        const char* done = "Done";
        drawText(renderer, area.x + area.w - textWidth(done, titleScale), area.y, done, titleScale,
                 kDoneColor);
    } else if (info.gap > 0) {
        // Shell sort's gap, small, at the right end of the title row on its baseline.
        const std::string label = "Gap ";
        const std::string value = std::to_string(info.gap);
        const int y = area.y + kGlyphBaseline * (titleScale - s);
        const int x = area.x + area.w - textWidth(label + value, s);
        const int labelW = drawText(renderer, x, y, label, s, kLabelColor) + kGlyphSpacing * s;
        drawText(renderer, x + labelW, y, value, s, kTitleColor);
    }

    // Counters below the title. Each column is wide enough for a 5-digit count
    // (100 bars never need more), so labels never shift as the numbers grow;
    // columns that don't fit on the row wrap onto the next one.
    struct Counter { const char* label; long value; };
    const Counter counters[] = {
        {"Comparisons ", info.comparisons}, {"Swaps ", info.swaps}, {"Writes ", info.writes}};
    const int gap = kGlyphHeight * s;
    const int rowH = kGlyphHeight * s + 2 * s;
    int x = area.x;
    int y = counterY;
    for (const Counter& c : counters) {
        const int labelW = textWidth(c.label, s) + kGlyphSpacing * s;
        const int columnW = labelW + textWidth("00,000", s);
        if (x > area.x && x + columnW > area.x + area.w) { x = area.x; y += rowH; }
        drawText(renderer, x, y, c.label, s, kLabelColor);
        drawText(renderer, x + labelW, y, formatCount(c.value), s, kTitleColor);
        x += columnW + gap;
    }
    int headerBottom = y + kGlyphHeight * s + 3 * s;

    // Progress through the recording: a thin bar the width of the panel.
    if (info.progress >= 0) {
        const int barH = std::max(3, 2 * s);
        const SDL_Rect track{area.x, headerBottom, area.w, barH};
        SDL_SetRenderDrawColor(renderer, kCellBorderColor.r, kCellBorderColor.g, kCellBorderColor.b, 255);
        SDL_RenderFillRect(renderer, &track);
        const double p = std::clamp(info.progress, 0.0, 1.0);
        const SDL_Color c = info.done ? kDoneColor : kProgressColor;
        SDL_SetRenderDrawColor(renderer, c.r, c.g, c.b, 255);
        const SDL_Rect fill{area.x, headerBottom, static_cast<int>(area.w * p + 0.5), barH};
        SDL_RenderFillRect(renderer, &fill);
        headerBottom += barH + 3 * s;
    }

    const SDL_Rect chart{area.x, headerBottom, area.w, area.y + area.h - headerBottom};
    if (info.values) {
        drawBars(renderer, chart, *info.values, info.maxValue, info.marks, info.pivot);
    }

    if (info.place > 0) {
        // Lands from twice its size down to its resting size over a few frames,
        // in the upper-left of the chart, which a sorted rainbow leaves empty.
        const int base = std::max(2, chart.h / 40);
        const int age = std::clamp(info.placeAge, 0, kBadgeLandFrames);
        const int scale = base + base * (kBadgeLandFrames - age) / kBadgeLandFrames;
        drawBadge(renderer, chart.x + chart.w / 4, chart.y + chart.h / 3, info.place, scale);
    }
}

namespace {

int footerScaleFor(int height) { return std::max(1, height / 360); }
int footerTop(int width, int height) {
    return height - kGlyphHeight * footerScaleFor(height) - (width / 32) / 3;
}

// Everything above the footer, inside the frame margins.
SDL_Rect contentArea(int width, int height) {
    const int margin = width / 32;
    const int top = margin * 2 / 3;
    return {margin, top, width - 2 * margin, footerTop(width, height) - margin / 2 - top};
}

void drawOutline(SDL_Renderer* renderer, const SDL_Rect& r, int thickness, SDL_Color c) {
    SDL_SetRenderDrawColor(renderer, c.r, c.g, c.b, 255);
    const SDL_Rect sides[] = {{r.x, r.y, r.w, thickness},
                              {r.x, r.y + r.h - thickness, r.w, thickness},
                              {r.x, r.y, thickness, r.h},
                              {r.x + r.w - thickness, r.y, thickness, r.h}};
    SDL_RenderFillRects(renderer, sides, 4);
}

} // namespace

std::vector<SDL_Rect> gridCells(int width, int height, int cols, int rows) {
    const SDL_Rect area = contentArea(width, height);
    if (cols * rows == 1) return {area};
    const int gap = width / 64;
    const int cellW = (area.w - (cols - 1) * gap) / cols;
    const int cellH = (area.h - (rows - 1) * gap) / rows;
    std::vector<SDL_Rect> cells;
    for (int r = 0; r < rows; ++r) {
        for (int c = 0; c < cols; ++c) {
            cells.push_back({area.x + c * (cellW + gap), area.y + r * (cellH + gap), cellW, cellH});
        }
    }
    return cells;
}

void drawFrame(SDL_Renderer* renderer, int width, int height,
               const std::vector<PanelInfo>& panels, int cols, int rows,
               const FooterStatus* status) {
    SDL_SetRenderDrawColor(renderer, kBackground.r, kBackground.g, kBackground.b, 255);
    SDL_RenderClear(renderer);

    const int fs = footerScaleFor(height);
    const int fy = footerTop(width, height);
    drawText(renderer, (width - textWidth(kCopyright, fs)) / 2, fy, kCopyright, fs, kFooterColor);
    if (status) {
        int x = contentArea(width, height).x;
        x += drawText(renderer, x, fy, "Speed ", fs, kFooterColor) + kGlyphSpacing * fs;
        x += drawText(renderer, x, fy, std::to_string(status->speed), fs, kLabelColor);
        if (status->paused) {
            x += 3 * kGlyphHeight * fs;
            drawText(renderer, x, fy, "PAUSED", fs, kGoldColor);
        }
    }

    const std::vector<SDL_Rect> cells = gridCells(width, height, cols, rows);
    const bool grid = cells.size() > 1;
    for (std::size_t i = 0; i < panels.size() && i < cells.size(); ++i) {
        SDL_Rect area = cells[i];
        if (grid) {
            // Each grid panel sits in a thin frame that turns green when it's done.
            const int pad = std::max(4, width / 160);
            drawOutline(renderer, area, panels[i].done ? 2 : 1,
                        panels[i].done ? kDoneColor : kCellBorderColor);
            area = {area.x + pad, area.y + pad, area.w - 2 * pad, area.h - 2 * pad};
        }
        drawPanel(renderer, area, panels[i]);
    }
    SDL_RenderPresent(renderer);
}

void drawFrame(SDL_Renderer* renderer, int width, int height, const PanelInfo& info) {
    drawFrame(renderer, width, height, std::vector<PanelInfo>{info}, 1, 1);
}

} // namespace sortarium
