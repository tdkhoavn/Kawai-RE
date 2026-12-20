#include <doctest/doctest.h>

#include <algorithm>
#include <cstdint>
#include <sstream>

#include "core/game.h"

using namespace kawai;

namespace {

constexpr int kFrame = 30;

// Remove one Pair, including the time its Link is shown.
void playPair(Game& game) {
    const auto move = game.board().findMove();
    REQUIRE(move);
    game.click(move->first);
    game.click(move->second);
    game.tick(0);
    REQUIRE(game.phase() == Phase::Linking);
    game.tick(Game::kLinkMs);
}

void clearStage(Game& game) {
    while (game.phase() == Phase::Playing) playPair(game);
}

bool contains(const std::vector<Sound>& sounds, Sound sound) {
    return std::find(sounds.begin(), sounds.end(), sound) != sounds.end();
}

std::pair<Point, Point> differentTiles(const Board& board) {
    const Point a{1, 1};
    for (int x = 2; x <= 16; ++x)
        if (board.at({x, 1})->kind != board.at(a)->kind) return {a, {x, 1}};
    FAIL("first row holds a single kind");
    return {a, a};
}

}  // namespace

TEST_CASE("a new game starts with a playable full Board") {
    VbRandom random;
    Game game(random);
    CHECK(game.phase() == Phase::Playing);
    CHECK(game.remainingTiles() == 144);
    CHECK(game.lives() == 10);
    CHECK(game.score() == 0);
    CHECK(game.remainingSeconds() == 600);
    CHECK(game.board().findMove());
    CHECK(game.faceColor() != 0);
}

TEST_CASE("a phone's game has fewer Tiles, lives and seconds") {
    VbRandom random;
    const Game game(random, 0, {}, kPhoneRules.classicSeconds, kPhoneRules);
    CHECK(game.remainingTiles() == 84);
    CHECK(game.lives() == 3);
    CHECK(game.remainingSeconds() == 360);
    CHECK(game.board().findMove());
}

TEST_CASE("the same seed gives the same game") {
    VbRandom a(1234), b(1234);
    Game first(a), second(b);
    for (int x = 1; x <= 16; ++x)
        CHECK(first.board().at({x, 5})->kind == second.board().at({x, 5})->kind);
}

TEST_CASE("a Pair is removed only after its Link was shown") {
    VbRandom random;
    Game game(random);
    const auto [a, b] = *game.board().findMove();
    game.click(a);
    CHECK(contains(game.takeSounds(), Sound::Select));
    game.click(b);
    CHECK(game.phase() == Phase::Playing);
    game.tick(kFrame);
    CHECK(game.phase() == Phase::Linking);
    CHECK(contains(game.takeSounds(), Sound::Match));
    CHECK(game.link().size() >= 2);

    game.deselect();  // ignored
    game.tick(Game::kLinkMs - 1);
    CHECK(game.board().at(a));
    game.tick(1);
    CHECK(game.phase() == Phase::Playing);
    CHECK_FALSE(game.board().at(a));
    CHECK_FALSE(game.board().at(b));
    CHECK(game.score() == 20);
    CHECK(game.remainingTiles() == 142);
    CHECK_FALSE(game.first());
}

TEST_CASE("a wrong pair costs nothing") {
    VbRandom random;
    Game game(random);
    const auto [a, b] = differentTiles(game.board());
    game.click(a);
    game.click(b);
    game.takeSounds();
    game.tick(kFrame);
    CHECK(contains(game.takeSounds(), Sound::Mismatch));
    CHECK(game.phase() == Phase::Playing);
    CHECK_FALSE(game.first());
    CHECK(game.score() == 0);
    CHECK(game.remainingTiles() == 144);
}

TEST_CASE("selection rules") {
    VbRandom random;
    Game game(random);
    game.click({0, 0});  // empty
    CHECK_FALSE(game.first());
    game.click({99, -1});  // outside
    CHECK_FALSE(game.first());
    game.deselect();
    CHECK(game.takeSounds().empty());
    game.click({3, 3});
    game.click({3, 3});
    CHECK(game.first() == Point{3, 3});
    CHECK_FALSE(game.second());
    game.deselect();
    CHECK_FALSE(game.first());
    CHECK(contains(game.takeSounds(), Sound::Deselect));
}

TEST_CASE("the time a Link is shown counts from the next tick") {
    VbRandom random;
    Game game(random);
    game.tick(900);
    playPair(game);
    CHECK(game.remainingSeconds() == 600);
    game.tick(0);
    CHECK(game.remainingSeconds() == 599);
}

TEST_CASE("time up ends the game and rewards lives") {
    VbRandom random;
    Game game(random);
    game.tick(599'999);
    CHECK(game.phase() == Phase::Playing);
    game.tick(1);
    CHECK(game.phase() == Phase::GameOver);
    CHECK(game.ending() == Ending::TimeUp);
    CHECK(game.bonus() == 500);
    CHECK(game.score() == 500);
    CHECK(game.status().score == 0);
}

TEST_CASE("clearing a Stage rewards time and starts the next one") {
    VbRandom random;
    Game game(random);
    game.tick(100'500);
    clearStage(game);
    REQUIRE(game.phase() == Phase::StageCleared);
    const int usedLives = 11 - game.lives();
    CHECK(usedLives >= 0);
    CHECK(game.score() == 72 * 20 + game.bonus());
    CHECK(game.bonus() < 500);
    CHECK(game.status().score == 72 * 20);  // not redrawn behind the message
    CHECK(game.status().lives == game.lives() - 1);
    const int color = game.faceColor();
    game.proceed();
    CHECK(game.phase() == Phase::Playing);
    CHECK(game.stage() == 1);
    CHECK(game.remainingTiles() == 144);
    CHECK(game.remainingSeconds() == 600);
    CHECK(game.faceColor() != color);
}

TEST_CASE("seven Stages can be played to the end") {
    for (const bool fixed : {false, true}) {
        CAPTURE(fixed);
        VbRandom random(444440);  // blind play usually runs out of lives; not here
        QuirkFixes fixes;
        fixes.fullBonusInMessage = fixed;
        Game game(random, 0, fixes);
        int bonuses = 0;
        while (game.phase() != Phase::GameOver) {
            clearStage(game);
            if (game.phase() != Phase::StageCleared) break;
            bonuses += game.bonus();
            game.proceed();
        }
        REQUIRE(game.ending() == Ending::AllCleared);
        const int livesBonus = game.lives() * 50;
        const int timeBonus = game.bonus() - (fixed ? livesBonus : 0);
        CHECK(timeBonus == game.remainingSeconds());
        CHECK(game.score() == 7 * 72 * 20 + bonuses + timeBonus + livesBonus);
    }
}

TEST_CASE("the time limit can be changed") {
    VbRandom random;
    Game game(random, 0, {}, 60);
    CHECK(game.remainingSeconds() == 60);
    game.tick(59'999);
    CHECK(game.phase() == Phase::Playing);
    CHECK(game.remainingSeconds() == 1);
    game.tick(1);
    CHECK(game.ending() == Ending::TimeUp);
}

TEST_CASE("every Stage starts with the changed time limit") {
    VbRandom random;
    Game game(random, 0, {}, 3600);
    game.tick(1'000'000);
    clearStage(game);
    REQUIRE(game.phase() == Phase::StageCleared);
    CHECK(game.bonus() > 600);  // one point per second, not scaled
    CHECK(game.score() == 72 * 20 + game.bonus());
    game.proceed();
    CHECK(game.remainingSeconds() == 3600);
}

TEST_CASE("without a time limit only Pairs and lives give points") {
    VbRandom random(444440);
    Game game(random, 0, {}, std::nullopt);
    for (int hour = 0; hour < 1000; ++hour) game.tick(3'600'000);
    CHECK(game.phase() == Phase::Playing);
    while (game.phase() != Phase::GameOver) {
        clearStage(game);
        if (game.phase() != Phase::StageCleared) break;
        CHECK(game.bonus() == 0);
        game.proceed();
    }
    REQUIRE(game.ending() == Ending::AllCleared);
    CHECK(game.bonus() == game.lives() * 50);
    CHECK(game.score() == 7 * 72 * 20 + game.bonus());
}

TEST_CASE("without a time limit the game can still be lost") {
    for (std::uint32_t seed = 0; seed < 200; ++seed) {
        VbRandom random(seed);
        Game game(random, 0, {}, std::nullopt);
        while (game.phase() != Phase::GameOver) {
            clearStage(game);
            game.proceed();
        }
        if (game.ending() == Ending::AllCleared) continue;
        CHECK(game.ending() == Ending::NoMoves);
        CHECK(game.lives() == 0);
        return;
    }
    FAIL("no seed lost");
}

TEST_CASE("Quirk 1: time up beats clearing the last Pair") {
    for (const bool fixed : {false, true}) {
        CAPTURE(fixed);
        VbRandom random;
        QuirkFixes fixes;
        fixes.clearBeatsTimeUp = fixed;
        Game game(random, 0, fixes);
        while (game.remainingTiles() > 2) playPair(game);
        const auto [a, b] = *game.board().findMove();
        game.click(a);
        game.click(b);
        game.tick(600'000);
        REQUIRE(game.phase() == Phase::Linking);
        game.tick(Game::kLinkMs);
        CHECK(game.phase() == (fixed ? Phase::StageCleared : Phase::GameOver));
    }
}

TEST_CASE("running out of moves costs a life and reshuffles") {
    // Try seeds until blind play gets stuck.
    for (std::uint32_t seed = 0; seed < 200; ++seed) {
        VbRandom random(seed);
        Game game(random);
        while (game.phase() == Phase::Playing && game.lives() == 10) {
            playPair(game);
            if (game.phase() == Phase::StageCleared) break;
        }
        if (game.lives() != 9) continue;
        CHECK(game.phase() == Phase::Playing);
        CHECK(contains(game.takeSounds(), Sound::NoMoves));
        CHECK(game.board().findMove());
        return;
    }
    FAIL("no seed got stuck");
}

// First Boards of two games of the Original, read from screenshots taken on
// Windows 7. docs/comparison.md tells how the seeds were found.
TEST_CASE("the Original deals the same Boards") {
    struct Observed {
        std::uint32_t seed;
        int previousFaceColor;
        int faceColor;
        const char* kinds;
    };
    const Observed games[] = {
        {3967232, 0, 3,
             "12 1 5 20 32 31 3 34 20 29 17 27 0 1 3 2 "
             "30 26 7 12 5 17 34 8 12 0 9 24 2 27 18 28 "
             "10 22 31 15 25 30 32 18 33 16 13 22 32 27 18 25 "
             "0 21 3 23 14 20 11 35 23 33 10 12 28 8 10 17 "
             "9 9 8 16 23 0 34 34 15 13 21 35 18 6 24 4 "
             "19 20 1 2 26 1 4 11 31 22 17 4 5 5 19 16 "
             "13 11 7 7 29 3 35 9 6 8 6 24 35 2 22 4 "
             "23 19 24 21 33 14 19 29 29 30 31 16 10 30 27 14 "
             "7 14 32 13 11 28 15 15 25 6 28 26 33 26 25 21 "},
        {13876224, 0, 2,
             "33 1 28 27 7 9 32 34 15 34 0 2 4 34 31 19 "
             "3 7 22 34 33 17 15 26 14 19 24 30 20 7 23 23 "
             "3 9 9 27 2 4 20 9 16 26 13 17 26 11 1 6 "
             "23 25 3 28 29 18 12 25 21 35 20 4 32 21 14 15 "
             "24 32 26 16 32 6 22 31 5 35 5 13 14 0 27 10 "
             "5 22 6 24 20 25 10 16 11 8 7 17 17 31 30 23 "
             "10 22 29 21 31 29 19 27 13 11 5 28 8 35 12 33 "
             "16 30 12 10 11 2 19 0 8 6 18 21 25 28 33 3 "
             "18 35 8 18 24 29 2 0 15 30 1 4 13 12 14 1 "},
        // The next game in the same run: Rnd goes on, and the colour is kept.
        {7045353, 5, 0,
             "8 31 1 28 32 7 19 11 25 32 16 26 19 28 10 33 "
             "26 9 16 35 34 20 31 10 5 26 34 2 9 35 19 34 "
             "9 22 21 1 22 29 8 15 20 23 6 11 17 11 8 2 "
             "27 14 33 17 19 13 7 32 24 24 21 26 21 25 27 32 "
             "30 15 24 35 27 31 12 2 14 5 22 3 25 30 18 13 "
             "16 4 6 20 17 2 22 29 23 12 7 9 5 17 28 10 "
             "29 8 0 29 4 27 25 15 13 34 1 13 18 4 1 7 "
             "35 11 0 12 0 18 15 6 28 30 10 33 12 6 14 5 "
             "4 23 30 23 21 20 0 31 16 24 18 33 3 3 3 14 "},
    };
    for (const Observed& observed : games) {
        CAPTURE(observed.seed);
        VbRandom random(observed.seed);
        const Game game(random, observed.previousFaceColor);
        CHECK(game.faceColor() == observed.faceColor);
        std::istringstream in(observed.kinds);
        for (int y = 1; y <= 9; ++y)
            for (int x = 1; x <= 16; ++x) {
                int kind = -1;
                in >> kind;
                CHECK(game.board().at({x, y})->kind == kind);
            }
    }
}
