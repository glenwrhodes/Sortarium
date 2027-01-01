#pragma once
#include <vector>

namespace sortarium {

enum class OpKind {
    Compare, // compared the values at positions a and b
    Swap,    // swapped positions a and b
    Write,   // wrote value b into position a (e.g. from merge sort's spare array)
    // Markers: display state only. Not counted, and free: they don't use up a
    // frame's operations, so they never slow an algorithm down in a race.
    Pivot,   // position a holds the current pivot (-1 clears it)
    Gap,     // shell sort's current gap is a (0 clears it)
};

inline bool isMarker(OpKind k) { return k == OpKind::Pivot || k == OpKind::Gap; }

// One recorded step of a sort.
struct Op {
    OpKind kind;
    int a;
    int b;
};

using Trace = std::vector<Op>;

} // namespace sortarium
