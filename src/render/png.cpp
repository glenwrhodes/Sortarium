#include "render/png.h"

#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "stb_image_write.h"

namespace sortarium {

bool savePng(SDL_Surface* surface, const std::string& path) {
    if (!surface || surface->format->format != SDL_PIXELFORMAT_RGBA32) return false;
    // Flat-colour frames compress well anyway; a low level is several times faster than the default 8.
    stbi_write_png_compression_level = 2;
    if (SDL_MUSTLOCK(surface)) SDL_LockSurface(surface);
    const int ok = stbi_write_png(path.c_str(), surface->w, surface->h, 4,
                                  surface->pixels, surface->pitch);
    if (SDL_MUSTLOCK(surface)) SDL_UnlockSurface(surface);
    return ok != 0;
}

} // namespace sortarium
