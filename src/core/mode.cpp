#include "core/mode.h"

#include <algorithm>

#include "core/game.h"

namespace kawai {

void ModeChoice::cycleMode(int step) {
    constexpr int kModes = 3;
    mode = static_cast<Mode>((static_cast<int>(mode) + step + kModes) % kModes);
}

void ModeChoice::addMinutes(int delta) {
    if (mode == Mode::CustomTime) minutes = std::clamp(minutes + delta, kMinMinutes, kMaxMinutes);
}

std::optional<int> ModeChoice::timeLimitSeconds() const {
    switch (mode) {
        case Mode::CustomTime: return minutes * 60;
        case Mode::Untimed: return std::nullopt;
        case Mode::Classic: break;
    }
    return Game::kClassicTimeLimitSeconds;
}

}  // namespace kawai
