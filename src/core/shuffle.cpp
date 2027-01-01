#include "core/shuffle.h"

#include <numeric>
#include <random>
#include <utility>

namespace sortarium {

std::vector<int> makeShuffled(int n, std::uint32_t seed) {
    std::vector<int> values(n > 0 ? n : 0);
    std::iota(values.begin(), values.end(), 1);
    // Our own Fisher-Yates: std::shuffle's output differs between standard libraries.
    std::mt19937 rng(seed);
    for (int i = n - 1; i > 0; --i) {
        const int j = static_cast<int>(rng() % static_cast<std::uint32_t>(i + 1));
        std::swap(values[i], values[j]);
    }
    return values;
}

} // namespace sortarium
