#include "app/view.h"

#include <SDL_image.h>

#include <algorithm>
#include <cmath>
#include <utility>

namespace kawai {

namespace {

constexpr int kTileWidth = 40, kTileHeight = 50;  // of the pictures
constexpr int kFontSize = 18;

// Those of the touch layout.
constexpr std::pair<Button, SDL_Rect> kTitleButtons[] = {
    {Button::Play, {10, 152, 152, 60}},
    {Button::Record, {690, 72, 152, 60}},
    {Button::Sound, {690, 152, 152, 60}},
    {Button::Music, {690, 232, 152, 60}},
};
constexpr std::pair<Button, SDL_Rect> kGameButtons[] = {{Button::Pause, {770, 8, 76, 64}}};
constexpr std::pair<Button, SDL_Rect> kPausedButtons[] = {
    {Button::Resume, {276, 120, 300, 60}},
    {Button::Sound, {276, 194, 300, 60}},
    {Button::Music, {276, 268, 300, 60}},
    {Button::Leave, {276, 342, 300, 60}},
};

template <std::size_t N>
std::optional<Button> hit(const std::pair<Button, SDL_Rect> (&buttons)[N], SDL_Point p) {
    for (const auto& [button, box] : buttons)
        if (SDL_PointInRect(&p, &box)) return button;
    return std::nullopt;
}

// The left half of a field lowers the value, the right half raises it.
// Returns -1 or 1 for the half that was hit, 0 outside.
int hitField(const SDL_Rect& field, int x, int y) {
    const SDL_Point point{x, y};
    if (!SDL_PointInRect(&point, &field)) return 0;
    return x < field.x + field.w / 2 ? -1 : 1;
}

// QBColor 12, 14 and 15
constexpr SDL_Color kRed{255, 0, 0, 255}, kYellow{255, 255, 0, 255}, kWhite{255, 255, 255, 255};
constexpr SDL_Color kGray{170, 170, 170, 255};

// The middle of cell `i` along one axis, where cells 1 to `count` hold Tiles.
int middle(int i, int count, int first, int size, int before, int after) {
    if (i == 0) return first - before;
    if (i > count) return first + size * count + after;
    return first + size * (i - 1) + size / 2;
}

void setColor(SDL_Renderer* renderer, SDL_Color c) {
    SDL_SetRenderDrawColor(renderer, c.r, c.g, c.b, c.a);
}

}  // namespace

View::View(SDL_Renderer* renderer, const Layout& layout, const std::string& assets, const std::string& font,
           KeyValues strings)
    : renderer_(renderer), layout_(layout), strings_(std::move(strings)) {
    font_ = own(TTF_OpenFont(font.c_str(), kFontSize), font);
    // Names taken over from the Original may be in Chinese. Windows 7 has
    // msjh.ttf, later versions msjh.ttc.
    for (const char* file : {"msjh.ttc", "msjh.ttf", "mingliu.ttc"})
        if (const char* windows = SDL_getenv("SystemRoot"); windows && !chineseFont_)
            chineseFont_.reset(TTF_OpenFont((std::string(windows) + "/Fonts/" + file).c_str(), kFontSize));
    TTF_SetFontWrappedAlign(font_.get(), TTF_WRAPPED_ALIGN_CENTER);
    for (std::size_t i = 0; i < tiles_.size(); ++i)
        tiles_[i] = load(assets + "/tiles/" + (i < 10 ? "0" : "") + std::to_string(i) + ".png");
    for (std::size_t i = 0; i < faces_.size(); ++i) {
        faces_[i] = load(assets + "/faces/normal_" + std::to_string(i) + ".png");
        selectedFaces_[i] = load(assets + "/faces/selected_" + std::to_string(i) + ".png");
    }
    // Enlarged by a fraction, hard pixel edges would come out uneven.
    if (layout_.cell.x != kTileWidth) {
        for (const auto& tile : tiles_) SDL_SetTextureScaleMode(tile.get(), SDL_ScaleModeLinear);
        for (const auto* faces : {&faces_, &selectedFaces_})
            for (const auto& face : *faces) SDL_SetTextureScaleMode(face.get(), SDL_ScaleModeLinear);
    }
    for (std::size_t i = 0; i < backgrounds_.size(); ++i)
        backgrounds_[i] = load(assets + "/images/Form_Main.Pic_Level." + std::to_string(i) + ".jpg");
    title_ = load(assets + "/images/Form_Main.Pic_Title.jpg");
    data_ = load(assets + "/images/Form_Main.Pic_Data.gif");
}

SdlPtr<SDL_Texture> View::load(const std::string& path) {
    return own(IMG_LoadTexture(renderer_, path.c_str()), path);
}

std::string View::string(const std::string& key, const std::map<std::string, int>& values) const {
    auto it = layout_.touch ? strings_.find(key + "_touch") : strings_.end();
    if (it == strings_.end()) it = strings_.find(key);
    return it == strings_.end() ? key : format(it->second, values);
}

SDL_Point View::topLeft(Point cell) const {
    return {layout_.tiles.x + layout_.cell.x * (cell.x - 1), layout_.tiles.y + layout_.cell.y * (cell.y - 1)};
}

SDL_Point View::center(Point cell) const {
    return {middle(cell.x, layout_.board.columns, layout_.tiles.x, layout_.cell.x, layout_.before.x, layout_.after.x),
            middle(cell.y, layout_.board.rows, layout_.tiles.y, layout_.cell.y, layout_.before.y, layout_.after.y)};
}

std::optional<Button> View::titleButtonAt(SDL_Point p) const {
    return layout_.touch ? hit(kTitleButtons, p) : std::nullopt;
}

std::optional<Button> View::gameButtonAt(SDL_Point p) const {
    return layout_.touch ? hit(kGameButtons, p) : std::nullopt;
}

std::optional<Button> View::pausedButtonAt(SDL_Point p) const {
    return layout_.touch ? hit(kPausedButtons, p) : std::nullopt;
}

std::optional<Point> View::cellAt(int x, int y) const {
    const auto [cellWidth, cellHeight] = layout_.cell;
    const auto [columns, rows] = layout_.board;
    if (layout_.touch) {
        constexpr int kMiss = 12;
        x -= layout_.tiles.x;
        y -= layout_.tiles.y;
        const int width = cellWidth * columns, height = cellHeight * rows;
        if (x < -kMiss || x >= width + kMiss || y < -kMiss || y >= height + kMiss) return std::nullopt;
        return Point{std::clamp(x, 0, width - 1) / cellWidth + 1, std::clamp(y, 0, height - 1) / cellHeight + 1};
    }
    x -= layout_.tiles.x - cellWidth;
    y -= layout_.tiles.y - cellHeight;
    if (x <= 0 || x >= cellWidth * (columns + 2) || y <= 0 || y >= cellHeight * (rows + 2))
        return std::nullopt;
    return Point{x / cellWidth, y / cellHeight};
}

void View::copy(SDL_Texture* texture, SDL_Rect source, int x, int y) {
    const SDL_Rect target{x, y, source.w, source.h};
    SDL_RenderCopy(renderer_, texture, &source, &target);
}

void View::copyWhole(SDL_Texture* texture, int x, int y) {
    SDL_Rect source{0, 0, 0, 0};
    SDL_QueryTexture(texture, nullptr, nullptr, &source.w, &source.h);
    copy(texture, source, x, y);
}

// Scales a picture the way that a Tile has to be scaled to fill its cell.
void View::copyToCell(SDL_Texture* texture, SDL_Point topLeft) {
    SDL_Rect target{topLeft.x, topLeft.y, 0, 0};
    SDL_QueryTexture(texture, nullptr, nullptr, &target.w, &target.h);
    target.w = (target.w * layout_.cell.x + kTileWidth / 2) / kTileWidth;
    target.h = (target.h * layout_.cell.y + kTileHeight / 2) / kTileHeight;
    SDL_RenderCopy(renderer_, texture, nullptr, &target);
}

SDL_Rect View::modeField() const {
    return {(layout_.width - 310) / 2, layout_.touch ? 378 : 445, 310, layout_.touch ? 46 : 26};
}

// The Mode stays in place when the minutes appear.
SDL_Rect View::minutesField() const {
    const SDL_Rect mode = modeField();
    return {mode.x + mode.w + 14, mode.y, 140, mode.h};
}

bool View::clickChoice(int x, int y, ModeChoice& choice) const {
    if (const int step = hitField(modeField(), x, y)) {
        choice.cycleMode(step);
        return true;
    }
    const int step = choice.mode == Mode::CustomTime ? hitField(minutesField(), x, y) : 0;
    choice.addMinutes(step);
    return step != 0;
}

void View::drawTitle(const ModeChoice& choice, AudioState audio) {
    const int middle = layout_.width / 2;
    setColor(renderer_, {0, 0, 0, 255});
    SDL_RenderClear(renderer_);
    copyWhole(title_.get(), middle - 250, layout_.touch ? 0 : (layout_.height - 375) / 2 - 20);
    copy(data_.get(), {220, 0, 290, 25}, middle - 145, layout_.height - (layout_.touch ? 27 : 30));
    const char* mode = choice.mode == Mode::Classic      ? "mode_classic"
                       : choice.mode == Mode::CustomTime ? "mode_custom_time"
                                                         : "mode_untimed";
    drawField(modeField(), string(mode), Arrow::Left, Arrow::Right);
    if (choice.mode == Mode::CustomTime)
        drawField(minutesField(), string("mode_minutes", {{"minutes", choice.minutes}}), Arrow::Down, Arrow::Up);
    if (layout_.touch) {
        if (!choice.entersRecord()) drawText(string("title_no_record"), middle, 424, kGray);
        for (const auto& [button, box] : kTitleButtons) drawButton(button, box, audio);
        return;
    }
    drawText(string(choice.entersRecord() ? "title_help" : "title_help_no_record"), middle, 470, kWhite);
    drawText(string("title_keys"), middle, 494, kGray);
}

// The arrows are also the keys that change the value.
void View::drawField(const SDL_Rect& field, const std::string& text, Arrow less, Arrow more) {
    constexpr int kInset = 12;
    const int middle = field.y + field.h / 2;
    drawArrow(less, field.x + kInset, middle);
    drawArrow(more, field.x + field.w - kInset, middle);
    drawText(text, field.x + field.w / 2, layout_.touch ? middle - TTF_FontLineSkip(font_.get()) / 2 : field.y, kYellow);
}

void View::drawButton(Button button, const SDL_Rect& box, AudioState audio) {
    if (button == Button::Music && !audio.hasMusic) return;
    drawPanel(box);
    const int x = box.x + box.w / 2, y = box.y + box.h / 2;
    if (button == Button::Pause) {
        for (const int left : {x - 12, x + 4}) {
            const SDL_Rect bar{left, y - 14, 8, 28};
            SDL_RenderFillRect(renderer_, &bar);
        }
        return;
    }
    const char* text = button == Button::Play     ? "button_play"
                       : button == Button::Record ? "button_record"
                       : button == Button::Sound  ? (audio.sound ? "button_sound_on" : "button_sound_off")
                       : button == Button::Music  ? (audio.music ? "button_music_on" : "button_music_off")
                       : button == Button::Resume ? "button_resume"
                                                  : "button_leave";
    const bool off = (button == Button::Sound && !audio.sound) || (button == Button::Music && !audio.music);
    drawText(string(text), x, y - TTF_FontLineSkip(font_.get()) / 2, off ? kGray : kWhite);
}

void View::drawPaused(AudioState audio) {
    setColor(renderer_, {0, 0, 0, 255});
    SDL_RenderClear(renderer_);
    drawText(string("paused"), layout_.width / 2, 70, kYellow);
    for (const auto& [button, box] : kPausedButtons) drawButton(button, box, audio);
}

// A triangle centred on (x, y), drawn line by line from its tip.
void View::drawArrow(Arrow arrow, int x, int y) {
    constexpr int kHalf = 5;
    setColor(renderer_, kYellow);
    for (int i = 0; i <= 2 * kHalf; ++i) {
        const int along = arrow == Arrow::Left || arrow == Arrow::Up ? i - kHalf : kHalf - i;
        const int half = i / 2;
        if (arrow == Arrow::Left || arrow == Arrow::Right)
            SDL_RenderDrawLine(renderer_, x + along, y - half, x + along, y + half);
        else
            SDL_RenderDrawLine(renderer_, x - half, y + along, x + half, y + along);
    }
}

void View::drawGame(const Game& game, std::optional<Point> hover, std::optional<SDL_Point> finger) {
    setColor(renderer_, {0, 0, 0, 255});
    SDL_RenderClear(renderer_);
    // stage() has already moved on while the message of a cleared Stage shows.
    const bool cleared = game.phase() == Phase::StageCleared || game.ending() == Ending::AllCleared;
    copyWhole(backgrounds_[game.stage() - (cleared ? 1 : 0)].get(), (layout_.width - 600) / 2,
              (layout_.height - 450) / 2);
    if (layout_.touch) drawTouchStatus(game);
    else drawStatus(game);
    drawBoard(game, hover);

    if (game.phase() == Phase::Linking) drawLink(game.link());
    if (game.phase() == Phase::Playing && hover && finger) drawPreview(game, *hover, *finger);
    if (game.phase() == Phase::StageCleared)
        drawMessage(string(game.timeLimitSeconds() ? "stage_cleared" : "stage_cleared_untimed",
                           {{"stage", game.stage() + 1}, {"bonus", game.bonus()}}));
    if (const auto ending = game.ending()) {
        const char* key = *ending == Ending::AllCleared ? (game.timeLimitSeconds() ? "all_cleared" : "all_cleared_untimed")
                          : *ending == Ending::NoMoves  ? "no_moves"
                                                        : "time_up";
        drawMessage(string(key, {{"bonus", game.bonus()}, {"score", game.score()}}));
    }
}

void View::drawStatus(const Game& game) {
    const auto [score, lives] = game.status();
    if (lives > 0) {
        copy(data_.get(), {0, 25, 20, 30}, 15, 10);
        drawNumber(lives, 40, 10);
    }
    if (const auto limit = game.timeLimitSeconds()) {
        const SDL_Rect frame{232, 6, 304, 19};
        setColor(renderer_, kYellow);
        SDL_RenderDrawRect(renderer_, &frame);
        // nearbyint rounds half to even, as VB's CLng does.
        const double left = static_cast<double>(game.remainingSeconds()) / *limit;
        const int width = std::max(0, static_cast<int>(std::nearbyint(left * 300)));
        copy(data_.get(), {20, 25, width, 15}, 234, 8);
    }
    drawNumber(score, 683, 10);
}

// On both sides of the Board: lives and score on the left, the button and the
// time on the right.
void View::drawTouchStatus(const Game& game) {
    constexpr int kLeft = 46, kRight = 808, kBarTop = 92, kBarLength = 300;
    const auto [score, lives] = game.status();
    const auto centred = [this](int value, int y) {
        drawNumber(value, kLeft - 15 * static_cast<int>(std::to_string(value).size()) / 2, y);
    };
    if (lives > 0) {
        copy(data_.get(), {0, 25, 20, 30}, kLeft - 10, 20);
        centred(lives, 56);
    }
    drawText(string("record_score"), kLeft, 120, kYellow);
    centred(score, 150);

    for (const auto& [button, box] : kGameButtons) drawButton(button, box, {});
    if (const auto limit = game.timeLimitSeconds()) {
        const SDL_Rect frame{kRight - 9, kBarTop - 2, 19, kBarLength + 4};
        setColor(renderer_, kYellow);
        SDL_RenderDrawRect(renderer_, &frame);
        const double left = static_cast<double>(game.remainingSeconds()) / *limit;
        const int length = std::max(0, static_cast<int>(std::nearbyint(left * kBarLength)));
        // The picture lies on its side; turned, its start is at the bottom.
        const SDL_Rect source{20, 25, length, 15};
        const SDL_Rect target{kRight - length / 2, kBarTop + kBarLength - length / 2 - 8, length, 15};
        SDL_RenderCopyEx(renderer_, data_.get(), &source, &target, -90, nullptr, SDL_FLIP_NONE);
    }
}

// Above the finger, or beside it near the top.
void View::drawPreview(const Game& game, Point cell, SDL_Point finger) {
    const auto& tile = game.board().at(cell);
    if (!tile) return;
    constexpr int kScale = 2, kWidth = 46 * kScale, kHeight = 56 * kScale, kGap = 48, kMargin = 4;
    SDL_Rect face{std::clamp(finger.x - kWidth / 2, kMargin, layout_.width - kWidth - kMargin),
                  finger.y - kGap - kHeight, kWidth, kHeight};
    if (face.y < kMargin) {
        face.x = finger.x < layout_.width / 2 ? finger.x + kGap : finger.x - kGap - kWidth;
        face.y = kMargin;
    }
    const SDL_Rect picture{face.x, face.y, kTileWidth * kScale, kTileHeight * kScale};
    SDL_RenderCopy(renderer_, selectedFaces_[game.faceColor()].get(), nullptr, &face);
    SDL_RenderCopy(renderer_, tiles_[tile->sprite].get(), nullptr, &picture);
    setColor(renderer_, kYellow);
    SDL_RenderDrawRect(renderer_, &picture);
}

void View::drawNumber(int value, int x, int y) {
    for (const char digit : std::to_string(value)) {
        copy(data_.get(), {15 * (digit - '0'), 0, 15, 25}, x, y);
        x += 15;
    }
}

void View::drawBoard(const Game& game, std::optional<Point> hover) {
    const bool linking = game.phase() == Phase::Linking;
    // Faces overlap their right and lower neighbours, so the order matters.
    for (int y = 0; y < game.board().rows(); ++y)
        for (int x = 0; x < game.board().columns(); ++x) {
            const Point cell{x, y};
            const auto& tile = game.board().at(cell);
            if (!tile) continue;
            const bool selected = game.first() == cell || (linking && game.second() == cell);
            const SDL_Point p = topLeft(cell);
            copyToCell((selected ? selectedFaces_ : faces_)[game.faceColor()].get(), p);
            copyToCell(tiles_[tile->sprite].get(), p);
            if (linking || hover != cell) continue;
            for (int inset = 1; inset <= 3; ++inset) {
                const SDL_Rect frame{p.x + inset, p.y + inset, layout_.cell.x - 2 * inset + 1,
                                     layout_.cell.y - 2 * inset + 1};
                setColor(renderer_, inset == 2 ? kYellow : kRed);
                SDL_RenderDrawRect(renderer_, &frame);
            }
        }
}

void View::drawLink(const Link& link) {
    constexpr std::pair<int, SDL_Color> strokes[] = {{6, kWhite}, {4, kRed}, {2, kYellow}};
    for (const auto& [thickness, color] : strokes) {
        setColor(renderer_, color);
        for (std::size_t i = 1; i < link.size(); ++i) {
            const SDL_Point a = center(link[i - 1]), b = center(link[i]);
            const SDL_Rect line{std::min(a.x, b.x) - thickness / 2, std::min(a.y, b.y) - thickness / 2,
                                std::abs(a.x - b.x) + thickness, std::abs(a.y - b.y) + thickness};
            SDL_RenderFillRect(renderer_, &line);
        }
    }
}

void View::drawMessage(const std::string& text) {
    const int lines = 1 + static_cast<int>(std::count(text.begin(), text.end(), '\n'));
    const int lineHeight = TTF_FontLineSkip(font_.get());
    const int height = (lines + 2) * lineHeight + 40;
    const SDL_Rect box{(layout_.width - 480) / 2, (layout_.height - height) / 2, 480, height};
    drawPanel(box);
    drawText(text, layout_.width / 2, box.y + 20, kWhite);
    drawText(string("continue"), layout_.width / 2, box.y + height - 20 - lineHeight, kGray);
}

void View::drawPanel(const SDL_Rect& box) {
    SDL_SetRenderDrawBlendMode(renderer_, SDL_BLENDMODE_BLEND);
    setColor(renderer_, {0, 0, 0, 215});
    SDL_RenderFillRect(renderer_, &box);
    SDL_SetRenderDrawBlendMode(renderer_, SDL_BLENDMODE_NONE);
    setColor(renderer_, kYellow);
    SDL_RenderDrawRect(renderer_, &box);
}

void View::drawRecord(const Record& record, std::optional<int> newRow, const std::string& name) {
    if (layout_.touch && newRow) return drawNewName(record, *newRow, name);
    const int middle = layout_.width / 2;
    const int top = layout_.touch ? 40 : 60, rowHeight = layout_.touch ? 30 : 32;
    const int rankX = middle - 140, nameX = middle - 10, scoreX = middle + 160;  // center, center, right edge
    setColor(renderer_, {0, 0, 0, 255});
    SDL_RenderClear(renderer_);
    copyWhole(title_.get(), middle - 250, (layout_.height - 375) / 2 - 20);
    drawPanel({middle - 200, top - 20, 400, rowHeight * (Record::kSize + 3) + 34});

    drawText(string("record_rank"), rankX, top, kYellow);
    drawText(string("record_name"), nameX, top, kYellow);
    drawText(string("record_score"), scoreX, top, kYellow, Align::Right);
    for (int row = 0; row < Record::kSize; ++row) {
        const auto& entry = record.entries()[row];
        const int y = top + rowHeight * (row + 1);
        drawText(std::to_string(row + 1), rankX, y, kWhite);
        if (row == newRow) drawText(name, nameX, y, kYellow);
        else drawText(entry.name, nameX, y, kWhite);
        if (entry.score > 0) drawText(std::to_string(entry.score), scoreX, y, kWhite, Align::Right);
    }
    const int y = top + rowHeight * (Record::kSize + 1) + 10;
    if (newRow) {
        drawText(string("record_your_name") + " " + name + "_", middle, y, kYellow);
        drawText(string("record_done"), middle, y + rowHeight, kGray);
    } else {
        drawText(string("continue"), middle, y + rowHeight, kGray);
    }
}

// Only uses the upper part of the screen, which the keyboard leaves free.
void View::drawNewName(const Record& record, int row, const std::string& name) {
    const int middle = layout_.width / 2;
    setColor(renderer_, {0, 0, 0, 255});
    SDL_RenderClear(renderer_);
    drawPanel({middle - 260, 8, 520, 150});
    drawText(string("record_new", {{"rank", row + 1}, {"score", record.entries()[row].score}}), middle, 18, kWhite);
    drawText(string("record_your_name"), middle, 52, kGray);
    drawText(name + "_", middle, 80, kYellow);
    drawText(string("record_done"), middle, 120, kGray);
}

TTF_Font* View::fontFor(const std::string& text) {
    if (!chineseFont_) return font_.get();
    char* ucs4 = SDL_iconv_string("UCS-4LE", "UTF-8", text.c_str(), text.size() + 1);
    bool covered = true;
    if (ucs4)
        for (auto* c = reinterpret_cast<const Uint32*>(ucs4); *c; ++c)
            covered &= *c < ' ' || TTF_GlyphIsProvided32(font_.get(), *c) != 0;
    SDL_free(ucs4);
    return covered ? font_.get() : chineseFont_.get();
}

void View::drawText(const std::string& text, int x, int y, SDL_Color color, Align align) {
    if (text.empty()) return;
    // A wrap length of 0 breaks only at line breaks.
    const auto surface = own(TTF_RenderUTF8_Blended_Wrapped(fontFor(text), text.c_str(), color, 0), "text");
    const auto texture = own(SDL_CreateTextureFromSurface(renderer_, surface.get()), "text");
    copyWhole(texture.get(), align == Align::Right ? x - surface->w : x - surface->w / 2, y);
}

}  // namespace kawai
