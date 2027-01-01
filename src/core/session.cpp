#include "core/session.h"

#include "core/shuffle.h"

namespace sortarium {

const char* viewName(View v) {
    switch (v) {
    case View::Single: return "Single";
    case View::All:    return "All Eight";
    case View::Race:   return "Race";
    }
    return "";
}

std::vector<const Algorithm*> defaultRace() {
    return {findAlgorithm("bubble"), findAlgorithm("insertion"), findAlgorithm("merge"),
            findAlgorithm("quick")};
}

Layout layoutFor(View view, const Algorithm* single, const std::vector<const Algorithm*>& race) {
    Layout l;
    switch (view) {
    case View::All:
        for (const Algorithm& a : algorithms()) l.algos.push_back(&a);
        l.cols = 4;
        l.rows = 2;
        l.progress = true;
        break;
    case View::Race:
        l.algos = race;
        l.cols = 2;
        l.rows = 2;
        l.progress = true;
        l.places = true;
        break;
    case View::Single:
        l.algos = {single ? single : &algorithms().front()};
        break;
    }
    return l;
}

const std::vector<int>& speedSteps() {
    static const std::vector<int> steps = {1, 2, 4, 8, 16, 24, 48, 96, 192};
    return steps;
}

Session::Session(const SessionConfig& c)
    : view_(c.view),
      single_(c.single ? c.single : &algorithms().front()),
      race_(c.race),
      seed_(c.seed),
      speed_(c.speed),
      bars_(c.bars),
      layout_(layoutFor(view_, single_, race_)),
      lineup_(layout_.algos, makeShuffled(bars_, seed_)) {}

void Session::rebuild() {
    layout_ = layoutFor(view_, single_, race_);
    lineup_ = Lineup(layout_.algos, makeShuffled(bars_, seed_));
    stepMarks_.clear();
}

void Session::apply(const Command& c) {
    switch (c.action) {
    case Action::NextView:
        view_ = view_ == View::Single ? View::All : view_ == View::All ? View::Race : View::Single;
        rebuild();
        break;
    case Action::SelectAlgorithm:
        if (c.index < 0 || c.index >= static_cast<int>(algorithms().size())) break;
        single_ = &algorithms()[c.index];
        view_ = View::Single;
        rebuild();
        break;
    case Action::TogglePause:
        paused_ = !paused_;
        break;
    case Action::Step:
        // One operation, only while paused (while running it would be lost in the flow).
        if (paused_) stepMarks_ = lineup_.advance(1);
        break;
    case Action::Faster:
        for (int s : speedSteps()) {
            if (s > speed_) { speed_ = s; break; }
        }
        break;
    case Action::Slower:
        for (auto it = speedSteps().rbegin(); it != speedSteps().rend(); ++it) {
            if (*it < speed_) { speed_ = *it; break; }
        }
        break;
    case Action::Reshuffle:
        ++seed_; // a new shuffle, still reproducible from the starting seed
        rebuild();
        break;
    case Action::Quit:
        quit_ = true;
        break;
    }
}

std::vector<Marks> Session::tick() {
    if (paused_) {
        std::vector<Marks> m = std::move(stepMarks_);
        stepMarks_.clear();
        return m;
    }
    return lineup_.advance(speed_);
}

} // namespace sortarium
