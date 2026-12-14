#include <SDL.h>

#include <chrono>
#include <ctime>
#include <exception>
#include <optional>
#include <string>

#include "app/audio.h"
#include "app/name_field.h"
#include "app/record_file.h"
#include "app/screen.h"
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

Settings readSettings(const std::string& base, int argc, char** argv) {
    Settings settings;
    if (fileExists(base + "kawai.ini")) applySettings(parseKeyValues(readFile(base + "kawai.ini")), settings);
    for (int i = 1; i < argc; i += 2) {
        const std::string option = argv[i];
        if ((option != "--assets" && option != "--seed") || i + 1 == argc)
            throw std::runtime_error("usage: kawai [--assets <folder>] [--seed <0-16777215>]");
        applySettings({{option.substr(2), argv[i + 1]}}, settings);
    }
    if (settings.assets.empty())
        settings.assets = base + (fileExists(base + "original/manifest.json") ? "original" : "assets/placeholder");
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
    App(SDL_Window* window, Screen& screen, View& view, Audio& audio, const Settings& settings,
        const std::string& folder)
        : window_(window), screen_(screen), view_(view), audio_(audio), fixes_(settings.fixes), choice_(settings.mode),
          random_(createRandom(settings)), folder_(folder), record_(loadRecord(folder)) {}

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
        screen_.begin();
        if (showRecord_) view_.drawRecord(record_, newRow_, name_.text());
        else if (game_) view_.drawGame(*game_, hover_);
        else view_.drawTitle(choice_);
        screen_.present();
    }

    void handle(const SDL_Event& event) {
        switch (event.type) {
            case SDL_QUIT:
                if (game_ && game_->phase() == Phase::GameOver) endGame();
                if (showRecord_) closeRecord();
                running_ = false;
                break;
            case SDL_KEYDOWN:
                if (newRow_ && event.key.keysym.sym == SDLK_BACKSPACE) name_.eraseLast();
                else if (onTitle() && changeChoice(event.key.keysym.sym)) break;
                else if (!event.key.repeat) press(event.key.keysym);
                break;
            case SDL_TEXTINPUT:
                if (newRow_) name_.append(event.text.text);
                break;
            case SDL_MOUSEMOTION: hover_ = View::cellAt(event.motion.x, event.motion.y); break;
            case SDL_MOUSEBUTTONDOWN: click(event.button); break;
            default: break;
        }
    }

    bool onTitle() const { return !game_ && !showRecord_; }

    // Returns false for any other key. Holding a key keeps changing.
    bool changeChoice(SDL_Keycode key) {
        switch (key) {
            case SDLK_LEFT: choice_.cycleMode(-1); return true;
            case SDLK_RIGHT: choice_.cycleMode(1); return true;
            case SDLK_DOWN: choice_.addMinutes(-1); return true;
            case SDLK_UP: choice_.addMinutes(1); return true;
            default: return false;
        }
    }

    void press(SDL_Keysym key) {
        switch (key.sym) {
            case SDLK_RETURN:
                if (key.mod & KMOD_ALT) toggleFullscreen();
                else proceed();
                break;
            case SDLK_F11: toggleFullscreen(); break;
            case SDLK_ESCAPE:
                // Like closing the window of the Original, this keeps the name.
                if (showRecord_) closeRecord();
                else if (game_ && game_->phase() == Phase::GameOver) endGame();
                else if (game_) leaveGame();
                else running_ = false;
                break;
            default:
                if (!newRow_) pressLetter(key.sym);
                break;
        }
    }

    // Letters belong to the name while one is being typed.
    void pressLetter(SDL_Keycode key) {
        switch (key) {
            case SDLK_r:
                if (!game_) showRecord_ = true;
                break;
            case SDLK_s: audio_.toggleSound(); break;
            case SDLK_m: audio_.toggleMusic(); break;
            default: break;
        }
    }

    void click(const SDL_MouseButtonEvent& event) {
        if (newRow_) return;  // a stray click must not end the typing
        const bool playing = !showRecord_ && game_ && (game_->phase() == Phase::Playing || game_->phase() == Phase::Linking);
        if (!playing) {
            if (event.button != SDL_BUTTON_LEFT) return;
            if (!onTitle() || !View::clickChoice(event.x, event.y, choice_)) proceed();
        } else if (event.button != SDL_BUTTON_LEFT) {
            game_->deselect();
        } else if (const auto cell = View::cellAt(event.x, event.y)) {
            game_->click(*cell);
        }
    }

    // Start a game, or dismiss what is on screen.
    void proceed() {
        if (showRecord_) closeRecord();
        else if (!game_) game_.emplace(random_, faceColor_, fixes_, choice_.timeLimitSeconds());
        else if (game_->phase() == Phase::GameOver) endGame();
        else game_->proceed();
    }

    // The result is saved right away, under the last name used; closeRecord()
    // replaces the name.
    void endGame() {
        const int score = game_->score();
        leaveGame();
        if (!choice_.entersRecord() || !record_.qualifies(score)) return;
        newRow_ = record_.insert(name_.text(), score);
        saveRecord(folder_, record_);
        showRecord_ = true;
        SDL_StartTextInput();
    }

    void closeRecord() {
        if (newRow_) {
            name_.finish();
            record_.rename(*newRow_, name_.text());
            saveRecord(folder_, record_);
            newRow_.reset();
            SDL_StopTextInput();
        }
        showRecord_ = false;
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
    Screen& screen_;
    View& view_;
    Audio& audio_;
    QuirkFixes fixes_;
    ModeChoice choice_;  // only changes on the title screen
    VbRandom random_;
    int faceColor_ = 0;  // carried from one game to the next
    std::string folder_;
    Record record_;
    bool showRecord_ = false;
    std::optional<int> newRow_;  // the row whose name is being typed
    NameField name_{"Player"};   // kept from one game to the next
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
    Screen screen(renderer.get(), View::kWidth, View::kHeight);

    SDL_StopTextInput();  // only wanted while a name is typed

    View view(renderer.get(), settings.assets, base + "assets/fonts/NotoSans-Bold.ttf",
              parseKeyValues(readFile(base + "assets/lang/vi.ini")));
    Audio audio(settings.assets, settings.sound, settings.music);
    App(window.get(), screen, view, audio, settings, base).run();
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
