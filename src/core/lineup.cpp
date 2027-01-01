#include "core/lineup.h"

namespace sortarium {

Lineup::Lineup(const std::vector<const Algorithm*>& algos, const std::vector<int>& input)
    : algos_(algos) {
    tracks_.reserve(algos.size());
    for (const Algorithm* a : algos) {
        tracks_.emplace_back(input, a->record(input));
        finishTick_.push_back(tracks_.back().finished() ? 0 : -1);
    }
}

std::vector<Marks> Lineup::advance(int n) {
    ++ticks_;
    std::vector<Marks> marks(tracks_.size());
    for (std::size_t i = 0; i < tracks_.size(); ++i) {
        if (tracks_[i].finished()) continue;
        marks[i] = tracks_[i].advance(n);
        if (tracks_[i].finished()) finishTick_[i] = ticks_;
    }
    return marks;
}

std::string ordinal(int n) {
    const int lastTwo = n % 100;
    const char* suffix = "th";
    if (lastTwo < 11 || lastTwo > 13) {
        switch (n % 10) {
        case 1: suffix = "st"; break;
        case 2: suffix = "nd"; break;
        case 3: suffix = "rd"; break;
        default: break;
        }
    }
    return std::to_string(n) + suffix;
}

bool Lineup::allFinished() const {
    for (const Track& t : tracks_) {
        if (!t.finished()) return false;
    }
    return true;
}

int Lineup::place(std::size_t i) const {
    if (!tracks_[i].finished()) return 0;
    // A track that finished on a later tick always used more operations, so
    // ranking by operations used matches the order they finished in.
    int ahead = 0;
    for (const Track& other : tracks_) {
        if (other.finished() && other.opsUsed() < tracks_[i].opsUsed()) ++ahead;
    }
    return ahead + 1;
}

} // namespace sortarium
