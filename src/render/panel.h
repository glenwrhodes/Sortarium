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
constexpr SDL_Color kDoneColor{110, 231, 140, 255};
constexpr SDL_Color kCellBorderColor{38, 41, 56, 255};
constexpr SDL_Color kProgressColor{170, 176, 196, 255};
constexpr SDL_Color kGoldColor{255, 203, 64, 255};
constexpr SDL_Color kSilverColor{204, 211, 224, 255};
constexpr SDL_Color kBronzeColor{222, 142, 82, 255};
constexpr SDL_Color kSteelColor{122, 130, 152, 255};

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
    bool done = false; // finished: counters are final, header says "Done"
    double progress = -1; // 0..1 draws a progress bar under the counters; < 0 hides it
    int place = 0;        // > 0 draws a big "1st"/"2nd"/... badge over the chart
    int placeAge = 0;     // frames since the badge appeared (it lands over a few frames)
};

constexpr int kBadgeLandFrames = 6;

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

// The panel rectangles of a cols x rows grid above the footer, row by row.
std::vector<SDL_Rect> gridCells(int width, int height, int cols, int rows);

// Live-mode status shown at the left of the footer.
struct FooterStatus {
    int speed = 0;
    bool paused = false;
};

// Clears to the background, draws the panels in a cols x rows grid and the
// copyright footer. Grid panels get a thin frame that turns green when done.
// With a status, the footer also shows the speed and whether it's paused.
void drawFrame(SDL_Renderer* renderer, int width, int height,
               const std::vector<PanelInfo>& panels, int cols, int rows,
               const FooterStatus* status = nullptr);
// One full-frame panel.
void drawFrame(SDL_Renderer* renderer, int width, int height, const PanelInfo& info);

} // namespace sortarium
