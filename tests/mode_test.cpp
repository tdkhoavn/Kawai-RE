#include <doctest/doctest.h>

#include "core/mode.h"

using namespace kawai;

TEST_CASE("Classic is the first choice and the only one for the Record") {
    ModeChoice choice;
    CHECK(choice.mode == Mode::Classic);
    CHECK(choice.timeLimitSeconds(kOriginalRules) == 600);
    CHECK(choice.timeLimitSeconds(kPhoneRules) == 360);
    CHECK(choice.entersRecord());
    choice.cycleMode(1);
    CHECK(choice.mode == Mode::CustomTime);
    CHECK(choice.timeLimitSeconds(kOriginalRules) == 600);
    CHECK_FALSE(choice.entersRecord());  // even with the time of Classic
    choice.cycleMode(1);
    CHECK(choice.mode == Mode::Untimed);
    CHECK_FALSE(choice.timeLimitSeconds(kOriginalRules));
    CHECK_FALSE(choice.entersRecord());
    choice.cycleMode(1);
    CHECK(choice.mode == Mode::Classic);
    choice.cycleMode(-1);
    CHECK(choice.mode == Mode::Untimed);
}

TEST_CASE("minutes stay in range and only change in Custom Time") {
    ModeChoice choice;
    choice.addMinutes(5);
    CHECK(choice.minutes == 10);
    choice.mode = Mode::CustomTime;
    choice.addMinutes(5);
    CHECK(choice.timeLimitSeconds(kOriginalRules) == 15 * 60);
    choice.addMinutes(100);
    CHECK(choice.minutes == 60);
    choice.addMinutes(-100);
    CHECK(choice.minutes == 1);
}
