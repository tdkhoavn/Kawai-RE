#include "app/view.h"

#include <SDL_image.h>

#include <algorithm>
#include <cmath>
#include <utility>

namespace kawai {

namespace {

constexpr int kOriginX = 21, kOriginY = 6;
constexpr int kCellWidth = 40, kCellHeight = 50;
constexpr int kFontSize = 18;

// On the title screen. The left half of a field lowers the value, the right
// half raises it. The Mode stays in place when the minutes appear.
constexpr SDL_Rect kModeField{(View::kWidth - 310) / 2, 445, 310, 26};
constexpr SDL_Rect kMinutesField{kModeField.x + kModeField.w + 14, kModeField.y, 140, kModeField.h};

// -1 or 1 for the half that was hit, 0 outside.
int hitField(const SDL_Rect& field, int x, int y) {
    const SDL_Point point{x, y};
    if (!SDL_PointInRect(&point, &field)) return 0;
    return x < field.x + field.w / 2 ? -1 : 1;
}

// QBColor 12, 14 and 15
constexpr SDL_Color kRed{255, 0, 0, 255}, kYellow{255, 255, 0, 255}, kWhite{255, 255, 255, 255};
constexpr SDL_Color kGray{170, 170, 170, 255};

SDL_Point topLeft(Point cell) {
    return {kOriginX + kCellWidth * cell.x, kOriginY + kCellHeight * cell.y};
}

SDL_Point center(Point cell) {
    const SDL_Point p = topLeft(cell);
    return {p.x + kCellWidth / 2, p.y + kCellHeight / 2};
}

void setColor(SDL_Renderer* renderer, SDL_Color c) {
    SDL_SetRenderDrawColor(renderer, c.r, c.g, c.b, c.a);
}

}  // namespace

View::View(SDL_Renderer* renderer, const std::string& assets, const std::string& font, KeyValues strings)
    : renderer_(renderer), strings_(std::move(strings)) {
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
    for (std::size_t i = 0; i < backgrounds_.size(); ++i)
        backgrounds_[i] = load(assets + "/images/Form_Main.Pic_Level." + std::to_string(i) + ".jpg");
    title_ = load(assets + "/images/Form_Main.Pic_Title.jpg");
    data_ = load(assets + "/images/Form_Main.Pic_Data.gif");
}

SdlPtr<SDL_Texture> View::load(const std::string& path) {
    return own(IMG_LoadTexture(renderer_, path.c_str()), path);
}

std::string View::string(const std::string& key, const std::map<std::string, int>& values) const {
    const auto it = strings_.find(key);
    return it == strings_.end() ? key : format(it->second, values);
}

std::optional<Point> View::cellAt(int x, int y) {
    x -= kOriginX;
    y -= kOriginY;
    if (x <= 0 || x >= kCellWidth * Board::kColumns || y <= 0 || y >= kCellHeight * Board::kRows)
        return std::nullopt;
    return Point{x / kCellWidth, y / kCellHeight};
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

bool View::clickChoice(int x, int y, ModeChoice& choice) {
    if (const int step = hitField(kModeField, x, y)) {
        choice.cycleMode(step);
        return true;
    }
    const int step = choice.mode == Mode::CustomTime ? hitField(kMinutesField, x, y) : 0;
    choice.addMinutes(step);
    return step != 0;
}

void View::drawTitle(const ModeChoice& choice) {
    setColor(renderer_, {0, 0, 0, 255});
    SDL_RenderClear(renderer_);
    copyWhole(title_.get(), (kWidth - 500) / 2, (kHeight - 375) / 2 - 20);
    copy(data_.get(), {220, 0, 290, 25}, (kWidth - 290) / 2, kHeight - 30);
    const char* mode = choice.mode == Mode::Classic      ? "mode_classic"
                       : choice.mode == Mode::CustomTime ? "mode_custom_time"
                                                         : "mode_untimed";
    drawField(kModeField, string(mode), Arrow::Left, Arrow::Right);
    if (choice.mode == Mode::CustomTime)
        drawField(kMinutesField, string("mode_minutes", {{"minutes", choice.minutes}}), Arrow::Down, Arrow::Up);
    drawText(string(choice.entersRecord() ? "title_help" : "title_help_no_record"), kWidth / 2, 470, kWhite);
    drawText(string("title_keys"), kWidth / 2, 494, kGray);
}

// The arrows are also the keys that change the value.
void View::drawField(const SDL_Rect& field, const std::string& text, Arrow less, Arrow more) {
    constexpr int kInset = 12;
    const int middle = field.y + field.h / 2;
    drawArrow(less, field.x + kInset, middle);
    drawArrow(more, field.x + field.w - kInset, middle);
    drawText(text, field.x + field.w / 2, field.y, kYellow);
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

void View::drawGame(const Game& game, std::optional<Point> hover) {
    setColor(renderer_, {0, 0, 0, 255});
    SDL_RenderClear(renderer_);
    // stage() has already moved on while the message of a cleared Stage shows.
    const bool cleared = game.phase() == Phase::StageCleared || game.ending() == Ending::AllCleared;
    copyWhole(backgrounds_[game.stage() - (cleared ? 1 : 0)].get(), (kWidth - 600) / 2, (kHeight - 450) / 2);
    drawStatus(game);
    drawBoard(game, hover);

    if (game.phase() == Phase::Linking) drawLink(game.link());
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

void View::drawNumber(int value, int x, int y) {
    for (const char digit : std::to_string(value)) {
        copy(data_.get(), {15 * (digit - '0'), 0, 15, 25}, x, y);
        x += 15;
    }
}

void View::drawBoard(const Game& game, std::optional<Point> hover) {
    const bool linking = game.phase() == Phase::Linking;
    // Faces overlap their right and lower neighbours, so the order matters.
    for (int y = 0; y < Board::kRows; ++y)
        for (int x = 0; x < Board::kColumns; ++x) {
            const Point cell{x, y};
            const auto& tile = game.board().at(cell);
            if (!tile) continue;
            const bool selected = game.first() == cell || (linking && game.second() == cell);
            const SDL_Point p = topLeft(cell);
            copyWhole((selected ? selectedFaces_ : faces_)[game.faceColor()].get(), p.x, p.y);
            copyWhole(tiles_[tile->sprite].get(), p.x, p.y);
            if (linking || hover != cell) continue;
            for (int inset = 1; inset <= 3; ++inset) {
                const SDL_Rect frame{p.x + inset, p.y + inset, kCellWidth - 2 * inset + 1,
                                     kCellHeight - 2 * inset + 1};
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
    const SDL_Rect box{(kWidth - 480) / 2, (kHeight - height) / 2, 480, height};
    drawPanel(box);
    drawText(text, kWidth / 2, box.y + 20, kWhite);
    drawText(string("continue"), kWidth / 2, box.y + height - 20 - lineHeight, kGray);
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
    constexpr int kTop = 60, kRowHeight = 32;
    constexpr int kRankX = 244, kNameX = 374, kScoreX = 544;  // center, center, right edge
    setColor(renderer_, {0, 0, 0, 255});
    SDL_RenderClear(renderer_);
    copyWhole(title_.get(), (kWidth - 500) / 2, (kHeight - 375) / 2 - 20);
    drawPanel({(kWidth - 400) / 2, kTop - 20, 400, kRowHeight * (Record::kSize + 3) + 34});

    drawText(string("record_rank"), kRankX, kTop, kYellow);
    drawText(string("record_name"), kNameX, kTop, kYellow);
    drawText(string("record_score"), kScoreX, kTop, kYellow, Align::Right);
    for (int row = 0; row < Record::kSize; ++row) {
        const auto& entry = record.entries()[row];
        const int y = kTop + kRowHeight * (row + 1);
        drawText(std::to_string(row + 1), kRankX, y, kWhite);
        if (row == newRow) drawText(name, kNameX, y, kYellow);
        else drawText(entry.name, kNameX, y, kWhite);
        if (entry.score > 0) drawText(std::to_string(entry.score), kScoreX, y, kWhite, Align::Right);
    }
    const int y = kTop + kRowHeight * (Record::kSize + 1) + 10;
    if (newRow) {
        drawText(string("record_your_name") + " " + name + "_", kWidth / 2, y, kYellow);
        drawText(string("record_done"), kWidth / 2, y + kRowHeight, kGray);
    } else {
        drawText(string("continue"), kWidth / 2, y + kRowHeight, kGray);
    }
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
