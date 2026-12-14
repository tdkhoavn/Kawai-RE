#pragma once

#include <optional>
#include <vector>

#include "core/board.h"
#include "core/vb_random.h"

namespace kawai {

// Corrections of the Original's Quirks, all off by default.
// See docs/adr/0005 and the Quirk section of docs/spec/gameplay.md.
struct QuirkFixes {
    bool clearBeatsTimeUp = false;
    bool fullBonusInMessage = false;
};

enum class Sound { Deselect, Select, Match, Mismatch, StageCleared, NoMoves };

enum class Phase {
    Playing,
    Linking,       // showing the Link; input is ignored
    StageCleared,  // waiting for proceed()
    GameOver,
};

enum class Ending { AllCleared, NoMoves, TimeUp };

// One game from Stage 1 to its end. Time and input come from the caller, and
// nothing here draws or plays anything. Rules: docs/spec/gameplay.md
class Game {
public:
    static constexpr int kClassicTimeLimitSeconds = 600;
    static constexpr int kLinkMs = 200;

    // `faceColor` is the colour of the previous game, or 0. `timeLimitSeconds`
    // is for each Stage; without it time never runs out and gives no bonus.
    explicit Game(VbRandom& random, int faceColor = 0, QuirkFixes fixes = {},
                  std::optional<int> timeLimitSeconds = kClassicTimeLimitSeconds);

    // Advance the clock. The Original does this about every 30 ms.
    void tick(int elapsedMs);
    void click(Point cell);
    void deselect();
    // Leave Phase::StageCleared for the next Stage.
    void proceed();

    Phase phase() const { return phase_; }
    const Board& board() const { return board_; }
    int stage() const { return stage_; }  // 0-based
    int score() const { return score_; }
    int lives() const { return lives_; }
    // What the status bar shows. While a message is up this is still the state
    // before its bonus, because the Original does not redraw behind it.
    struct Status {
        int score = 0, lives = 0;
    };
    Status status() const;
    int remainingTiles() const { return remaining_; }
    std::optional<int> timeLimitSeconds() const { return timeLimit_; }
    int remainingSeconds() const;  // 0 without a time limit
    int faceColor() const { return faceColor_; }
    std::optional<Point> first() const { return first_; }
    std::optional<Point> second() const { return second_; }
    // Set during Phase::Linking.
    const Link& link() const { return link_; }
    // Bonus to show for the last cleared Stage or the end of the game.
    int bonus() const { return bonus_; }
    // Set in Phase::GameOver.
    std::optional<Ending> ending() const { return ending_; }

    // Sounds requested since the last call.
    std::vector<Sound> takeSounds();

private:
    enum class Outcome { None, Cleared, NoMoves, TimeUp };

    void setupStage();
    void shuffleUntilPlayable();
    Outcome resolveSelection();
    Outcome removePair();
    void finishTick(Outcome outcome);
    void stageCleared();
    void noMoves();
    void end(Ending ending);
    void play(Sound sound) { sounds_.push_back(sound); }

    VbRandom& random_;
    QuirkFixes fixes_;
    std::optional<int> timeLimit_;  // seconds
    Board board_;
    Phase phase_ = Phase::Playing;
    int stage_ = 0;
    int score_ = 0;
    int lives_ = 10;
    int remaining_ = 0;
    int elapsedMs_ = 0;
    int linkMs_ = 0;
    int faceColor_;
    int bonus_ = 0;
    Status beforeMessage_;
    std::optional<Point> first_, second_;
    Link link_;
    std::optional<Ending> ending_;
    std::vector<Sound> sounds_;
};

}  // namespace kawai
