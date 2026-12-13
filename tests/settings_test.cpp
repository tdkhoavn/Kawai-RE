#include <doctest/doctest.h>

#include <stdexcept>

#include "app/settings.h"

using namespace kawai;

TEST_CASE("settings are read from key = value lines") {
    Settings s;
    applySettings(parseKeyValues("\xEF\xBB\xBF# comment\r\n\r\nseed = 123\r\nmusic=false\n"
                                 "assets = C:/a b\nclearBeatsTimeUp = true\n"),
                  s);
    CHECK(s.seed == 123u);
    CHECK_FALSE(s.music);
    CHECK(s.sound);
    CHECK(s.assets == "C:/a b");
    CHECK(s.fixes.clearBeatsTimeUp);
    CHECK_FALSE(s.fixes.fullBonusInMessage);
}

TEST_CASE("mistakes in settings are reported") {
    Settings s;
    CHECK_THROWS_AS(parseKeyValues("no equals sign"), std::runtime_error);
    const KeyValues bad[] = {{{"sed", "1"}}, {{"seed", "16777216"}}, {{"seed", "-1"}}, {{"seed", ""}}, {{"sound", "yes"}}};
    for (const KeyValues& values : bad) CHECK_THROWS_AS(applySettings(values, s), std::runtime_error);
}

TEST_CASE("format fills in names and line breaks") {
    CHECK(format("{a}\\n{b}{a}", {{"a", 1}, {"b", 20}}) == "1\n201");
}
