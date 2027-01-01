#include "doctest.h"

#include "core/track.h"

using namespace sortarium;

namespace {
// Compare(0,1), Swap(0,1), Compare(1,2) on {2,1,3}.
Track sample() {
    return Track({2, 1, 3}, {{OpKind::Compare, 0, 1}, {OpKind::Swap, 0, 1}, {OpKind::Compare, 1, 2}});
}
} // namespace

TEST_CASE("track applies one operation per step and counts them") {
    Track t = sample();
    CHECK(t.totalOps() == 3);
    CHECK(t.step()); // compare: array unchanged
    CHECK(t.values() == std::vector<int>{2, 1, 3});
    CHECK(t.comparisons() == 1);
    CHECK(t.step()); // swap
    CHECK(t.values() == std::vector<int>{1, 2, 3});
    CHECK(t.swaps() == 1);
    CHECK(t.step());
    CHECK(t.finished());
    CHECK_FALSE(t.step()); // finished: nothing more happens
    CHECK(t.position() == 3);
    CHECK(t.comparisons() == 2);
}

TEST_CASE("advance reports the latest compare and swap it applied") {
    Track t = sample();
    Marks m = t.advance(2);
    CHECK(m.applied == 2);
    CHECK(m.compareA == 0);
    CHECK(m.compareB == 1);
    CHECK(m.swapped());
    CHECK(m.swapA == 0);

    m = t.advance(10); // only one left
    CHECK(m.applied == 1);
    CHECK(m.compareA == 1);
    CHECK(m.compareB == 2);
    CHECK_FALSE(m.swapped());

    m = t.advance(5); // finished: no marks
    CHECK(m.applied == 0);
    CHECK_FALSE(m.compared());
}

TEST_CASE("a write puts its value in place, is counted, and is marked") {
    Track t({5, 6, 7}, {{OpKind::Write, 0, 9}, {OpKind::Compare, 1, 2}, {OpKind::Write, 2, 1}});
    const Marks m = t.advance(3);
    CHECK(t.values() == std::vector<int>{9, 6, 1});
    CHECK(t.writes() == 2);
    CHECK(t.swaps() == 0);
    CHECK(t.comparisons() == 1);
    CHECK(m.written == std::vector<int>{0, 2});
    CHECK_FALSE(m.swapped());
}

TEST_CASE("the pivot marker follows its bar, is not counted, and is free") {
    Track t({3, 1, 2}, {{OpKind::Pivot, 0, 0},
                        {OpKind::Swap, 0, 2},    // pivot bar moves to 2
                        {OpKind::Compare, 1, 2},
                        {OpKind::Pivot, -1, 0}}); // cleared
    CHECK(t.pivot() == -1);

    // One counted op per batch; the leading marker is free.
    Marks m = t.advance(1);
    CHECK(m.applied == 1);
    CHECK(m.swapped());
    CHECK(t.pivot() == 2);
    CHECK(t.values()[t.pivot()] == 3);

    // The trailing marker is applied with the last counted op, finishing the track.
    m = t.advance(1);
    CHECK(m.applied == 1);
    CHECK(t.finished());
    CHECK(t.pivot() == -1);
    CHECK(t.comparisons() == 1);
    CHECK(t.swaps() == 1);
    CHECK(t.writes() == 0);
}

TEST_CASE("the gap marker sets the gap and is free") {
    Track t({2, 1}, {{OpKind::Gap, 1, 0}, {OpKind::Compare, 0, 1}, {OpKind::Swap, 0, 1}, {OpKind::Gap, 0, 0}});
    Marks m = t.advance(1);
    CHECK(m.applied == 1);
    CHECK(t.gap() == 1);
    CHECK(t.comparisons() == 1);
    m = t.advance(1);
    CHECK(t.finished());
    CHECK(t.gap() == 0);
}

TEST_CASE("progress counts only real operations") {
    Track t({2, 1}, {{OpKind::Pivot, 1, 0}, {OpKind::Compare, 0, 1}, {OpKind::Swap, 0, 1},
                     {OpKind::Compare, 0, 1}, {OpKind::Pivot, -1, 0}});
    CHECK(t.opsTotal() == 3);
    CHECK(t.progress() == doctest::Approx(0.0));
    t.advance(1);
    CHECK(t.progress() == doctest::Approx(1.0 / 3));
    t.advance(5);
    CHECK(t.progress() == doctest::Approx(1.0));
    CHECK(Track({1}, {}).progress() == doctest::Approx(1.0));
}

TEST_CASE("an empty trace is finished from the start") {
    Track t({1, 2}, {});
    CHECK(t.finished());
    CHECK(t.advance(3).applied == 0);
}
