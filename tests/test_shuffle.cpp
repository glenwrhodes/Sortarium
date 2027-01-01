#include "doctest.h"

#include "core/shuffle.h"

#include <algorithm>
#include <numeric>

using namespace sortarium;

TEST_CASE("makeShuffled is a permutation of 1..n, repeatable by seed") {
    const auto a = makeShuffled(100, 42);
    auto sorted = a;
    std::sort(sorted.begin(), sorted.end());
    std::vector<int> expected(100);
    std::iota(expected.begin(), expected.end(), 1);
    CHECK(sorted == expected);
    CHECK(a != expected);                  // actually shuffled
    CHECK(makeShuffled(100, 42) == a);     // same seed, same order
    CHECK(makeShuffled(100, 7) != a);      // different seed, different order
    CHECK(makeShuffled(0, 1).empty());
    CHECK(makeShuffled(1, 1) == std::vector<int>{1});
}
