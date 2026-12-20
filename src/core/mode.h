#pragma once

#include <optional>

#include "core/rules.h"

namespace kawai {

enum class Mode { Classic, CustomTime, Untimed };

// What the player picks before a game. Rules: docs/spec/mode.md
struct ModeChoice {
    static constexpr int kMinMinutes = 1, kMaxMinutes = 60;

    Mode mode = Mode::Classic;
    int minutes = 10;  // per Stage; only used by Mode::CustomTime

    // Go to the next (1) or previous (-1) Mode, around the ends.
    void cycleMode(int step);
    // Stops at the shortest and longest time. Does nothing in other Modes.
    void addMinutes(int delta);

    // Time for each Stage, or none.
    std::optional<int> timeLimitSeconds(const Rules& rules) const;
    bool entersRecord() const { return mode == Mode::Classic; }
};

}  // namespace kawai
