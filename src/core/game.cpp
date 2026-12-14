#include "core/game.h"

#include <utility>

namespace kawai {

namespace {
constexpr int kPairScore = 20;
constexpr int kLifeScore = 50;
constexpr int kFaceColors = 6;
}  // namespace

Game::Game(VbRandom& random, int faceColor, QuirkFixes fixes, std::optional<int> timeLimitSeconds)
    : random_(random), fixes_(fixes), timeLimit_(timeLimitSeconds), faceColor_(faceColor) {
    setupStage();
}

void Game::setupStage() {
    first_ = second_ = std::nullopt;
    faceColor_ = (random_.below(kFaceColors - 1) + faceColor_ + 1) % kFaceColors;
    remaining_ = Board::kTileCount;
    board_.deal();
    shuffleUntilPlayable();
    elapsedMs_ = 0;
    linkMs_ = 0;
    phase_ = Phase::Playing;
}

void Game::shuffleUntilPlayable() {
    do board_.shuffle(random_);
    while (!board_.findMove());
}

int Game::remainingSeconds() const { return timeLimit_ ? *timeLimit_ - elapsedMs_ / 1000 : 0; }

void Game::tick(int elapsedMs) {
    if (phase_ == Phase::Linking) {
        // The clock only catches up on the tick after the Link disappears.
        linkMs_ += elapsedMs;
        if (linkMs_ >= kLinkMs) {
            phase_ = Phase::Playing;
            finishTick(removePair());
        }
        return;
    }
    if (phase_ != Phase::Playing) return;
    const int linkMs = std::exchange(linkMs_, 0);
    // Without a limit the clock stands still, so that it cannot overflow.
    if (timeLimit_) elapsedMs_ += elapsedMs + linkMs;
    const Outcome outcome = resolveSelection();
    if (phase_ == Phase::Playing) finishTick(outcome);
}

Game::Outcome Game::resolveSelection() {
    if (!second_) return Outcome::None;
    if (board_.at(*first_)->kind == board_.at(*second_)->kind)
        if (auto link = board_.findLink(*first_, *second_)) {
            play(Sound::Match);
            link_ = std::move(*link);
            phase_ = Phase::Linking;
            return Outcome::None;
        }
    play(Sound::Mismatch);
    first_ = second_ = std::nullopt;
    return Outcome::None;
}

Game::Outcome Game::removePair() {
    board_.set(*first_, std::nullopt);
    board_.set(*second_, std::nullopt);
    first_ = second_ = std::nullopt;
    link_.clear();
    board_.shift(stage_);
    score_ += kPairScore;
    remaining_ -= 2;
    if (remaining_ == 0) return Outcome::Cleared;
    return board_.findMove() ? Outcome::None : Outcome::NoMoves;
}

void Game::finishTick(Outcome outcome) {
    // Quirk 1: running out of time overrides clearing the Stage.
    if (timeLimit_ && elapsedMs_ >= *timeLimit_ * 1000 &&
        !(fixes_.clearBeatsTimeUp && outcome == Outcome::Cleared))
        outcome = Outcome::TimeUp;

    beforeMessage_ = {score_, lives_};
    switch (outcome) {
        case Outcome::None: break;
        case Outcome::Cleared:
            play(Sound::StageCleared);
            stageCleared();
            break;
        case Outcome::NoMoves:
            play(Sound::NoMoves);
            noMoves();
            break;
        case Outcome::TimeUp:
            play(Sound::Mismatch);
            bonus_ = lives_ * kLifeScore;
            score_ += bonus_;
            end(Ending::TimeUp);
            break;
    }
}

void Game::stageCleared() {
    ++stage_;
    ++lives_;
    bonus_ = remainingSeconds();
    score_ += bonus_;
    if (stage_ < Board::kStageCount) {
        phase_ = Phase::StageCleared;
        return;
    }
    const int livesBonus = lives_ * kLifeScore;
    score_ += livesBonus;
    // Quirk 2: the message leaves the bonus for lives out. Without a time
    // limit that is the only bonus, so it is always shown.
    if (fixes_.fullBonusInMessage || !timeLimit_) bonus_ += livesBonus;
    end(Ending::AllCleared);
}

void Game::noMoves() {
    if (lives_ == 0) {
        bonus_ = 0;
        end(Ending::NoMoves);
        return;
    }
    --lives_;
    shuffleUntilPlayable();
}

Game::Status Game::status() const {
    const bool message = phase_ == Phase::StageCleared || phase_ == Phase::GameOver;
    return message ? beforeMessage_ : Status{score_, lives_};
}

void Game::end(Ending ending) {
    ending_ = ending;
    phase_ = Phase::GameOver;
}

void Game::click(Point cell) {
    if (phase_ != Phase::Playing || !Board::contains(cell) || !board_.at(cell)) return;
    if (!first_) {
        first_ = cell;
        play(Sound::Select);
    } else if (!second_ && cell != *first_) {
        second_ = cell;
    }
}

void Game::deselect() {
    if (phase_ != Phase::Playing || !first_) return;
    first_ = second_ = std::nullopt;
    play(Sound::Deselect);
}

void Game::proceed() {
    if (phase_ == Phase::StageCleared) setupStage();
}

std::vector<Sound> Game::takeSounds() { return std::exchange(sounds_, {}); }

}  // namespace kawai
