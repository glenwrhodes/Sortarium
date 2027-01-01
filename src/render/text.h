#pragma once
#include <SDL.h>
#include <string>

namespace sortarium {

// Draws UTF-8 text with its top-left at (x, y), each font pixel scale x scale.
// Returns the width drawn.
int drawText(SDL_Renderer* renderer, int x, int y, const std::string& utf8,
             int scale, SDL_Color color);

} // namespace sortarium
