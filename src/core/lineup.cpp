#include "core/lineup.h"

namespace sortarium {

Lineup::Lineup(const std::vector<const Algorithm*>& algos, const std::vector<int>& input)
    : algos_(algos) {
    tracks_.reserve(algos.size());
    for (const Algorithm* a : algos) tracks_.emplace_back(input, a->record(input));
}

std::vector<Marks> Lineup::advance(int n) {
    std::vector<Marks> marks(tracks_.size());
    for (std::size_t i = 0; i < tracks_.size(); ++i) {
        if (!tracks_[i].finished()) marks[i] = tracks_[i].advance(n);
    }
    return marks;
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
