#pragma once
#include <vector>

namespace sortarium {

enum class OpKind { Compare, Swap };

// One recorded step of a sort, referring to array positions a and b.
struct Op {
    OpKind kind;
    int a;
    int b;
};

using Trace = std::vector<Op>;

} // namespace sortarium
