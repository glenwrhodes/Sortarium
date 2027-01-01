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
#include "core/lineup.h"
#include "core/shuffle.h"
#include "core/track.h"
#include "render/offscreen.h"
#include "render/panel.h"
#include "render/png.h"

using namespace sortarium;

namespace {

constexpr int kBars = 100;
constexpr int kHoldFrames = 30; // frames of the finished result at the end

enum class View { Single, All, Race };

std::vector<const Algorithm*> defaultRace() {
    return {findAlgorithm("bubble"), findAlgorithm("insertion"), findAlgorithm("merge"),
            findAlgorithm("quick")};
}

struct Options {
    bool check = false;
    std::string framesDir;
    int count = 0; // 0 = until sorted, plus the hold
    int speed = 24; // operations per frame
    std::uint32_t seed = 42;
    int width = 1280, height = 720;
    View view = View::Single;
    const Algorithm* algo = &algorithms().front();
    std::vector<const Algorithm*> race = defaultRace();
};

// Which algorithms a view shows, in what grid, and with which extras.
struct Layout {
    std::vector<const Algorithm*> algos;
    int cols = 1, rows = 1;
    bool progress = false; // progress bar on each panel
    bool places = false;   // 1st/2nd/... badges as they finish
};

Layout layoutFor(View view, const Options& o) {
    Layout l;
    switch (view) {
    case View::All:
        for (const Algorithm& a : algorithms()) l.algos.push_back(&a);
        l.cols = 4;
        l.rows = 2;
        l.progress = true;
        break;
    case View::Race:
        l.algos = o.race;
        l.cols = 2;
        l.rows = 2;
        l.progress = true;
        l.places = true;
        break;
    case View::Single:
        l.algos = {o.algo};
        break;
    }
    return l;
}

void printUsage() {
    std::string ids;
    for (const Algorithm& a : algorithms()) ids += (ids.empty() ? "" : ", ") + std::string(a.id);
    std::printf("Sortarium 0.1 - (C) 2027 Tiny Moosh Games Inc.\n"
                "usage:\n"
                "  sortarium --check                     start up, self-test, exit (no window)\n"
                "  sortarium --frames DIR [options]      render to DIR/frame_00000.png ...\n"
                "options:\n"
                "  --view single|all|race   one algorithm (default), all eight in a grid,\n"
                "                           or a race of four with 1st-4th badges\n"
                "  --algo A                 single view's algorithm (default %s)\n"
                "  --race A,B,C,D           the race's four (default bubble,insertion,merge,quick);\n"
                "                           implies --view race\n"
                "  --size WxH               frame size (default 1280x720)\n"
                "  --speed K                operations per frame (default 24)\n"
                "  --count N                stop after N frames (default: when all are sorted)\n"
                "  --seed S                 shuffle seed (default 42)\n"
                "algorithms: %s\n",
                algorithms().front().id, ids.c_str());
}

// "1920x1080" -> width, height. Sizes from 320x240 to 7680x4320.
bool parseSize(const char* v, int& w, int& h) {
    int pw = 0, ph = 0;
    char x = 0, extra = 0;
    if (std::sscanf(v, "%d%c%d%c", &pw, &x, &ph, &extra) != 3 || (x != 'x' && x != 'X') ||
        pw < 320 || ph < 240 || pw > 7680 || ph > 4320) {
        std::fprintf(stderr, "--size must be WxH between 320x240 and 7680x4320, e.g. 1920x1080\n");
        return false;
    }
    w = pw;
    h = ph;
    return true;
}

// "bubble,merge,quick,heap" -> four algorithms.
bool parseRace(const std::string& v, std::vector<const Algorithm*>& out) {
    std::vector<const Algorithm*> race;
    std::size_t start = 0;
    while (start <= v.size()) {
        const std::size_t comma = std::min(v.find(',', start), v.size());
        const std::string id = v.substr(start, comma - start);
        const Algorithm* a = findAlgorithm(id);
        if (!a) { std::fprintf(stderr, "unknown algorithm in --race: '%s'\n", id.c_str()); return false; }
        race.push_back(a);
        start = comma + 1;
    }
    if (race.size() != 4) { std::fprintf(stderr, "--race needs exactly four algorithms\n"); return false; }
    out = race;
    return true;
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
        } else if (a == "--view") {
            const char* v = next("--view"); if (!v) return false;
            const std::string view = v;
            if (view == "single")    o.view = View::Single;
            else if (view == "all")  o.view = View::All;
            else if (view == "race") o.view = View::Race;
            else { std::fprintf(stderr, "unknown view: %s\n", v); return false; }
        } else if (a == "--race") {
            const char* v = next("--race"); if (!v || !parseRace(v, o.race)) return false;
            o.view = View::Race;
        } else if (a == "--size") {
            const char* v = next("--size"); if (!v || !parseSize(v, o.width, o.height)) return false;
        } else {
            std::fprintf(stderr, "unknown option: %s\n", a.c_str());
            return false;
        }
    }
    return true;
}

void drawLineup(const Offscreen& off, const Lineup& lineup, const Layout& layout,
                const std::vector<Marks>& marks) {
    std::vector<PanelInfo> panels;
    for (std::size_t i = 0; i < lineup.size(); ++i) {
        PanelInfo p = panelFor(lineup.algorithm(i).name, lineup.track(i), kBars,
                               i < marks.size() ? marks[i] : Marks{});
        if (layout.progress) p.progress = lineup.track(i).progress();
        if (layout.places && lineup.place(i) > 0) {
            p.place = lineup.place(i);
            p.placeAge = lineup.ticks() - lineup.finishTick(i);
        }
        panels.push_back(p);
    }
    drawFrame(off.renderer(), off.width(), off.height(), panels, layout.cols, layout.rows);
}

// Colour at (x,y) of an RGBA32 surface.
SDL_Color pixelAt(SDL_Surface* s, int x, int y) {
    const auto* p = static_cast<const std::uint8_t*>(s->pixels) + y * s->pitch + x * 4;
    return {p[0], p[1], p[2], p[3]};
}

bool sameColor(SDL_Color a, SDL_Color b) { return a.r == b.r && a.g == b.g && a.b == b.b; }

// Pixels in `r` of surface `s` matching `pred`.
template <typename Pred>
int countPixels(SDL_Surface* s, const SDL_Rect& r, Pred pred) {
    int n = 0;
    for (int y = r.y; y < r.y + r.h; ++y)
        for (int x = r.x; x < r.x + r.w; ++x) n += pred(pixelAt(s, x, y)) ? 1 : 0;
    return n;
}

int runCheck(const Options& o) {
    std::vector<int> values = makeShuffled(kBars, o.seed);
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

    const int kWidth = 1280, kHeight = 720;
    Offscreen off(kWidth, kHeight);
    if (!off.ok()) { std::fprintf(stderr, "check: offscreen renderer failed: %s\n", SDL_GetError()); return 1; }
    SDL_Surface* s = off.surface();
    auto isTitle = [](SDL_Color c) { return sameColor(c, kTitleColor); };
    auto isFooter = [](SDL_Color c) { return sameColor(c, kFooterColor); };
    auto notBackground = [](SDL_Color c) { return !sameColor(c, kBackground); };

    // Single view, half way through the first algorithm.
    Options singleOpts = o;
    singleOpts.algo = &algorithms().front();
    const Layout single = layoutFor(View::Single, singleOpts);
    Lineup one(single.algos, values);
    one.advance(static_cast<int>(one.track(0).totalOps() / 2));
    drawLineup(off, one, single, {});
    if (!sameColor(pixelAt(s, 1, 1), kBackground)) { std::fprintf(stderr, "check: corner is not background\n"); return 1; }
    if (countPixels(s, {0, 0, kWidth, 70}, isTitle) == 0) { std::fprintf(stderr, "check: no title or counters drawn\n"); return 1; }
    if (countPixels(s, {0, kHeight - 40, kWidth, 40}, isFooter) == 0) { std::fprintf(stderr, "check: no copyright footer drawn\n"); return 1; }
    if (countPixels(s, {0, kHeight / 3, kWidth, kHeight / 3}, notBackground) < 10000) { std::fprintf(stderr, "check: bars missing\n"); return 1; }

    // All-eight view part way through: every grid cell has a title and bars.
    const Layout all = layoutFor(View::All, o);
    Lineup eight(all.algos, values);
    drawLineup(off, eight, all, eight.advance(500));
    const std::vector<SDL_Rect> cells = gridCells(kWidth, kHeight, all.cols, all.rows);
    for (std::size_t i = 0; i < cells.size(); ++i) {
        const SDL_Rect& c = cells[i];
        const SDL_Rect top{c.x, c.y, c.w, 30};
        const SDL_Rect lower{c.x + 4, c.y + c.h / 2, c.w - 8, c.h / 2 - 4};
        if (countPixels(s, top, isTitle) == 0 || countPixels(s, lower, notBackground) < 1000) {
            std::fprintf(stderr, "check: grid panel %zu (%s) not drawn\n", i, eight.algorithm(i).name);
            return 1;
        }
    }

    // A whole race at 1920x1080: the winner's panel shows the gold badge.
    Offscreen big(1920, 1080);
    if (!big.ok()) { std::fprintf(stderr, "check: 1080p renderer failed: %s\n", SDL_GetError()); return 1; }
    Options raceOpts = o;
    raceOpts.race = defaultRace();
    const Layout race = layoutFor(View::Race, raceOpts);
    Lineup racers(race.algos, values);
    while (!racers.allFinished()) racers.advance(24);
    drawLineup(big, racers, race, {});
    const std::vector<SDL_Rect> raceCells = gridCells(1920, 1080, race.cols, race.rows);
    for (std::size_t i = 0; i < racers.size(); ++i) {
        const int gold = countPixels(big.surface(), raceCells[i],
                                     [](SDL_Color c) { return sameColor(c, kGoldColor); });
        if ((racers.place(i) == 1) != (gold > 0)) {
            std::fprintf(stderr, "check: race badge wrong in %s's panel\n", racers.algorithm(i).name);
            return 1;
        }
    }
    std::puts("Sortarium check OK");
    return 0;
}

int runFrames(const Options& o) {
    std::error_code ec;
    std::filesystem::create_directories(o.framesDir, ec);
    if (ec) { std::fprintf(stderr, "cannot create %s: %s\n", o.framesDir.c_str(), ec.message().c_str()); return 1; }

    Offscreen off(o.width, o.height);
    if (!off.ok()) { std::fprintf(stderr, "offscreen renderer failed: %s\n", SDL_GetError()); return 1; }

    const Layout layout = layoutFor(o.view, o);
    Lineup lineup(layout.algos, makeShuffled(kBars, o.seed));

    // Frame 0 is the shuffled start; each later frame advances every unfinished
    // track by `speed` operations. Stops once all are sorted, after a hold.
    int written = 0;
    int held = 0;
    for (int f = 0; o.count == 0 || f < o.count; ++f) {
        std::vector<Marks> marks;
        if (f > 0) {
            if (lineup.allFinished() && held++ >= kHoldFrames) break;
            marks = lineup.advance(o.speed);
        }
        drawLineup(off, lineup, layout, marks);
        char name[32];
        std::snprintf(name, sizeof name, "frame_%05d.png", f);
        const std::string path = (std::filesystem::path(o.framesDir) / name).string();
        if (!savePng(off.surface(), path)) { std::fprintf(stderr, "failed to write %s\n", path.c_str()); return 1; }
        ++written;
    }

    std::printf("wrote %d frame(s) to %s\n", written, o.framesDir.c_str());
    for (std::size_t i = 0; i < lineup.size(); ++i) {
        const Track& t = lineup.track(i);
        std::printf("  %-16s %6ld compares %6ld swaps %6ld writes  %s\n", lineup.algorithm(i).name,
                    t.comparisons(), t.swaps(), t.writes(),
                    t.finished() ? ("done, place " + std::to_string(lineup.place(i))).c_str()
                                 : "not finished");
    }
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
    const int rc = o.check ? runCheck(o) : runFrames(o);
    SDL_Quit();
    return rc;
}
