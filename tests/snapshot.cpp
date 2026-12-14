// Developer tool: draws typical screens to PNG files, without a window.
//   kawai_snapshot <assets folder> <existing output folder>
#include <SDL.h>
#include <SDL_image.h>

#include <cstdio>
#include <exception>
#include <string>

#include "app/view.h"

using namespace kawai;

namespace {

void run(const std::string& assets, const std::string& out) {
    const std::string shared = KAWAI_SHARED_ASSETS;
    const auto surface = own(
        SDL_CreateRGBSurfaceWithFormat(0, View::kWidth, View::kHeight, 32, SDL_PIXELFORMAT_ARGB8888), "surface");
    const auto renderer = own(SDL_CreateSoftwareRenderer(surface.get()), "renderer");
    View view(renderer.get(), assets, shared + "/fonts/NotoSans-Bold.ttf",
              parseKeyValues(readFile(shared + "/lang/vi.ini")));
    const auto save = [&](const std::string& name) {
        SDL_RenderFlush(renderer.get());
        const std::string path = out + "/" + name + ".png";
        if (IMG_SavePNG(surface.get(), path.c_str()) != 0) throw std::runtime_error(path + ": " + SDL_GetError());
    };

    ModeChoice choice;
    for (const char* name : {"title", "title_custom_time", "title_untimed"}) {
        view.drawTitle(choice);
        save(name);
        choice.cycleMode(1);
    }

    Record record;
    for (int i = 1; i <= 7; ++i) record.insert("Player", i * 620);
    record.insert("小明", 6080);
    view.drawRecord(record, std::nullopt, "");
    save("record");
    view.drawRecord(record, record.insert("Player", 2500), "Khoa Trần Nguyễn");
    save("record_name");

    VbRandom random(444440);  // clears every Stage when played with playPair()
    Game game(random);
    const auto playPair = [&](bool show) {
        const auto move = *game.board().findMove();
        game.click(move.first);
        game.click(move.second);
        game.tick(0);
        if (show) {
            view.drawGame(game, std::nullopt);
            save("link");
        }
        game.tick(Game::kLinkMs);
    };

    view.drawGame(game, Point{3, 3});
    save("start");

    game.tick(200'000);
    bool shown = false;
    while (game.phase() == Phase::Playing) {
        // A Link with two turns shows the most.
        const auto move = *game.board().findMove();
        const bool show = !shown && game.remainingTiles() <= 90 &&
                          game.board().findLink(move.first, move.second)->size() == 4;
        playPair(show);
        if (show) {
            game.click(game.board().findMove()->first);
            view.drawGame(game, std::nullopt);
            save("selected");
            game.deselect();
            shown = true;
        }
    }
    view.drawGame(game, std::nullopt);
    save("stage_cleared");

    while (game.phase() != Phase::GameOver) {
        game.proceed();
        while (game.phase() == Phase::Playing) playPair(false);
    }
    view.drawGame(game, std::nullopt);
    save("all_cleared");

    VbRandom sameRandom(444440);
    Game untimed(sameRandom, 0, {}, std::nullopt);
    while (untimed.phase() != Phase::GameOver) {
        while (untimed.phase() == Phase::Playing) {
            const auto move = *untimed.board().findMove();
            untimed.click(move.first);
            untimed.click(move.second);
            untimed.tick(0);
            untimed.tick(Game::kLinkMs);
        }
        if (untimed.stage() == 1) {
            view.drawGame(untimed, std::nullopt);
            save("stage_cleared_untimed");
        }
        untimed.proceed();
    }
    view.drawGame(untimed, std::nullopt);
    save("all_cleared_untimed");
}

}  // namespace

int main(int argc, char** argv) {
    if (argc != 3) {
        std::puts("usage: kawai_snapshot <assets folder> <existing output folder>");
        return 2;
    }
    try {
        if (TTF_Init() != 0) throw std::runtime_error(SDL_GetError());
        run(argv[1], argv[2]);
        return 0;
    } catch (const std::exception& e) {
        std::puts(e.what());
        return 1;
    }
}
