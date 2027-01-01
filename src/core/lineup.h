#pragma once
#include <string>
#include <vector>

#include "core/algorithms.h"
#include "core/track.h"

namespace sortarium {

// Several algorithms sorting the same input side by side. Every unfinished
// track advances by the same number of operations per tick, so the one that
// needs the fewest operations finishes first.
class Lineup {
public:
    Lineup(const std::vector<const Algorithm*>& algos, const std::vector<int>& input);

    // Advances every unfinished track by up to n operations. Returns the marks
    // for each track (empty for tracks already finished).
    std::vector<Marks> advance(int n);

    std::size_t size() const { return tracks_.size(); }
    const Track& track(std::size_t i) const { return tracks_[i]; }
    const Algorithm& algorithm(std::size_t i) const { return *algos_[i]; }
    bool allFinished() const;

    // 1-based finishing place, or 0 while still sorting. Ranked by operations
    // used; tracks that needed the same number share a place.
    int place(std::size_t i) const;

    // Number of advance() calls so far.
    int ticks() const { return ticks_; }
    // The tick on which track i finished (0 if it started finished), or -1.
    int finishTick(std::size_t i) const { return finishTick_[i]; }

private:
    std::vector<const Algorithm*> algos_;
    std::vector<Track> tracks_;
    std::vector<int> finishTick_;
    int ticks_ = 0;
};

// 1 -> "1st", 2 -> "2nd", 11 -> "11th", 23 -> "23rd".
std::string ordinal(int n);

} // namespace sortarium
