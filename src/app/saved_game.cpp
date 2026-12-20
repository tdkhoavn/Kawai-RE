#include "app/saved_game.h"

#include <sstream>
#include <stdexcept>
#include <vector>

#include "app/settings.h"

namespace kawai {

namespace {

constexpr int kVersion = 1;

std::vector<int> numbers(const KeyValues& values, const std::string& key, std::size_t count) {
    const auto it = values.find(key);
    std::vector<int> result;
    if (it != values.end()) {
        std::istringstream in(it->second);
        for (int number; in >> number;) result.push_back(number);
        if (!in.eof()) result.clear();
    }
    if (result.size() != count) throw std::runtime_error("saved game: bad " + key);
    return result;
}

}  // namespace

std::string formatSavedGame(const SavedGame& saved) {
    const Game::State& g = saved.game;
    std::ostringstream out;
    out << "version = " << kVersion << '\n'
        << "mode = " << modeName(saved.mode.mode) << '\n'
        << "minutes = " << saved.mode.minutes << '\n'
        << "random = " << saved.random.state() << '\n'
        << "phase = " << static_cast<int>(g.phase) << ' ' << (g.ending ? static_cast<int>(*g.ending) : -1) << '\n'
        << "game = " << g.stage << ' ' << g.score << ' ' << g.lives << ' ' << g.elapsedMs << ' ' << g.faceColor << ' '
        << g.bonus << '\n'
        << "before = " << g.beforeMessage.score << ' ' << g.beforeMessage.lives << '\n'
        << "board =";
    for (const int sprite : g.sprites) out << ' ' << sprite;
    out << '\n';
    return out.str();
}

SavedGame parseSavedGame(const std::string& text, BoardSize size) {
    const KeyValues values = parseKeyValues(text);
    if (numbers(values, "version", 1)[0] != kVersion) throw std::runtime_error("saved game: unknown version");
    const auto mode = values.find("mode");
    if (mode == values.end()) throw std::runtime_error("saved game: no mode");
    Settings settings;
    applySettings({*mode, {"minutes", std::to_string(numbers(values, "minutes", 1)[0])}}, settings);

    SavedGame saved;
    saved.mode = settings.mode;
    saved.random = VbRandom(static_cast<std::uint32_t>(numbers(values, "random", 1)[0]));
    const auto phase = numbers(values, "phase", 2);
    if (phase[0] < 0 || phase[0] > static_cast<int>(Phase::GameOver) || phase[1] < -1 ||
        phase[1] > static_cast<int>(Ending::TimeUp))
        throw std::runtime_error("saved game: bad phase");
    Game::State& g = saved.game;
    g.phase = static_cast<Phase>(phase[0]);
    if (phase[1] >= 0) g.ending = static_cast<Ending>(phase[1]);
    const auto game = numbers(values, "game", 6);
    g.stage = game[0];
    g.score = game[1];
    g.lives = game[2];
    g.elapsedMs = game[3];
    g.faceColor = game[4];
    g.bonus = game[5];
    const auto before = numbers(values, "before", 2);
    g.beforeMessage = {before[0], before[1]};
    g.sprites = numbers(values, "board", static_cast<std::size_t>(size.tileCount()));
    return saved;
}

}  // namespace kawai
