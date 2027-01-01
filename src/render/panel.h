#pragma once
#include <SDL.h>
#include <vector>

#include "core/track.h"

namespace sortarium {

constexpr SDL_Color kBackground{14, 15, 22, 255};

// Bottom-aligned rainbow bars for `values` (each 1..maxValue) filling `area`.
// Compared bars in `marks` are drawn white; swapped bars flash bright with a glow.
void drawBars(SDL_Renderer* renderer, const SDL_Rect& area,
              const std::vector<int>& values, int maxValue, const Marks& marks = {});

// Clears to the background and draws one full-frame chart.
void drawFrame(SDL_Renderer* renderer, int width, int height,
               const std::vector<int>& values, int maxValue, const Marks& marks = {});

} // namespace sortarium
