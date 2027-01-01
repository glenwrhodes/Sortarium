#include "doctest.h"

#include "core/algorithms.h"
#include "core/shuffle.h"
#include "core/track.h"

#include <algorithm>
#include <numeric>

using namespace sortarium;

namespace {

// Replays the recorded trace from the original input, independently of the recorder.
Track playedBack(const std::vector<int>& input) {
    Track t(input, recordBubble(input));
    while (t.step()) {}
    return t;
}

std::vector<int> reversed(int n) {
    std::vector<int> v(n);
    std::iota(v.rbegin(), v.rend(), 1);
    return v;
}

} // namespace

TEST_CASE("bubble sort playback ends sorted for all kinds of input") {
    const std::vector<std::vector<int>> inputs = {
        makeShuffled(100, 42), makeShuffled(37, 9), reversed(50),
        {1, 2, 3, 4, 5}, {7, 7, 7, 7}, {3, 1, 3, 2, 1}, {1}, {},
    };
    for (const auto& input : inputs) {
        auto expected = input;
        std::sort(expected.begin(), expected.end());
        const Track t = playedBack(input);
        CHECK(t.finished());
        CHECK(t.values() == expected);
    }
}

TEST_CASE("bubble sort on a reversed list does n(n-1)/2 compares and swaps") {
    for (int n : {2, 10, 100}) {
        const Track t = playedBack(reversed(n));
        CHECK(t.comparisons() == static_cast<long>(n) * (n - 1) / 2);
        CHECK(t.swaps() == static_cast<long>(n) * (n - 1) / 2);
    }
}

TEST_CASE("bubble sort on a sorted list stops after one pass") {
    const Track t = playedBack({1, 2, 3, 4, 5, 6});
    CHECK(t.comparisons() == 5);
    CHECK(t.swaps() == 0);
}
