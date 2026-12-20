// Developer tool: draws typical screens to PNG files, without a window.
//   kawai_snapshot <assets folder> <existing output folder> [touch]
#include <SDL.h>
#include <SDL_image.h>

#include <cstdio>
#include <exception>
#include <string>

#include "app/view.h"

using namespace kawai;

namespace {

void run(const std::string& assets, const std::string& out, const Layout& layout, const Rules& rules, std::uint32_t seed) {
    const std::string shared = KAWAI_SHARED_ASSETS;
    const auto surface = own(
        SDL_CreateRGBSurfaceWithFormat(0, layout.width, layout.height, 32, SDL_PIXELFORMAT_ARGB8888), "surface");
    const auto renderer = own(SDL_CreateSoftwareRenderer(surface.get()), "renderer");
    View view(renderer.get(), layout, assets, shared + "/fonts/NotoSans-Bold.ttf",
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

    VbRandom random(seed);  // clears every Stage when played with playPair()
    Game game(random, 0, {}, rules.classicSeconds, rules);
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
    if (layout.touch) {
        view.drawGame(game, Point{5, 6}, SDL_Point{350, 370});
        save("preview");
        view.drawGame(game, Point{12, 1}, SDL_Point{710, 40});
        save("preview_corner");
        view.drawPaused({true, false});
        save("paused");
    }

    game.tick(200'000);
    bool shown = false;
    while (game.phase() == Phase::Playing) {
        // A Link with two turns shows the most.
        const auto move = *game.board().findMove();
        const bool show = !shown && game.remainingTiles() * 8 <= rules.board.tileCount() * 5 &&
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

    VbRandom sameRandom(seed);
    Game untimed(sameRandom, 0, {}, std::nullopt, rules);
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
    const bool touch = argc == 4 && std::string(argv[3]) == "touch";
    if (argc != 3 && !touch) {
        std::puts("usage: kawai_snapshot <assets folder> <existing output folder> [touch]");
        return 2;
    }
    try {
        if (TTF_Init() != 0) throw std::runtime_error(SDL_GetError());
        if (touch) run(argv[1], argv[2], kTouchLayout, kPhoneRules, 5);
        else run(argv[1], argv[2], kDesktopLayout, kOriginalRules, 444440);
        return 0;
    } catch (const std::exception& e) {
        std::puts(e.what());
        return 1;
    }
}
