#include "doctest.h"

#include "core/algorithms.h"
#include "core/shuffle.h"
#include "core/track.h"

#include <algorithm>
#include <numeric>

using namespace sortarium;

namespace {

// Replays the recorded trace from the original input, independently of the recorder.
Track playedBack(Trace (*record)(std::vector<int>), const std::vector<int>& input) {
    Track t(input, record(input));
    while (t.step()) {}
    return t;
}

std::vector<int> reversed(int n) {
    std::vector<int> v(n);
    std::iota(v.rbegin(), v.rend(), 1);
    return v;
}

std::vector<int> ascending(int n) {
    std::vector<int> v(n);
    std::iota(v.begin(), v.end(), 1);
    return v;
}

long triangle(int n) { return static_cast<long>(n) * (n - 1) / 2; }

} // namespace

TEST_CASE("every algorithm's playback ends sorted for all kinds of input") {
    const std::vector<std::vector<int>> inputs = {
        makeShuffled(100, 42), makeShuffled(37, 9), reversed(50), ascending(5),
        {7, 7, 7, 7}, {3, 1, 3, 2, 1}, {2, 1}, {1}, {},
    };
    for (const Algorithm& algo : algorithms()) {
        CAPTURE(algo.id);
        for (const auto& input : inputs) {
            auto expected = input;
            std::sort(expected.begin(), expected.end());
            const Track t = playedBack(algo.record, input);
            CHECK(t.finished());
            CHECK(t.values() == expected);
        }
    }
}

TEST_CASE("algorithm registry") {
    CHECK(algorithms().size() == 4);
    REQUIRE(findAlgorithm("insertion") != nullptr);
    CHECK(std::string(findAlgorithm("insertion")->name) == "Insertion sort");
    CHECK(findAlgorithm("bogo") == nullptr);
}

TEST_CASE("bubble sort: n(n-1)/2 compares and swaps reversed, one pass when sorted") {
    for (int n : {2, 10, 100}) {
        const Track t = playedBack(recordBubble, reversed(n));
        CHECK(t.comparisons() == triangle(n));
        CHECK(t.swaps() == triangle(n));
    }
    const Track sorted = playedBack(recordBubble, ascending(6));
    CHECK(sorted.comparisons() == 5);
    CHECK(sorted.swaps() == 0);
}

TEST_CASE("insertion sort: n(n-1)/2 compares and swaps reversed, n-1 compares when sorted") {
    for (int n : {2, 10, 100}) {
        const Track t = playedBack(recordInsertion, reversed(n));
        CHECK(t.comparisons() == triangle(n));
        CHECK(t.swaps() == triangle(n));
    }
    const Track sorted = playedBack(recordInsertion, ascending(6));
    CHECK(sorted.comparisons() == 5);
    CHECK(sorted.swaps() == 0);
}

TEST_CASE("merge sort: n/2 compares per level, writes but never swaps") {
    // For n = 2^L there are L levels of merging. Every merge of two runs of m:
    //  - reversed: each right value beats the whole left run -> m compares, 2m writes
    //  - sorted:   the left run drains first -> m compares, m writes (right stays put)
    for (int levels : {3, 6}) {
        const int n = 1 << levels;
        CAPTURE(n);
        const Track rev = playedBack(recordMerge, reversed(n));
        CHECK(rev.comparisons() == static_cast<long>(n / 2) * levels);
        CHECK(rev.writes() == static_cast<long>(n) * levels);
        CHECK(rev.swaps() == 0);
        const Track sorted = playedBack(recordMerge, ascending(n));
        CHECK(sorted.comparisons() == static_cast<long>(n / 2) * levels);
        CHECK(sorted.writes() == static_cast<long>(n / 2) * levels);
    }
    // Far fewer compares than the quadratic sorts on a real shuffle.
    const Track t = playedBack(recordMerge, makeShuffled(100, 42));
    CHECK(t.comparisons() < 100 * 7);
    CHECK(t.swaps() == 0);
}

TEST_CASE("the swap-based sorts never write") {
    for (auto record : {recordBubble, recordInsertion, recordSelection}) {
        CHECK(playedBack(record, makeShuffled(50, 3)).writes() == 0);
    }
}

TEST_CASE("selection sort: always n(n-1)/2 compares, at most n-1 swaps") {
    for (int n : {2, 10, 100}) {
        const Track rev = playedBack(recordSelection, reversed(n));
        CHECK(rev.comparisons() == triangle(n));
        CHECK(rev.swaps() == n / 2); // reversing pairs the ends up: one swap fixes two bars
        const Track sorted = playedBack(recordSelection, ascending(n));
        CHECK(sorted.comparisons() == triangle(n));
        CHECK(sorted.swaps() == 0);
        const Track shuffled = playedBack(recordSelection, makeShuffled(n, 5));
        CHECK(shuffled.comparisons() == triangle(n));
        CHECK(shuffled.swaps() <= n - 1);
    }
}
