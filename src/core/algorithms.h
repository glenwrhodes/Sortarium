#pragma once
#include <string>
#include <vector>

#include "core/ops.h"

namespace sortarium {

// Each recorder sorts a private copy of `values` and returns every operation
// it performed, in order. Replaying the trace on `values` sorts it.
Trace recordBubble(std::vector<int> values);
Trace recordCocktail(std::vector<int> values); // bubble passes in both directions
Trace recordShell(std::vector<int> values);    // gapped insertion sort; marks each gap
std::vector<int> shellGaps(int n);             // the gaps shell sort uses, largest first
Trace recordInsertion(std::vector<int> values);
Trace recordSelection(std::vector<int> values);
Trace recordMerge(std::vector<int> values); // bottom-up; uses Write, never Swap
Trace recordQuick(std::vector<int> values); // Lomuto, middle pivot; marks each pivot
Trace recordHeap(std::vector<int> values);  // max-heap, then extract to the right

struct Algorithm {
    const char* id;   // command-line name, e.g. "bubble"
    const char* name; // display name, e.g. "Bubble sort"
    Trace (*record)(std::vector<int> values);
};

// All algorithms, in display order.
const std::vector<Algorithm>& algorithms();
// The algorithm with this id, or nullptr.
const Algorithm* findAlgorithm(const std::string& id);

} // namespace sortarium
