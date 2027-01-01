// Sortarium - sorting algorithm visualiser.
// (C) 2027 Tiny Moosh Games Inc.

#include <SDL.h>

#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <string>
#include <vector>

#include "core/algorithms.h"
#include "core/shuffle.h"
#include "core/track.h"
#include "render/offscreen.h"
#include "render/panel.h"
#include "render/png.h"

using namespace sortarium;

namespace {

constexpr int kBars = 100;
constexpr int kWidth = 1280;
constexpr int kHeight = 720;
constexpr int kHoldFrames = 30; // frames of the finished rainbow at the end

struct Options {
    bool check = false;
    std::string framesDir;
    int count = 0; // 0 = until sorted, plus the hold
    int speed = 24; // operations per frame
    std::uint32_t seed = 42;
    const Algorithm* algo = &algorithms().front();
};

void printUsage() {
    std::string ids;
    for (const Algorithm& a : algorithms()) ids += (ids.empty() ? "" : ", ") + std::string(a.id);
    std::printf("Sortarium 0.1 - (C) 2027 Tiny Moosh Games Inc.\n"
                "usage:\n"
                "  sortarium --check                     start up, self-test, exit (no window)\n"
                "  sortarium --frames DIR [--algo A] [--count N] [--speed K] [--seed S]\n"
                "                                        render the sort to DIR/frame_00000.png ...\n"
                "                                        A is one of: %s (default %s)\n"
                "                                        K operations per frame (default 24);\n"
                "                                        stops when sorted, or after N frames\n",
                ids.c_str(), algorithms().front().id);
}

bool parsePositive(const char* name, const char* v, int& out) {
    out = std::atoi(v);
    if (out < 1) { std::fprintf(stderr, "%s must be at least 1\n", name); return false; }
    return true;
}

bool parseArgs(int argc, char** argv, Options& o) {
    for (int i = 1; i < argc; ++i) {
        const std::string a = argv[i];
        auto next = [&](const char* name) -> const char* {
            if (i + 1 >= argc) { std::fprintf(stderr, "%s needs a value\n", name); return nullptr; }
            return argv[++i];
        };
        if (a == "--check") {
            o.check = true;
        } else if (a == "--frames") {
            const char* v = next("--frames"); if (!v) return false; o.framesDir = v;
        } else if (a == "--count") {
            const char* v = next("--count"); if (!v || !parsePositive("--count", v, o.count)) return false;
        } else if (a == "--speed") {
            const char* v = next("--speed"); if (!v || !parsePositive("--speed", v, o.speed)) return false;
        } else if (a == "--seed") {
            const char* v = next("--seed"); if (!v) return false;
            o.seed = static_cast<std::uint32_t>(std::strtoul(v, nullptr, 10));
        } else if (a == "--algo") {
            const char* v = next("--algo"); if (!v) return false;
            o.algo = findAlgorithm(v);
            if (!o.algo) { std::fprintf(stderr, "unknown algorithm: %s\n", v); return false; }
        } else {
            std::fprintf(stderr, "unknown option: %s\n", a.c_str());
            return false;
        }
    }
    return true;
}

// Colour at (x,y) of an RGBA32 surface.
SDL_Color pixelAt(SDL_Surface* s, int x, int y) {
    const auto* p = static_cast<const std::uint8_t*>(s->pixels) + y * s->pitch + x * 4;
    return {p[0], p[1], p[2], p[3]};
}

bool sameColor(SDL_Color a, SDL_Color b) { return a.r == b.r && a.g == b.g && a.b == b.b; }

int runCheck(std::uint32_t seed) {
    std::vector<int> values = makeShuffled(kBars, seed);
    std::vector<int> sorted = values;
    std::sort(sorted.begin(), sorted.end());
    for (int i = 0; i < kBars; ++i) {
        if (sorted[i] != i + 1) { std::fprintf(stderr, "check: shuffle is not 1..%d\n", kBars); return 1; }
    }

    for (const Algorithm& algo : algorithms()) {
        Track t(values, algo.record(values));
        while (t.step()) {}
        if (t.values() != sorted) { std::fprintf(stderr, "check: %s playback is not sorted\n", algo.name); return 1; }
    }

    const Algorithm& first = algorithms().front();
    Track track(values, first.record(values));
    track.advance(static_cast<int>(track.totalOps() / 2));
    Offscreen off(kWidth, kHeight);
    if (!off.ok()) { std::fprintf(stderr, "check: offscreen renderer failed: %s\n", SDL_GetError()); return 1; }
    drawFrame(off.renderer(), kWidth, kHeight, panelFor(first.name, track, kBars, {}));

    SDL_Surface* s = off.surface();
    if (!sameColor(pixelAt(s, 1, 1), kBackground)) {
        std::fprintf(stderr, "check: corner is not background\n"); return 1;
    }
    auto count = [&](int y0, int y1, auto pred) {
        int n = 0;
        for (int y = y0; y < y1; ++y)
            for (int x = 0; x < kWidth; ++x) n += pred(pixelAt(s, x, y)) ? 1 : 0;
        return n;
    };
    if (count(0, 70, [](SDL_Color c) { return sameColor(c, kTitleColor); }) == 0) {
        std::fprintf(stderr, "check: no title or counters drawn\n"); return 1;
    }
    if (count(kHeight - 40, kHeight, [](SDL_Color c) { return sameColor(c, kFooterColor); }) == 0) {
        std::fprintf(stderr, "check: no copyright footer drawn\n"); return 1;
    }
    if (count(kHeight / 3, kHeight * 2 / 3, [](SDL_Color c) { return !sameColor(c, kBackground); }) < 10000) {
        std::fprintf(stderr, "check: bars missing\n"); return 1;
    }
    std::puts("Sortarium check OK");
    return 0;
}

int runFrames(const Options& o) {
    std::error_code ec;
    std::filesystem::create_directories(o.framesDir, ec);
    if (ec) { std::fprintf(stderr, "cannot create %s: %s\n", o.framesDir.c_str(), ec.message().c_str()); return 1; }

    Offscreen off(kWidth, kHeight);
    if (!off.ok()) { std::fprintf(stderr, "offscreen renderer failed: %s\n", SDL_GetError()); return 1; }

    const std::vector<int> values = makeShuffled(kBars, o.seed);
    Track track(values, o.algo->record(values));

    // Frame 0 is the shuffled start; each later frame advances `speed` operations.
    int written = 0;
    int held = 0;
    for (int f = 0; o.count == 0 || f < o.count; ++f) {
        Marks marks;
        if (f > 0) {
            if (track.finished() && held++ >= kHoldFrames) break;
            marks = track.advance(o.speed);
        }
        drawFrame(off.renderer(), kWidth, kHeight, panelFor(o.algo->name, track, kBars, marks));
        char name[32];
        std::snprintf(name, sizeof name, "frame_%05d.png", f);
        const std::string path = (std::filesystem::path(o.framesDir) / name).string();
        if (!savePng(off.surface(), path)) { std::fprintf(stderr, "failed to write %s\n", path.c_str()); return 1; }
        ++written;
    }
    std::printf("wrote %d frame(s) to %s (%ld compares, %ld swaps, %ld writes, %s)\n", written,
                o.framesDir.c_str(), track.comparisons(), track.swaps(), track.writes(),
                track.finished() ? "sorted" : "not finished");
    return 0;
}

} // namespace

int main(int argc, char** argv) {
    Options o;
    if (!parseArgs(argc, argv, o)) { printUsage(); return 2; }
    if (!o.check && o.framesDir.empty()) { printUsage(); return 0; }

    // Headless modes initialise no SDL subsystems at all: no video, so no window is possible.
    SDL_SetMainReady();
    if (SDL_Init(0) != 0) { std::fprintf(stderr, "SDL_Init failed: %s\n", SDL_GetError()); return 1; }
    const int rc = o.check ? runCheck(o.seed) : runFrames(o);
    SDL_Quit();
    return rc;
}
