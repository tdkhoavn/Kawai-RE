#pragma once

#include <cstdint>
#include <map>
#include <optional>
#include <string>

#include "core/game.h"
#include "core/mode.h"

namespace kawai {

// `key = value` lines; a line starting with `#` is a comment.
using KeyValues = std::map<std::string, std::string>;
KeyValues parseKeyValues(const std::string& text);

struct Settings {
    std::string assets;  // empty: pick automatically
    std::optional<std::uint32_t> seed;
    bool sound = true;
    bool music = true;
    QuirkFixes fixes;
    ModeChoice mode;  // selected when the game opens
};

// Throws std::runtime_error on an unknown key or a bad value.
void applySettings(const KeyValues& values, Settings& settings);

// Replace each {name} in `text`, and `\n` by a line break.
std::string format(std::string text, const std::map<std::string, int>& values);

}  // namespace kawai
