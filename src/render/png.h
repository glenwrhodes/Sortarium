#pragma once
#include <SDL.h>
#include <string>

namespace sortarium {

// Writes an SDL_PIXELFORMAT_RGBA32 surface to a PNG file. Returns false on failure.
bool savePng(SDL_Surface* surface, const std::string& path);

} // namespace sortarium
