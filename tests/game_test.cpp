#include <doctest/doctest.h>

#include <algorithm>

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
