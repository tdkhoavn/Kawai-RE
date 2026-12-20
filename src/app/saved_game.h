#pragma once

#include <string>

#include "core/game.h"
#include "core/mode.h"
#include "core/vb_random.h"

namespace kawai {

// The Saved Game as the text of a file. See docs/spec/ios.md
struct SavedGame {
    ModeChoice mode;
    VbRandom random;
    Game::State game;
};

std::string formatSavedGame(const SavedGame& saved);
// Throws std::runtime_error if the text is damaged, or the Board has another size. Whether the game itself
// makes sense is checked by the constructor of Game.
SavedGame parseSavedGame(const std::string& text, BoardSize size);

}  // namespace kawai
