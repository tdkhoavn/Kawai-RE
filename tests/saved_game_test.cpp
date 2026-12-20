#include <doctest/doctest.h>

#include <stdexcept>
#include <string>

#include "app/saved_game.h"
#include "app/settings.h"

using namespace kawai;

namespace {

void playPair(Game& game) {
    const auto move = game.board().findMove();
    REQUIRE(move);
    game.click(move->first);
    game.click(move->second);
    game.tick(0);
    game.tick(Game::kLinkMs);
}

bool same(const Game& a, const Game& b) {
    return a.state().sprites == b.state().sprites && a.phase() == b.phase() && a.ending() == b.ending() &&
           a.stage() == b.stage() && a.score() == b.score() && a.lives() == b.lives() && a.bonus() == b.bonus() &&
           a.remainingTiles() == b.remainingTiles() && a.remainingSeconds() == b.remainingSeconds() &&
           a.faceColor() == b.faceColor() && a.status().score == b.status().score;
}

std::string replaced(std::string text, const std::string& from, const std::string& to) {
    const auto at = text.find(from);
    REQUIRE(at != std::string::npos);
    return text.replace(at, from.size(), to);
}

}  // namespace

TEST_CASE("a Saved Game goes on exactly like the game it was made from") {
    Rules rules = kOriginalRules;
    std::uint32_t seed = 444440;  // this seed clears every Stage
    SUBCASE("on Windows") {}
    SUBCASE("on a phone") {
        rules = kPhoneRules;
        seed = 5;
    }
    VbRandom random(seed), otherRandom;
    const ModeChoice mode{Mode::CustomTime, 25};
    Game game(random, 0, {}, mode.timeLimitSeconds(rules), rules);
    for (int step = 0; game.phase() != Phase::GameOver; ++step) {
        CAPTURE(step);
        const SavedGame saved = parseSavedGame(formatSavedGame({mode, random, game.state()}), rules.board);
        CHECK(saved.mode.mode == Mode::CustomTime);
        CHECK(saved.mode.minutes == 25);
        otherRandom = saved.random;
        Game other(otherRandom, {}, saved.mode.timeLimitSeconds(rules), saved.game, rules.board);
        for (Game* g : {&game, &other}) g->tick(700);
        REQUIRE(same(game, other));
        for (Game* g : {&game, &other}) {
            if (g->phase() == Phase::Playing) playPair(*g);
            else g->proceed();
        }
        REQUIRE(same(game, other));
        REQUIRE(random.state() == otherRandom.state());
    }
    const SavedGame saved = parseSavedGame(formatSavedGame({mode, random, game.state()}), rules.board);
    CHECK(same(game, Game(otherRandom, {}, saved.mode.timeLimitSeconds(rules), saved.game, rules.board)));
}

TEST_CASE("a Pair that is being linked is still on the Board of the Saved Game") {
    VbRandom random(1);
    Game game(random);
    const auto move = game.board().findMove();
    game.click(move->first);
    game.click(move->second);
    game.tick(0);
    REQUIRE(game.phase() == Phase::Linking);
    const Game other(random, {}, kOriginalRules.classicSeconds, game.state());
    CHECK(other.phase() == Phase::Playing);
    CHECK(other.remainingTiles() == kOriginalRules.board.tileCount());
    CHECK_FALSE(other.first());
}

TEST_CASE("a damaged Saved Game is refused") {
    VbRandom random(1);
    const std::string good = formatSavedGame({{}, random, Game(random).state()});
    CHECK_NOTHROW(parseSavedGame(good, kOriginalRules.board));
    const std::string bad[] = {"", good.substr(0, good.size() / 2), replaced(good, "version = 1", "version = 2"),
                               replaced(good, "phase = 0", "phase = 9"), replaced(good, "mode = classic", "mode = x"),
                               replaced(good, "board = ", "board = x ")};
    for (const std::string& text : bad) CHECK_THROWS_AS(parseSavedGame(text, kOriginalRules.board), std::runtime_error);
}

TEST_CASE("a Saved Game from a Board of another size is refused") {
    VbRandom random(1);
    const Game::State state = Game(random).state();
    CHECK_THROWS_AS(parseSavedGame(formatSavedGame({{}, random, state}), kPhoneRules.board), std::runtime_error);
    CHECK_THROWS_AS(Game(random, {}, 360, state, kPhoneRules.board), std::runtime_error);
}

TEST_CASE("an impossible game is refused") {
    VbRandom random(1);
    const Game::State good = Game(random).state();
    const auto refused = [&](auto change) {
        Game::State state = good;
        change(state);
        CHECK_THROWS_AS(Game(random, {}, 600, state), std::runtime_error);
    };
    CHECK_NOTHROW(Game(random, {}, 600, good));
    refused([](Game::State& s) { s.stage = 7; });
    refused([](Game::State& s) { s.lives = -1; });
    refused([](Game::State& s) { s.faceColor = 6; });
    refused([](Game::State& s) { s.sprites[0] = 42; });
    refused([](Game::State& s) { s.sprites[0] = -1; });  // leaves a Tile without a partner
    refused([](Game::State& s) { s.sprites.assign(s.sprites.size(), -1); });
    refused([](Game::State& s) { s.phase = Phase::GameOver; });
    refused([](Game::State& s) { s.phase = Phase::StageCleared; });
}

TEST_CASE("the player's choices are remembered") {
    Settings s;
    applySettings(parseKeyValues(formatChoices({Mode::Untimed, 33}, false, true, "Trần = Khoa")), s);
    CHECK(s.mode.mode == Mode::Untimed);
    CHECK(s.mode.minutes == 33);
    CHECK_FALSE(s.sound);
    CHECK(s.music);
    CHECK(s.name == "Trần = Khoa");
}
