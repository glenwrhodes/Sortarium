#include "doctest.h"

#include "core/keyscript.h"
#include "core/session.h"
#include "core/shuffle.h"

#include <string>

using namespace sortarium;

namespace {
Session makeSession(View view = View::Single) {
    SessionConfig c;
    c.view = view;
    return Session(c);
}
} // namespace

TEST_CASE("tab cycles Single, All Eight, Race and rebuilds the lineup") {
    Session s = makeSession();
    CHECK(s.view() == View::Single);
    CHECK(s.lineup().size() == 1);
    s.apply({Action::NextView});
    CHECK(s.view() == View::All);
    CHECK(s.lineup().size() == 8);
    CHECK(s.layout().cols == 4);
    s.apply({Action::NextView});
    CHECK(s.view() == View::Race);
    CHECK(s.lineup().size() == 4);
    CHECK(s.layout().places);
    s.apply({Action::NextView});
    CHECK(s.view() == View::Single);
    // Each switch starts the new view from the same shuffle.
    CHECK(s.lineup().track(0).values() == makeShuffled(100, 42));
}

TEST_CASE("number keys pick the single view's algorithm") {
    Session s = makeSession(View::Race);
    s.apply({Action::SelectAlgorithm, 2});
    CHECK(s.view() == View::Single);
    CHECK(std::string(s.lineup().algorithm(0).id) == "insertion");
    s.apply({Action::SelectAlgorithm, 99}); // out of range: ignored
    CHECK(std::string(s.lineup().algorithm(0).id) == "insertion");
}

TEST_CASE("pause stops the flow; step moves exactly one operation while paused") {
    Session s = makeSession();
    s.tick();
    CHECK(s.lineup().track(0).opsUsed() == 24);

    s.apply({Action::Step}); // running: ignored
    CHECK(s.lineup().track(0).opsUsed() == 24);

    s.apply({Action::TogglePause});
    CHECK(s.paused());
    CHECK(s.tick().empty());
    CHECK(s.lineup().track(0).opsUsed() == 24);

    s.apply({Action::Step});
    CHECK(s.lineup().track(0).opsUsed() == 25);
    const auto marks = s.tick(); // the step's marks show on the next frame
    REQUIRE(marks.size() == 1);
    CHECK(marks[0].applied == 1);
    CHECK(s.tick().empty()); // and only once

    s.apply({Action::TogglePause});
    s.tick();
    CHECK(s.lineup().track(0).opsUsed() == 49);
}

TEST_CASE("plus and minus move through the speed steps and stop at the ends") {
    Session s = makeSession();
    CHECK(s.speed() == 24);
    s.apply({Action::Faster});
    CHECK(s.speed() == 48);
    for (int i = 0; i < 10; ++i) s.apply({Action::Faster});
    CHECK(s.speed() == speedSteps().back());
    for (int i = 0; i < 20; ++i) s.apply({Action::Slower});
    CHECK(s.speed() == 1);

    SessionConfig c;
    c.speed = 10; // between steps: + and - go to the neighbours
    Session odd(c);
    odd.apply({Action::Faster});
    CHECK(odd.speed() == 16);
    Session odd2(c);
    odd2.apply({Action::Slower});
    CHECK(odd2.speed() == 8);
}

TEST_CASE("R reshuffles with the next seed and restarts") {
    Session s = makeSession(View::Race);
    s.tick();
    s.apply({Action::Reshuffle});
    CHECK(s.seed() == 43);
    for (std::size_t i = 0; i < s.lineup().size(); ++i) {
        CHECK(s.lineup().track(i).values() == makeShuffled(100, 43));
        CHECK(s.lineup().track(i).opsUsed() == 0);
    }
}

TEST_CASE("quit") {
    Session s = makeSession();
    CHECK_FALSE(s.quitRequested());
    s.apply({Action::Quit});
    CHECK(s.quitRequested());
}

TEST_CASE("key scripts parse frames and key names") {
    const KeyScript ks = parseKeyScript(
        "# switch views then leave\n"
        "\n"
        "30 tab\n"
        "30 TAB   # same frame is fine\n"
        "90 space\n"
        "95 Right\n"
        "100 +\n"
        "110 -\n"
        "120 r\n"
        "130 3\n"
        "200 quit\n");
    REQUIRE(ks.error.empty());
    REQUIRE(ks.presses.size() == 9);
    CHECK(ks.presses[0].frame == 30);
    CHECK(ks.presses[1].key == "tab");
    CHECK(ks.presses[3].key == "right");
    CHECK(ks.presses[4].key == "plus");
    CHECK(ks.presses[5].key == "minus");
    CHECK(ks.presses[7].key == "3");
    CHECK(ks.presses[8].key == "escape");
    CHECK(parseKeyScript("").presses.empty());
}

TEST_CASE("key script errors name the line") {
    CHECK(parseKeyScript("10 tab\n5 space\n").error == "line 2: frame 5 comes before frame 10");
    CHECK(parseKeyScript("10 jump\n").error == "line 1: unknown key 'jump'");
    CHECK(parseKeyScript("ten tab\n").error == "line 1: 'ten' is not a frame number");
    CHECK(parseKeyScript("10\n").error == "line 1: missing key after frame 10");
    CHECK(parseKeyScript("10 tab space\n").error == "line 1: one key per line, found 'space'");
    CHECK(parseKeyScript("-5 tab\n").error == "line 1: '-5' is not a frame number");
}
