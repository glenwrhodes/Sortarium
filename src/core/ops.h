#pragma once
#include <vector>

namespace sortarium {

enum class OpKind {
    Compare, // compared the values at positions a and b
    Swap,    // swapped positions a and b
    Write,   // wrote value b into position a (e.g. from merge sort's spare array)
    Pivot,   // marker only: position a holds the current pivot (-1 clears it).
             // Not counted, and free: it doesn't use up a frame's operations.
};

// One recorded step of a sort.
struct Op {
    OpKind kind;
    int a;
    int b;
};

using Trace = std::vector<Op>;

} // namespace sortarium
