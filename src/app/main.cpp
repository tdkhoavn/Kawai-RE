#include <SDL.h>

#include <chrono>
#include <ctime>
#include <exception>
#include <optional>
#include <string>

#include "app/audio.h"
#include "app/sdl.h"
#include "app/settings.h"
#include "app/view.h"
#include "core/game.h"

using namespace kawai;

namespace {

// The Original waits at least this long between updates.
constexpr Uint32 kTickMs = 30;

void require(bool ok, const char* what) {
    if (!ok) throw std::runtime_error(std::string(what) + ": " + SDL_GetError());
}

// Starts SDL and its libraries, and shuts them down last.
struct Libraries {
    Libraries() {
        require(SDL_Init(SDL_INIT_VIDEO) == 0, "SDL");
        require(TTF_Init() == 0, "SDL_ttf");
        if (SDL_InitSubSystem(SDL_INIT_AUDIO) != 0 ||
            Mix_OpenAudio(44100, MIX_DEFAULT_FORMAT, MIX_DEFAULT_CHANNELS, 1024) != 0)
            SDL_Log("audio: %s", SDL_GetError());
    }
    ~Libraries() {
        Mix_CloseAudio();
        Mix_Quit();
        TTF_Quit();
        SDL_Quit();
    }
};

bool exists(const std::string& path) {
    SDL_RWops* file = SDL_RWFromFile(path.c_str(), "rb");
    if (file) SDL_RWclose(file);
    return file != nullptr;
}

Settings readSettings(const std::string& base, int argc, char** argv) {
    Settings settings;
    if (exists(base + "kawai.ini")) applySettings(parseKeyValues(readFile(base + "kawai.ini")), settings);
    for (int i = 1; i < argc; i += 2) {
        const std::string option = argv[i];
        if ((option != "--assets" && option != "--seed") || i + 1 == argc)
            throw std::runtime_error("usage: kawai [--assets <folder>] [--seed <0-16777215>]");
        applySettings({{option.substr(2), argv[i + 1]}}, settings);
    }
    if (settings.assets.empty())
        settings.assets = base + (exists(base + "original/manifest.json") ? "original" : "assets/placeholder");
    return settings;
}

// What VB's Timer returns: seconds since local midnight, as a Single.
float secondsSinceMidnight() {
    const auto now = std::chrono::system_clock::now();
    const std::time_t time = std::chrono::system_clock::to_time_t(now);
    const std::tm local = *std::localtime(&time);
    const auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(now.time_since_epoch()).count() % 1000;
    return static_cast<float>(local.tm_hour * 3600 + local.tm_min * 60 + local.tm_sec + ms / 1000.0);
}

VbRandom createRandom(const Settings& settings) {
    VbRandom random;
    if (settings.seed) random = VbRandom(*settings.seed);
    else random.randomize(secondsSinceMidnight());
    SDL_Log("seed: %u", static_cast<unsigned>(random.state()));
    return random;
}

class App {
public:
    App(SDL_Window* window, SDL_Renderer* renderer, View& view, Audio& audio, const Settings& settings)
        : window_(window), renderer_(renderer), view_(view), audio_(audio), fixes_(settings.fixes),
          random_(createRandom(settings)) {}

    void run() {
        Uint32 last = SDL_GetTicks();
        while (running_) {
            SDL_Event event;
            const Uint32 waited = SDL_GetTicks() - last;
            if (waited < kTickMs && SDL_WaitEventTimeout(&event, static_cast<int>(kTickMs - waited))) handle(event);
            while (SDL_PollEvent(&event)) handle(event);

            const Uint32 elapsed = SDL_GetTicks() - last;
            if (elapsed < kTickMs) continue;
            last += elapsed;
            if (game_) {
                game_->tick(static_cast<int>(elapsed));
                audio_.play(game_->takeSounds());
            }
            audio_.update();
            draw();
        }
    }

private:
    void draw() {
        if (game_) view_.drawGame(*game_, hover_);
        else view_.drawTitle();
        SDL_RenderPresent(renderer_);
    }

    void handle(const SDL_Event& event) {
        switch (event.type) {
            case SDL_QUIT: running_ = false; break;
            case SDL_KEYDOWN:
                if (!event.key.repeat) press(event.key.keysym);
                break;
            case SDL_MOUSEMOTION: hover_ = View::cellAt(event.motion.x, event.motion.y); break;
            case SDL_MOUSEBUTTONDOWN: click(event.button); break;
            default: break;
        }
    }

    void press(SDL_Keysym key) {
        switch (key.sym) {
            case SDLK_RETURN:
                if (key.mod & KMOD_ALT) toggleFullscreen();
                else proceed();
                break;
            case SDLK_F11: toggleFullscreen(); break;
            case SDLK_s: audio_.toggleSound(); break;
            case SDLK_m: audio_.toggleMusic(); break;
            case SDLK_ESCAPE:
                if (game_) leaveGame();
                else running_ = false;
                break;
            default: break;
        }
    }

    void click(const SDL_MouseButtonEvent& event) {
        const bool playing = game_ && (game_->phase() == Phase::Playing || game_->phase() == Phase::Linking);
        if (!playing) {
            if (event.button == SDL_BUTTON_LEFT) proceed();
        } else if (event.button != SDL_BUTTON_LEFT) {
            game_->deselect();
        } else if (const auto cell = View::cellAt(event.x, event.y)) {
            game_->click(*cell);
        }
    }

    // Start a game, or dismiss the message on screen.
    void proceed() {
        if (!game_) game_.emplace(random_, faceColor_, fixes_);
        else if (game_->phase() == Phase::GameOver) leaveGame();
        else game_->proceed();
    }

    void leaveGame() {
        faceColor_ = game_->faceColor();
        game_.reset();
    }

    void toggleFullscreen() {
        const bool fullscreen = SDL_GetWindowFlags(window_) & SDL_WINDOW_FULLSCREEN;
        SDL_SetWindowFullscreen(window_, fullscreen ? 0 : SDL_WINDOW_FULLSCREEN_DESKTOP);
    }

    SDL_Window* window_;
    SDL_Renderer* renderer_;
    View& view_;
    Audio& audio_;
    QuirkFixes fixes_;
    VbRandom random_;
    int faceColor_ = 0;  // carried from one game to the next
    std::optional<Game> game_;
    std::optional<Point> hover_;
    bool running_ = true;
};

void run(int argc, char** argv) {
    char* basePath = SDL_GetBasePath();
    const std::string base = basePath ? basePath : "";
    SDL_free(basePath);
    const Settings settings = readSettings(base, argc, argv);

    const Libraries libraries;
    const auto window = own(SDL_CreateWindow("Kawai", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
                                             View::kWidth, View::kHeight, SDL_WINDOW_RESIZABLE),
                            "window");
    SDL_SetWindowMinimumSize(window.get(), View::kWidth, View::kHeight);
    const auto renderer = own(SDL_CreateRenderer(window.get(), -1, 0), "renderer");
    SDL_RenderSetLogicalSize(renderer.get(), View::kWidth, View::kHeight);
    SDL_RenderSetIntegerScale(renderer.get(), SDL_TRUE);

    View view(renderer.get(), settings.assets, base + "assets/fonts/NotoSans-Bold.ttf",
              parseKeyValues(readFile(base + "assets/lang/vi.ini")));
    Audio audio(settings.assets, settings.sound, settings.music);
    App(window.get(), renderer.get(), view, audio, settings).run();
}

}  // namespace

int main(int argc, char** argv) {
    try {
        run(argc, argv);
        return 0;
    } catch (const std::exception& e) {
        SDL_Log("%s", e.what());
        SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "Kawai", e.what(), nullptr);
        return 1;
    }
}
