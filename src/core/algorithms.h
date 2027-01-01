#pragma once
#include <vector>

#include "core/ops.h"

namespace sortarium {

// Each recorder sorts a private copy of `values` and returns every operation
// it performed, in order. Replaying the trace on `values` sorts it.
Trace recordBubble(std::vector<int> values);

} // namespace sortarium
