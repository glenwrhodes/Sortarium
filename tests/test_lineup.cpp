#include "doctest.h"

#include "core/lineup.h"
#include "core/shuffle.h"

#include <algorithm>

using namespace sortarium;

namespace {
std::vector<const Algorithm*> allAlgorithms() {
    std::vector<const Algorithm*> v;
    for (const Algorithm& a : algorithms()) v.push_back(&a);
    return v;
}
} // namespace

TEST_CASE("every track starts from the same input and advances the same amount") {
    const auto input = makeShuffled(100, 42);
    Lineup lineup(allAlgorithms(), input);
    REQUIRE(lineup.size() == 8);
    for (std::size_t i = 0; i < lineup.size(); ++i) CHECK(lineup.track(i).values() == input);

    lineup.advance(50);
    for (std::size_t i = 0; i < lineup.size(); ++i) {
        CAPTURE(lineup.algorithm(i).id);
        CHECK(lineup.track(i).opsUsed() == 50);
        CHECK(lineup.place(i) == 0);
    }
}

TEST_CASE("finished tracks freeze and get empty marks") {
    const auto input = makeShuffled(100, 42);
    Lineup lineup({findAlgorithm("merge"), findAlgorithm("bubble")}, input);
    while (!lineup.track(0).finished()) lineup.advance(24);
    const long mergeOps = lineup.track(0).opsUsed();
    CHECK_FALSE(lineup.track(1).finished());

    const auto marks = lineup.advance(24);
    CHECK(lineup.track(0).opsUsed() == mergeOps); // counters frozen
    CHECK(marks[0].applied == 0);
    CHECK_FALSE(marks[0].compared());
    CHECK(marks[1].applied == 24);
}

TEST_CASE("places follow the number of operations each sort needed") {
    const auto input = makeShuffled(100, 42);
    Lineup lineup(allAlgorithms(), input);
    while (!lineup.allFinished()) lineup.advance(24);

    std::vector<long> ops;
    for (std::size_t i = 0; i < lineup.size(); ++i) {
        CHECK(std::is_sorted(lineup.track(i).values().begin(), lineup.track(i).values().end()));
        ops.push_back(lineup.track(i).opsUsed());
    }
    for (std::size_t i = 0; i < lineup.size(); ++i) {
        const long fewer = std::count_if(ops.begin(), ops.end(), [&](long o) { return o < ops[i]; });
        CHECK(lineup.place(i) == fewer + 1);
    }
    // The quadratic sorts finish behind all four fast ones.
    for (const char* slow : {"bubble", "cocktail", "insertion", "selection"}) {
        for (std::size_t i = 0; i < lineup.size(); ++i) {
            if (std::string(lineup.algorithm(i).id) == slow) CHECK(lineup.place(i) > 4);
        }
    }
}

TEST_CASE("the race lineup finishes in order, one tick each") {
    Lineup race({findAlgorithm("bubble"), findAlgorithm("insertion"), findAlgorithm("merge"),
                 findAlgorithm("quick")},
                makeShuffled(100, 42));
    CHECK(race.ticks() == 0);
    for (std::size_t i = 0; i < race.size(); ++i) CHECK(race.finishTick(i) == -1);
    while (!race.allFinished()) race.advance(24);

    // Quick, Merge, Insertion, Bubble.
    CHECK(race.place(3) == 1);
    CHECK(race.place(2) == 2);
    CHECK(race.place(1) == 3);
    CHECK(race.place(0) == 4);
    // Finishing ticks agree with places, and the last finisher ended the race.
    CHECK(race.finishTick(3) <= race.finishTick(2));
    CHECK(race.finishTick(2) <= race.finishTick(1));
    CHECK(race.finishTick(1) <= race.finishTick(0));
    CHECK(race.finishTick(0) == race.ticks());
    // Each finished on the tick that used its last operation.
    for (std::size_t i = 0; i < race.size(); ++i) {
        const long ops = race.track(i).opsTotal();
        CHECK(race.finishTick(i) == static_cast<int>((ops + 23) / 24));
    }
}

TEST_CASE("ordinal suffixes") {
    CHECK(ordinal(1) == "1st");
    CHECK(ordinal(2) == "2nd");
    CHECK(ordinal(3) == "3rd");
    CHECK(ordinal(4) == "4th");
    CHECK(ordinal(11) == "11th");
    CHECK(ordinal(12) == "12th");
    CHECK(ordinal(13) == "13th");
    CHECK(ordinal(21) == "21st");
    CHECK(ordinal(102) == "102nd");
    CHECK(ordinal(111) == "111th");
}

TEST_CASE("identical runs tie for a place") {
    const Algorithm* quick = findAlgorithm("quick");
    Lineup lineup({quick, quick, findAlgorithm("bubble")}, makeShuffled(30, 1));
    while (!lineup.allFinished()) lineup.advance(7);
    CHECK(lineup.place(0) == 1);
    CHECK(lineup.place(1) == 1);
    CHECK(lineup.place(2) == 3);
}
