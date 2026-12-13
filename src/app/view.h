#pragma once

#include <array>
#include <optional>
#include <string>

#include "app/sdl.h"
#include "app/settings.h"
#include "core/game.h"

namespace kawai {

// Draws the game in logical coordinates. Layout: docs/spec/screen.md
class View {
public:
    static constexpr int kWidth = 768;
    static constexpr int kHeight = 550;

    // `assets` is a folder laid out as `kawai_tools extract` writes it.
    View(SDL_Renderer* renderer, const std::string& assets, const std::string& font, KeyValues strings);

    void drawTitle();
    void drawGame(const Game& game, std::optional<Point> hover);

    // The cell at a logical position, if it is inside the Board.
    static std::optional<Point> cellAt(int x, int y);

private:
    SdlPtr<SDL_Texture> load(const std::string& path);
    void copy(SDL_Texture* texture, SDL_Rect source, int x, int y);
    void copyWhole(SDL_Texture* texture, int x, int y);
    void drawBoard(const Game& game, std::optional<Point> hover);
    void drawStatus(const Game& game);
    void drawNumber(int value, int x, int y);
    void drawLink(const Link& link);
    void drawMessage(const std::string& text);
    void drawText(const std::string& text, int centerX, int y, SDL_Color color);
    std::string string(const std::string& key, const std::map<std::string, int>& values = {}) const;

    SDL_Renderer* renderer_;
    KeyValues strings_;
    SdlPtr<TTF_Font> font_;
    std::array<SdlPtr<SDL_Texture>, 42> tiles_;
    std::array<SdlPtr<SDL_Texture>, 6> faces_, selectedFaces_;
    std::array<SdlPtr<SDL_Texture>, Board::kStageCount> backgrounds_;
    SdlPtr<SDL_Texture> title_, data_;
};

}  // namespace kawai
