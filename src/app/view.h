#pragma once

#include <array>
#include <optional>
#include <string>

#include "app/sdl.h"
#include "app/settings.h"
#include "core/game.h"
#include "core/mode.h"
#include "core/record.h"

namespace kawai {

// Where things are, in logical coordinates.
struct Layout {
    bool touch;  // has buttons, for a screen without keyboard and mouse
    int width, height;
    BoardSize board;
    SDL_Point cell;   // size of a Tile without its edge
    SDL_Point tiles;  // top left of cell (1, 1), the first that holds a Tile
    // From the Tiles to a Link in the border, on the left and top, and on the
    // right and bottom.
    SDL_Point before, after;
};
// Like the Original, see docs/spec/screen.md
inline constexpr Layout kDesktopLayout{false, 768, 550, kOriginalRules.board, {40, 50}, {61, 56}, {20, 25}, {20, 25}};
// For a phone held sideways, see docs/spec/ios.md
inline constexpr Layout kTouchLayout{true, 852, 480, kPhoneRules.board, {51, 64}, {120, 13}, {12, 7}, {20, 13}};

enum class Button { Play, Record, Sound, Music, Pause, Resume, Leave };

// What the buttons for sound and music show.
struct AudioState {
    bool sound = true, music = true;
    bool hasMusic = true;  // otherwise there is no button for it
};

// Draws the game in logical coordinates.
class View {
public:
    // `assets` is a folder laid out as `kawai_tools extract` writes it.
    View(SDL_Renderer* renderer, const Layout& layout, const std::string& assets, const std::string& font,
         KeyValues strings);

    void drawTitle(const ModeChoice& choice, AudioState audio = {});
    // `finger` is where the screen is being touched; what is under it is shown
    // enlarged next to it.
    void drawGame(const Game& game, std::optional<Point> hover, std::optional<SDL_Point> finger = std::nullopt);
    // Hides the Board.
    void drawPaused(AudioState audio);

    // `newRow` is the row whose name is being typed, shown as `name`.
    void drawRecord(const Record& record, std::optional<int> newRow, const std::string& name);

    const Layout& layout() const { return layout_; }

    // The cell at a logical position, if it is inside the Board. With touch,
    // only cells that can hold a Tile, and a near miss counts.
    std::optional<Point> cellAt(int x, int y) const;

    // The button at a logical position. Only the touch layout has any.
    std::optional<Button> titleButtonAt(SDL_Point p) const;
    std::optional<Button> gameButtonAt(SDL_Point p) const;
    std::optional<Button> pausedButtonAt(SDL_Point p) const;

    // Apply a click on the title screen to `choice`. Returns false if it was
    // outside the fields that show the choice.
    bool clickChoice(int x, int y, ModeChoice& choice) const;

private:
    SdlPtr<SDL_Texture> load(const std::string& path);
    void copy(SDL_Texture* texture, SDL_Rect source, int x, int y);
    void copyWhole(SDL_Texture* texture, int x, int y);
    void copyToCell(SDL_Texture* texture, SDL_Point topLeft);
    void drawBoard(const Game& game, std::optional<Point> hover);
    void drawStatus(const Game& game);
    void drawTouchStatus(const Game& game);
    void drawPreview(const Game& game, Point cell, SDL_Point finger);
    void drawButton(Button button, const SDL_Rect& box, AudioState audio);
    void drawNewName(const Record& record, int row, const std::string& name);
    SDL_Point topLeft(Point cell) const;
    SDL_Point center(Point cell) const;
    SDL_Rect modeField() const;
    SDL_Rect minutesField() const;
    void drawNumber(int value, int x, int y);
    void drawLink(const Link& link);
    void drawMessage(const std::string& text);
    enum class Arrow { Left, Right, Up, Down };
    void drawArrow(Arrow arrow, int x, int y);
    void drawField(const SDL_Rect& field, const std::string& text, Arrow less, Arrow more);
    void drawPanel(const SDL_Rect& box);
    enum class Align { Center, Right };
    void drawText(const std::string& text, int x, int y, SDL_Color color, Align align = Align::Center);
    TTF_Font* fontFor(const std::string& text);
    std::string string(const std::string& key, const std::map<std::string, int>& values = {}) const;

    SDL_Renderer* renderer_;
    Layout layout_;
    KeyValues strings_;
    SdlPtr<TTF_Font> font_;
    SdlPtr<TTF_Font> chineseFont_;  // of Windows; may be missing
    std::array<SdlPtr<SDL_Texture>, 42> tiles_;
    std::array<SdlPtr<SDL_Texture>, 6> faces_, selectedFaces_;
    std::array<SdlPtr<SDL_Texture>, Board::kStageCount> backgrounds_;
    SdlPtr<SDL_Texture> title_, data_;
};

}  // namespace kawai
