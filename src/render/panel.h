#pragma once
#include <SDL.h>
#include <string>
#include <vector>

#include "core/track.h"

namespace sortarium {

constexpr SDL_Color kBackground{14, 15, 22, 255};
constexpr SDL_Color kTitleColor{255, 255, 255, 255};
constexpr SDL_Color kLabelColor{140, 146, 165, 255};
constexpr SDL_Color kFooterColor{95, 100, 118, 255};

// Everything one chart panel shows.
struct PanelInfo {
    std::string name;
    const std::vector<int>* values = nullptr;
    int maxValue = 0;
    long comparisons = 0;
    long swaps = 0;
    long writes = 0;
    Marks marks;
    int pivot = -1; // bar with the pivot marker, or -1
    int gap = 0;    // shell sort's gap, shown in the header when > 0
};

PanelInfo panelFor(const std::string& name, const Track& track, int maxValue, const Marks& marks);

// Bottom-aligned rainbow bars for `values` (each 1..maxValue) filling `area`.
// Compared bars in `marks` are drawn white; swapped bars flash bright with a glow;
// written bars flash light with a white cap, where the value landed.
// A strip along the bottom of `area` is kept for the pivot triangle.
void drawBars(SDL_Renderer* renderer, const SDL_Rect& area,
              const std::vector<int>& values, int maxValue, const Marks& marks = {},
              int pivot = -1);

// Header (name, then a row of counters) above the bar chart.
void drawPanel(SDL_Renderer* renderer, const SDL_Rect& area, const PanelInfo& info);

// Clears to the background, draws one full-frame panel and the copyright footer.
void drawFrame(SDL_Renderer* renderer, int width, int height, const PanelInfo& info);

} // namespace sortarium
