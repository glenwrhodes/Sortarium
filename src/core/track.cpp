#include "core/track.h"

#include <utility>

namespace sortarium {

Track::Track(std::vector<int> initial, Trace ops)
    : values_(std::move(initial)), ops_(std::move(ops)) {}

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
        break;
    }
    return true;
}

Marks Track::advance(int n) {
    Marks m;
    while (m.applied < n && !finished()) {
        const Op& op = ops_[pos_];
        if (op.kind == OpKind::Compare) { m.compareA = op.a; m.compareB = op.b; }
        else                            { m.swapA = op.a;    m.swapB = op.b; }
        step();
        ++m.applied;
    }
    return m;
}

} // namespace sortarium
