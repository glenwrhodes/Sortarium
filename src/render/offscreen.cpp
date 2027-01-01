#include "render/offscreen.h"

namespace sortarium {

Offscreen::Offscreen(int width, int height) : width_(width), height_(height) {
    // RGBA32 is R,G,B,A byte order in memory on any platform: what the PNG writer wants.
    surface_ = SDL_CreateRGBSurfaceWithFormat(0, width, height, 32, SDL_PIXELFORMAT_RGBA32);
    if (surface_) renderer_ = SDL_CreateSoftwareRenderer(surface_);
}

Offscreen::~Offscreen() {
    if (renderer_) SDL_DestroyRenderer(renderer_);
    if (surface_) SDL_FreeSurface(surface_);
}

} // namespace sortarium
