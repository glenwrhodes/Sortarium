#pragma once
#include <cstdint>
#include <vector>

#include "core/algorithms.h"
#include "core/lineup.h"

namespace sortarium {

enum class View { Single, All, Race };
const char* viewName(View v);

// Which algorithms a view shows, in what grid, and with which extras.
struct Layout {
    std::vector<const Algorithm*> algos;
    int cols = 1, rows = 1;
    bool progress = false; // progress bar on each panel
    bool places = false;   // 1st/2nd/... badges as they finish
};

Layout layoutFor(View view, const Algorithm* single, const std::vector<const Algorithm*>& race);
std::vector<const Algorithm*> defaultRace(); // bubble, insertion, merge, quick

// What a key press asks for.
enum class Action { NextView, SelectAlgorithm, TogglePause, Step, Faster, Slower, Reshuffle, Quit };
struct Command {
    Action action;
    int index = 0; // SelectAlgorithm: position in algorithms()
};

// The speeds + and - move between, in operations per frame.
const std::vector<int>& speedSteps();

struct SessionConfig {
    View view = View::Single;
    const Algorithm* single = nullptr; // nullptr: the first algorithm
    std::vector<const Algorithm*> race = defaultRace();
    std::uint32_t seed = 42;
    int speed = 24;
    int bars = 100;
};

// The live state behind the window: which view, which algorithms, paused or
// running, how fast. Commands change it; tick() moves it on one frame.
class Session {
public:
    explicit Session(const SessionConfig& config);

    void apply(const Command& c);
    // One frame: advances by `speed` operations, or, while paused, returns the
    // marks of any single steps taken since the last tick.
    std::vector<Marks> tick();

    View view() const { return view_; }
    const Layout& layout() const { return layout_; }
    const Lineup& lineup() const { return lineup_; }
    bool paused() const { return paused_; }
    bool quitRequested() const { return quit_; }
    int speed() const { return speed_; }
    std::uint32_t seed() const { return seed_; }
    int bars() const { return bars_; }

private:
    void rebuild(); // fresh lineup for the current view and seed

    View view_;
    const Algorithm* single_;
    std::vector<const Algorithm*> race_;
    std::uint32_t seed_;
    int speed_;
    int bars_;
    bool paused_ = false;
    bool quit_ = false;
    Layout layout_;
    Lineup lineup_;
    std::vector<Marks> stepMarks_;
};

} // namespace sortarium
