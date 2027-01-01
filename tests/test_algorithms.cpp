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
    CHECK(algorithms().size() == 8);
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

TEST_CASE("quick sort: exact counts on a small sorted list") {
    // [1..7]: pivot 4 splits into [1,2,3] and [5,6,7], each split by its middle.
    // A partition of m bars does m-1 compares: 6 + 2 + 2. Each partition parks
    // the pivot (1 swap) and drops it back in place (1 swap), no other moves.
    const Track t = playedBack(recordQuick, ascending(7));
    CHECK(t.comparisons() == 10);
    CHECK(t.swaps() == 6);
    CHECK(t.writes() == 0);
}

TEST_CASE("quick sort: middle pivot stays fast on sorted and reversed input") {
    for (const auto& input : {ascending(100), reversed(100), makeShuffled(100, 42)}) {
        const Track t = playedBack(recordQuick, input);
        CHECK(t.comparisons() < 1000); // quadratic would be 4950
    }
}

TEST_CASE("quick sort: marks each pivot and clears the marker at the end") {
    const std::vector<int> input = makeShuffled(100, 42);
    const Trace trace = recordQuick(input);
    const long pivots = std::count_if(trace.begin(), trace.end(),
                                      [](const Op& op) { return op.kind == OpKind::Pivot; });
    CHECK(pivots > 10);
    REQUIRE_FALSE(trace.empty());
    CHECK(trace.back().kind == OpKind::Pivot);
    CHECK(trace.back().a == -1);

    // The marker always sits on the pivot's value while it is being partitioned.
    Track t(input, trace);
    int pivotValue = -1;
    for (const Op& op : trace) {
        t.step();
        if (op.kind == OpKind::Pivot && op.a >= 0) pivotValue = t.values()[op.a];
        if (t.pivot() >= 0) CHECK(t.values()[t.pivot()] == pivotValue);
    }
    CHECK(t.pivot() == -1);
}

TEST_CASE("heap sort: builds a max-heap first, then extracts to the right") {
    const int n = 100;
    const std::vector<int> input = makeShuffled(n, 42);
    const Trace trace = recordHeap(input);

    // Replay up to the first extraction, swap(0, n-1): the array must be a max-heap.
    Track t(input, trace);
    std::size_t firstExtract = 0;
    while (!(trace[firstExtract].kind == OpKind::Swap && trace[firstExtract].a == 0 &&
             trace[firstExtract].b == n - 1)) {
        ++firstExtract;
    }
    t.advance(static_cast<int>(firstExtract));
    const auto& heap = t.values();
    CHECK(heap[0] == n);
    for (int i = 1; i < n; ++i) CHECK(heap[(i - 1) / 2] >= heap[i]);

    // After the first extraction the largest value sits at the far right.
    t.step();
    CHECK(t.values()[n - 1] == n);
}

TEST_CASE("heap sort: counts") {
    const Track two = playedBack(recordHeap, ascending(2));
    CHECK(two.comparisons() == 1); // heapify: 2 > 1, swap; extract: swap
    CHECK(two.swaps() == 2);
    for (const auto& input : {ascending(100), reversed(100), makeShuffled(100, 42)}) {
        const Track t = playedBack(recordHeap, input);
        CHECK(t.comparisons() <= 1400); // about 2 n log2 n
        CHECK(t.writes() == 0);
    }
}

TEST_CASE("cocktail shaker: reversed n(n-1)/2, sorted n-1, same swaps as bubble") {
    for (int n : {2, 3, 4, 10, 100}) {
        CAPTURE(n);
        const Track t = playedBack(recordCocktail, reversed(n));
        CHECK(t.comparisons() == triangle(n));
        CHECK(t.swaps() == triangle(n));
    }
    const Track sorted = playedBack(recordCocktail, ascending(6));
    CHECK(sorted.comparisons() == 5);
    CHECK(sorted.swaps() == 0);

    // Adjacent-swap sorts all make exactly one swap per out-of-order pair.
    const auto input = makeShuffled(100, 42);
    const Track cocktail = playedBack(recordCocktail, input);
    CHECK(cocktail.swaps() == playedBack(recordBubble, input).swaps());
    CHECK(cocktail.comparisons() < playedBack(recordBubble, input).comparisons());
}

TEST_CASE("cocktail shaker: both ends are final after each round trip") {
    // After one forward and one backward pass, the largest sits at the right
    // and the smallest at the left.
    const int n = 100;
    const auto input = makeShuffled(n, 42);
    const Trace trace = recordCocktail(input);
    Track t(input, trace);
    const int forward = 2 * (n - 1);   // n-1 compares, up to n-1 swaps
    while (!t.finished() && t.values()[n - 1] != n) t.step();
    CHECK(static_cast<int>(t.position()) <= forward);
    while (!t.finished() && t.values()[0] != 1) t.step();
    CHECK(t.values()[n - 1] == n); // the right end stays put
}

TEST_CASE("shell sort: gaps, gap markers, and each pass leaves the array gap-sorted") {
    CHECK(shellGaps(100) == std::vector<int>{57, 23, 10, 4, 1});
    CHECK(shellGaps(2) == std::vector<int>{1});
    CHECK(shellGaps(1).empty());

    const auto input = makeShuffled(100, 42);
    const Trace trace = recordShell(input);
    Track t(input, trace);
    std::vector<int> markers;
    int previousGap = 0;
    for (const Op& op : trace) {
        if (op.kind == OpKind::Gap) {
            markers.push_back(op.a);
            // The pass with the previous gap just finished: every gap-th run is sorted.
            if (previousGap > 0) {
                const auto& v = t.values();
                for (std::size_t i = previousGap; i < v.size(); ++i) CHECK(v[i - previousGap] <= v[i]);
            }
            previousGap = op.a;
        }
        t.step();
        if (op.kind == OpKind::Gap) CHECK(t.gap() == op.a);
    }
    CHECK(markers == std::vector<int>{57, 23, 10, 4, 1, 0});
    CHECK(t.gap() == 0);
}

TEST_CASE("shell sort: counts") {
    // On sorted input each gap-g pass compares every bar with the one g back, once.
    const Track sorted = playedBack(recordShell, ascending(100));
    CHECK(sorted.comparisons() == (100 - 57) + (100 - 23) + (100 - 10) + (100 - 4) + (100 - 1));
    CHECK(sorted.swaps() == 0);
    // Far fewer moves than insertion sort on the same shuffle.
    const auto input = makeShuffled(100, 42);
    CHECK(playedBack(recordShell, input).swaps() < playedBack(recordInsertion, input).swaps() / 3);
}

TEST_CASE("the swap-based sorts never write") {
    for (auto record : {recordBubble, recordCocktail, recordInsertion, recordSelection, recordShell,
                        recordQuick, recordHeap}) {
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
