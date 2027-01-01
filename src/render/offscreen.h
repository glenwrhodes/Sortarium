#pragma once
#include <SDL.h>

namespace sortarium {

// An in-memory RGBA surface with a software renderer drawing into it.
// Never creates a window, so it works with no display at all.
class Offscreen {
public:
    Offscreen(int width, int height);
    ~Offscreen();
    Offscreen(const Offscreen&) = delete;
    Offscreen& operator=(const Offscreen&) = delete;

    bool ok() const { return surface_ && renderer_; }
    SDL_Renderer* renderer() const { return renderer_; }
    SDL_Surface* surface() const { return surface_; }
    int width() const { return width_; }
    int height() const { return height_; }

private:
    int width_, height_;
    SDL_Surface* surface_ = nullptr;
    SDL_Renderer* renderer_ = nullptr;
};

} // namespace sortarium
