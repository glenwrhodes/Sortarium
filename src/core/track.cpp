#include "core/track.h"

#include <utility>

namespace sortarium {

Track::Track(std::vector<int> initial, Trace ops)
    : values_(std::move(initial)), ops_(std::move(ops)) {
    for (const Op& op : ops_) {
        if (!isMarker(op.kind)) ++opsTotal_;
    }
}

bool Track::step() {
    if (finished()) return false;
    const Op& op = ops_[pos_++];
    switch (op.kind) {
    case OpKind::Compare:
        ++comparisons_;
        break;
    case OpKind::Swap:
        ++swaps_;
        std::swap(values_[op.a], values_[op.b]);
        if (pivot_ == op.a)      pivot_ = op.b;
        else if (pivot_ == op.b) pivot_ = op.a;
        break;
    case OpKind::Write:
        ++writes_;
        values_[op.a] = op.b;
        break;
    case OpKind::Pivot:
        pivot_ = op.a;
        break;
    case OpKind::Gap:
        gap_ = op.a;
        break;
    }
    return true;
}

Marks Track::advance(int n) {
    Marks m;
    auto nextIsMarker = [&] { return !finished() && isMarker(ops_[pos_].kind); };
    while (!finished() && (m.applied < n || nextIsMarker())) {
        const Op& op = ops_[pos_];
        switch (op.kind) {
        case OpKind::Compare: m.compareA = op.a; m.compareB = op.b; break;
        case OpKind::Swap:    m.swapA = op.a;    m.swapB = op.b;    break;
        case OpKind::Write:   m.written.push_back(op.a);            break;
        case OpKind::Pivot:
        case OpKind::Gap:     break;
        }
        if (!isMarker(op.kind)) ++m.applied;
        step();
    }
    return m;
}

} // namespace sortarium
