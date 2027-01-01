// Sortarium - sorting algorithm visualiser.
// (C) 2027 Tiny Moosh Games Inc.

#include <SDL.h>

#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <optional>
#include <sstream>
#include <string>
#include <vector>

#include "core/algorithms.h"
#include "core/keyscript.h"
#include "core/lineup.h"
#include "core/session.h"
#include "core/shuffle.h"
#include "core/track.h"
#include "render/offscreen.h"
#include "render/panel.h"
#include "render/png.h"

#if defined(_WIN32) && defined(SORTARIUM_GUI)
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#endif

using namespace sortarium;

namespace {

// Whether printed text goes anywhere. The windowed Windows build has no console
// of its own: it writes to a file or pipe it was given, or else attaches to the
// terminal that started it. Started from Explorer it has neither.
bool g_hasOutput = true;

void connectOutput() {
#if defined(_WIN32) && defined(SORTARIUM_GUI)
    const HANDLE out = GetStdHandle(STD_OUTPUT_HANDLE);
    const DWORD type = (out && out != INVALID_HANDLE_VALUE) ? GetFileType(out) : FILE_TYPE_UNKNOWN;
    if (type == FILE_TYPE_DISK || type == FILE_TYPE_PIPE) return; // the C runtime already writes there
    if (AttachConsole(ATTACH_PARENT_PROCESS)) {
        FILE* f = nullptr;
        freopen_s(&f, "CONOUT$", "w", stdout);
        freopen_s(&f, "CONOUT$", "w", stderr);
        std::puts(""); // the terminal's prompt is already printed; start on a fresh line
        return;
    }
    g_hasOutput = false;
#endif
}

constexpr int kBars = 100;
constexpr int kHoldFrames = 30; // frames of the finished result at the end
constexpr const char* kWindowTitle =
    "Sortarium  -  Tab view   1-8 algorithm   Space pause   Right step   +/- speed   R shuffle";

struct Options {
    bool check = false;
    bool help = false;
    std::string framesDir;
    std::string keysFile;
    int count = 0; // 0 = until sorted, plus the hold
    int speed = 24; // operations per frame
    std::uint32_t seed = 42;
    int width = 1280, height = 720;
    View view = View::Single;
    const Algorithm* algo = &algorithms().front();
    std::vector<const Algorithm*> race = defaultRace();
};

void printUsage() {
    std::string ids;
    for (const Algorithm& a : algorithms()) ids += (ids.empty() ? "" : ", ") + std::string(a.id);
    std::printf("Sortarium 0.1 - (C) 2027 Tiny Moosh Games Inc.\n"
                "usage:\n"
                "  sortarium [options]                   open the window and play live\n"
                "  sortarium --frames DIR [options]      render to DIR/frame_00000.png ... (no window)\n"
                "  sortarium --check                     start up, self-test, exit (no window)\n"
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
                "  --keys FILE              play timed key presses from FILE (lines of: FRAME KEY)\n"
                "keys: Tab view, 1-8 algorithm, Space pause, Right step (paused), +/- speed,\n"
                "      R reshuffle, Esc quit\n"
                "algorithms: %s\n",
                algorithms().front().id, ids.c_str());
}

bool parsePositive(const char* name, const char* v, int& out) {
    out = std::atoi(v);
    if (out < 1) { std::fprintf(stderr, "%s must be at least 1\n", name); return false; }
    return true;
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

bool parseArgs(int argc, char** argv, Options& o) {
    for (int i = 1; i < argc; ++i) {
        const std::string a = argv[i];
        auto next = [&](const char* name) -> const char* {
            if (i + 1 >= argc) { std::fprintf(stderr, "%s needs a value\n", name); return nullptr; }
            return argv[++i];
        };
        if (a == "--check") {
            o.check = true;
        } else if (a == "--help" || a == "-h") {
            o.help = true;
        } else if (a == "--frames") {
            const char* v = next("--frames"); if (!v) return false; o.framesDir = v;
        } else if (a == "--keys") {
            const char* v = next("--keys"); if (!v) return false; o.keysFile = v;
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

// ---------------------------------------------------------------- drawing --

void drawLineup(SDL_Renderer* renderer, int width, int height, const Lineup& lineup,
                const Layout& layout, const std::vector<Marks>& marks,
                const FooterStatus* status = nullptr) {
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
    drawFrame(renderer, width, height, panels, layout.cols, layout.rows, status);
}

// ------------------------------------------------------------------ check --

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

    const int w = 1280, h = 720;
    Offscreen off(w, h);
    if (!off.ok()) { std::fprintf(stderr, "check: offscreen renderer failed: %s\n", SDL_GetError()); return 1; }
    SDL_Surface* s = off.surface();
    auto isTitle = [](SDL_Color c) { return sameColor(c, kTitleColor); };
    auto isFooter = [](SDL_Color c) { return sameColor(c, kFooterColor); };
    auto notBackground = [](SDL_Color c) { return !sameColor(c, kBackground); };

    // Single view, half way through the first algorithm.
    const Layout single = layoutFor(View::Single, nullptr, {});
    Lineup one(single.algos, values);
    one.advance(static_cast<int>(one.track(0).totalOps() / 2));
    drawLineup(off.renderer(), w, h, one, single, {});
    if (!sameColor(pixelAt(s, 1, 1), kBackground)) { std::fprintf(stderr, "check: corner is not background\n"); return 1; }
    if (countPixels(s, {0, 0, w, 70}, isTitle) == 0) { std::fprintf(stderr, "check: no title or counters drawn\n"); return 1; }
    if (countPixels(s, {0, h - 40, w, 40}, isFooter) == 0) { std::fprintf(stderr, "check: no copyright footer drawn\n"); return 1; }
    if (countPixels(s, {0, h / 3, w, h / 3}, notBackground) < 10000) { std::fprintf(stderr, "check: bars missing\n"); return 1; }

    // All-eight view part way through: every grid cell has a title and bars.
    const Layout all = layoutFor(View::All, nullptr, {});
    Lineup eight(all.algos, values);
    drawLineup(off.renderer(), w, h, eight, all, eight.advance(500));
    const std::vector<SDL_Rect> cells = gridCells(w, h, all.cols, all.rows);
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
    const Layout race = layoutFor(View::Race, nullptr, defaultRace());
    Lineup racers(race.algos, values);
    while (!racers.allFinished()) racers.advance(24);
    drawLineup(big.renderer(), 1920, 1080, racers, race, {});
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

// -------------------------------------------------------- the frame loop --

// Where the loop's frames go: the window, or PNG files.
class Sink {
public:
    virtual ~Sink() = default;
    virtual SDL_Renderer* renderer() = 0;
    // Called after each frame is drawn. Returns false on failure.
    virtual bool finishFrame(int frame) = 0;
    // PNG output stops once everything is sorted; the window waits for the user.
    virtual bool stopsWhenDone() const = 0;
};

class PngSink : public Sink {
public:
    PngSink(int w, int h, std::string dir) : off_(w, h), dir_(std::move(dir)) {}
    bool ok() const { return off_.ok(); }
    SDL_Renderer* renderer() override { return off_.renderer(); }
    bool finishFrame(int frame) override {
        char name[32];
        std::snprintf(name, sizeof name, "frame_%05d.png", frame);
        const std::string path = (std::filesystem::path(dir_) / name).string();
        if (!savePng(off_.surface(), path)) { std::fprintf(stderr, "failed to write %s\n", path.c_str()); return false; }
        ++written_;
        return true;
    }
    bool stopsWhenDone() const override { return true; }
    int written() const { return written_; }

private:
    Offscreen off_;
    std::string dir_;
    int written_ = 0;
};

class WindowSink : public Sink {
public:
    WindowSink(int w, int h) {
        window_ = SDL_CreateWindow(kWindowTitle, SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, w, h,
                                   SDL_WINDOW_RESIZABLE);
        if (!window_) return;
        renderer_ = SDL_CreateRenderer(window_, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
        if (!renderer_) renderer_ = SDL_CreateRenderer(window_, -1, SDL_RENDERER_SOFTWARE);
        // Draw at the chosen size whatever the window's size; SDL scales it to fit.
        if (renderer_) SDL_RenderSetLogicalSize(renderer_, w, h);
        last_ = SDL_GetTicks64();
    }
    ~WindowSink() override {
        if (renderer_) SDL_DestroyRenderer(renderer_);
        if (window_) SDL_DestroyWindow(window_);
    }
    bool ok() const { return window_ && renderer_; }
    SDL_Renderer* renderer() override { return renderer_; }
    bool finishFrame(int) override {
        // About 60 frames a second, even without vsync.
        const Uint64 now = SDL_GetTicks64();
        if (now - last_ < 16) SDL_Delay(static_cast<Uint32>(16 - (now - last_)));
        last_ = SDL_GetTicks64();
        return true;
    }
    bool stopsWhenDone() const override { return false; }

private:
    SDL_Window* window_ = nullptr;
    SDL_Renderer* renderer_ = nullptr;
    Uint64 last_ = 0;
};

SDL_Keycode keycodeFor(const std::string& name) {
    if (name == "tab") return SDLK_TAB;
    if (name == "space") return SDLK_SPACE;
    if (name == "right") return SDLK_RIGHT;
    if (name == "plus") return SDLK_PLUS;
    if (name == "minus") return SDLK_MINUS;
    if (name == "r") return SDLK_r;
    if (name == "escape") return SDLK_ESCAPE;
    if (name.size() == 1 && name[0] >= '1' && name[0] <= '8') return SDLK_1 + (name[0] - '1');
    return SDLK_UNKNOWN;
}

// The one place keys turn into commands, for real and scripted presses alike.
std::optional<Command> commandFor(SDL_Keycode key) {
    switch (key) {
    case SDLK_TAB:    return Command{Action::NextView};
    case SDLK_SPACE:  return Command{Action::TogglePause};
    case SDLK_RIGHT:  return Command{Action::Step};
    case SDLK_PLUS: case SDLK_EQUALS: case SDLK_KP_PLUS:  return Command{Action::Faster};
    case SDLK_MINUS: case SDLK_KP_MINUS:                  return Command{Action::Slower};
    case SDLK_r:      return Command{Action::Reshuffle};
    case SDLK_ESCAPE: return Command{Action::Quit};
    default: break;
    }
    if (key >= SDLK_1 && key <= SDLK_8) return Command{Action::SelectAlgorithm, static_cast<int>(key - SDLK_1)};
    if (key >= SDLK_KP_1 && key <= SDLK_KP_8) return Command{Action::SelectAlgorithm, static_cast<int>(key - SDLK_KP_1)};
    return std::nullopt;
}

// A scripted press goes into SDL's event queue like a real one.
void pushKey(const std::string& name) {
    SDL_Event e{};
    e.type = SDL_KEYDOWN;
    e.key.state = SDL_PRESSED;
    e.key.keysym.sym = keycodeFor(name);
    e.key.keysym.scancode = SDL_GetScancodeFromKey(e.key.keysym.sym);
    SDL_PushEvent(&e);
}

// Draws frames until quit, the frame limit, or (for PNG output) everything is
// sorted and the script has nothing left to press.
int runLoop(const Options& o, Sink& sink, const KeyScript& script, bool showStatus, Session& session) {
    std::size_t nextKey = 0;
    int held = 0;
    for (int frame = 0; o.count == 0 || frame < o.count; ++frame) {
        while (nextKey < script.presses.size() && script.presses[nextKey].frame <= frame) {
            std::printf("frame %d: %s\n", frame, script.presses[nextKey].key.c_str());
            pushKey(script.presses[nextKey++].key);
        }
        SDL_Event e;
        while (SDL_PollEvent(&e)) {
            if (e.type == SDL_QUIT) session.apply({Action::Quit});
            else if (e.type == SDL_KEYDOWN) {
                if (const auto c = commandFor(e.key.keysym.sym)) session.apply(*c);
            }
        }
        if (session.quitRequested()) break;

        std::vector<Marks> marks;
        if (frame > 0) {
            // Nothing more will happen once all are sorted (or paused) and the
            // script is used up: hold the last picture briefly, then stop.
            const bool settled = session.lineup().allFinished() || session.paused();
            if (sink.stopsWhenDone() && settled && nextKey == script.presses.size()) {
                if (held++ >= kHoldFrames) break;
            } else {
                held = 0;
            }
            marks = session.tick();
        }
        const FooterStatus status{session.speed(), session.paused()};
        drawLineup(sink.renderer(), o.width, o.height, session.lineup(), session.layout(), marks,
                   showStatus ? &status : nullptr);
        if (!sink.finishFrame(frame)) return 1;
    }
    return 0;
}

SessionConfig configFrom(const Options& o) {
    SessionConfig c;
    c.view = o.view;
    c.single = o.algo;
    c.race = o.race;
    c.seed = o.seed;
    c.speed = o.speed;
    c.bars = kBars;
    return c;
}

int runFrames(const Options& o, const KeyScript& script) {
    std::error_code ec;
    std::filesystem::create_directories(o.framesDir, ec);
    if (ec) { std::fprintf(stderr, "cannot create %s: %s\n", o.framesDir.c_str(), ec.message().c_str()); return 1; }
    PngSink sink(o.width, o.height, o.framesDir);
    if (!sink.ok()) { std::fprintf(stderr, "offscreen renderer failed: %s\n", SDL_GetError()); return 1; }

    Session session(configFrom(o));
    const int rc = runLoop(o, sink, script, !o.keysFile.empty(), session);

    std::printf("wrote %d frame(s) to %s\n", sink.written(), o.framesDir.c_str());
    const Lineup& lineup = session.lineup();
    for (std::size_t i = 0; i < lineup.size(); ++i) {
        const Track& t = lineup.track(i);
        std::printf("  %-16s %6ld compares %6ld swaps %6ld writes  %s\n", lineup.algorithm(i).name,
                    t.comparisons(), t.swaps(), t.writes(),
                    t.finished() ? ("done, place " + std::to_string(lineup.place(i))).c_str()
                                 : "not finished");
    }
    return rc;
}

int runWindow(const Options& o, const KeyScript& script) {
    std::printf("video driver: %s\n", SDL_GetCurrentVideoDriver());
    WindowSink sink(o.width, o.height);
    if (!sink.ok()) {
        const std::string why = std::string("Cannot open the window: ") + SDL_GetError();
        std::fprintf(stderr, "%s\n", why.c_str());
        // Started from Explorer nobody sees stderr, so say it in a message box.
        if (!g_hasOutput) SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "Sortarium", why.c_str(), nullptr);
        return 1;
    }
    Session session(configFrom(o));
    return runLoop(o, sink, script, true, session);
}

bool loadScript(const std::string& path, KeyScript& out) {
    std::ifstream in(path);
    if (!in) { std::fprintf(stderr, "cannot read key script %s\n", path.c_str()); return false; }
    std::stringstream text;
    text << in.rdbuf();
    out = parseKeyScript(text.str());
    if (!out.error.empty()) { std::fprintf(stderr, "%s: %s\n", path.c_str(), out.error.c_str()); return false; }
    return true;
}

} // namespace

int main(int argc, char** argv) {
    connectOutput();
    Options o;
    if (!parseArgs(argc, argv, o)) { printUsage(); return 2; }
    if (o.help) { printUsage(); return 0; }
    KeyScript script;
    if (!o.keysFile.empty() && !loadScript(o.keysFile, script)) return 2;

    SDL_SetMainReady();
    int rc;
    if (o.check || !o.framesDir.empty()) {
        // Headless modes never initialise video, so no window is possible.
        // PNG output still uses SDL's event queue, which carries scripted keys.
        if (SDL_Init(o.check ? 0 : SDL_INIT_EVENTS) != 0) { std::fprintf(stderr, "SDL_Init failed: %s\n", SDL_GetError()); return 1; }
        rc = o.check ? runCheck(o) : runFrames(o, script);
    } else {
        if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_EVENTS) != 0) { std::fprintf(stderr, "SDL_Init failed: %s\n", SDL_GetError()); return 1; }
        rc = runWindow(o, script);
    }
    SDL_Quit();
    return rc;
}
