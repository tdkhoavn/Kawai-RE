#include <SDL.h>

#include <chrono>
#include <ctime>
#include <exception>
#include <map>
#include <optional>
#include <string>
#include <tuple>

#include "app/audio.h"
#include "app/name_field.h"
#include "app/saved_game.h"
#include "app/record_file.h"
#include "app/screen.h"
#include "app/sdl.h"
#include "app/settings.h"
#include "app/view.h"
#include "core/game.h"
#ifdef __IPHONEOS__
#include "app/ios.h"
#endif

using namespace kawai;

namespace {

// The Original waits at least this long between updates.
constexpr Uint32 kTickMs = 30;

#ifdef __IPHONEOS__
constexpr bool kPhone = true;
#else
constexpr bool kPhone = false;
bool otherAudioPlaying() { return false; }
#endif

// Where the player's files are: next to the game, or on iOS, where an app
// cannot write there, in the folder that iTunes shows.
std::string dataFolder(const std::string& base) {
    const char* home = kPhone ? SDL_getenv("HOME") : nullptr;
    return home ? std::string(home) + "/Documents/" : base;
}

// Only with touch: what the game remembers by itself. On iOS it is not shown.
std::string memoryFolder(const std::string& base) {
    const char* home = kPhone ? SDL_getenv("HOME") : nullptr;
    return home ? std::string(home) + "/Library/" : base;
}
constexpr char kChoicesFile[] = "choices.txt", kSavedGameFile[] = "saved_game.txt";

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

const Rules& rulesFor(const Settings& settings) { return settings.touch ? kPhoneRules : kOriginalRules; }

Settings readSettings(const std::string& base, const std::string& folder, int argc, char** argv) {
    Settings settings;
    settings.touch = kPhone;
    KeyValues values;
    if (fileExists(folder + "kawai.ini")) values = parseKeyValues(readFile(folder + "kawai.ini"));
    applySettings(values, settings);
    if (!values.count("minutes")) settings.mode.minutes = rulesFor(settings).classicSeconds / 60;
    const std::string choices = memoryFolder(base) + kChoicesFile;
    if (settings.touch && fileExists(choices)) {
        Settings remembered = settings;
        try {
            applySettings(parseKeyValues(readFile(choices)), remembered);
            settings = remembered;
        } catch (const std::exception& e) {
            SDL_Log("%s: %s", choices.c_str(), e.what());
        }
    }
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
        const std::string& folder, const std::string& memory)
        : window_(window), screen_(screen), view_(view), audio_(audio), fixes_(settings.fixes), choice_(settings.mode),
          touch_(settings.touch), rules_(rulesFor(settings)), random_(createRandom(settings)),
          folder_(folder), memory_(memory), record_(loadRecord(folder, rules_.board)),
          name_(settings.name) {
        if (touch_) restoreGame();
    }

    void run() {
        Uint32 last = SDL_GetTicks();
        while (running_) {
            SDL_Event event;
            const Uint32 waited = SDL_GetTicks() - last;
            // Waiting for events keeps an iPod busy: SDL asks iOS for them all the time.
            if (kPhone && waited < kTickMs) SDL_Delay(kTickMs - waited);
            else if (waited < kTickMs && SDL_WaitEventTimeout(&event, static_cast<int>(kTickMs - waited))) handle(event);
            while (SDL_PollEvent(&event)) handle(event);

            const Uint32 elapsed = SDL_GetTicks() - last;
            if (elapsed < kTickMs) continue;
            last += elapsed;
            if (game_ && !paused_) {
                game_->tick(static_cast<int>(elapsed));
                audio_.play(game_->takeSounds());
            }
            if (touch_) {
                // Every Pair ends with Phase::Playing after Phase::Linking.
                if (game_ && game_->phase() != savedPhase_) {
                    if (game_->phase() != Phase::Linking) saveGame();
                    savedPhase_ = game_->phase();
                }
                audio_.holdMusic(otherAudioPlaying());
            }
            audio_.update();
            if (!kPhone || changed()) draw();
        }
    }

private:
    void draw() {
        // Only let the device lock itself while no time is running.
        if (touch_) playing() ? SDL_DisableScreenSaver() : SDL_EnableScreenSaver();
        screen_.begin();
        if (paused_) view_.drawPaused(audioState());
        else if (showRecord_) view_.drawRecord(record_, newRow_, name_.text());
        else if (game_ && touch_) drawTouchedGame();
        else if (game_) view_.drawGame(*game_, hover_);
        else view_.drawTitle(choice_, audioState());
        screen_.present();
    }

    void drawTouchedGame() {
        const auto it = fingers_.find(lastFinger_);
        if (it == fingers_.end() || onMessage()) return view_.drawGame(*game_, std::nullopt);
        view_.drawGame(*game_, view_.cellAt(it->second.at.x, it->second.at.y), it->second.at);
    }

    AudioState audioState() const { return {audio_.soundOn(), audio_.musicOn(), audio_.hasMusic()}; }

    // Whether the picture may differ from the last one. Drawing only then saves
    // most of the battery. Besides events, only ticks of a game change it.
    bool changed() {
        Shown shown;
        if (game_)
            shown = {game_->phase(), game_->remainingSeconds(), game_->score(), game_->lives(), game_->first(), game_->second()};
        const bool same = !handledEvent_ && shown == shown_;
        handledEvent_ = false;
        shown_ = shown;
        return !same;
    }

    void handle(const SDL_Event& event) {
        handledEvent_ = true;
        switch (event.type) {
            // Sent for anything that covers the game, not only the Home button.
            case SDL_APP_WILLENTERBACKGROUND:
                pause();
                fingers_.clear();
                saveGame();
                break;
            case SDL_FINGERDOWN:
            case SDL_FINGERMOTION:
            case SDL_FINGERUP:
                if (touch_) touch(event.tfinger);
                break;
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
            case SDL_MOUSEMOTION: hover_ = view_.cellAt(event.motion.x, event.motion.y); break;
            case SDL_MOUSEBUTTONDOWN:
                if (!touch_) click(event.button);
                break;
            default: break;
        }
    }

    bool onTitle() const { return !game_ && !showRecord_; }
    bool playing() const { return game_ && !paused_ && !onMessage(); }
    bool onMessage() const {
        return game_ && (game_->phase() == Phase::StageCleared || game_->phase() == Phase::GameOver);
    }

    void saveGame() {
        if (touch_ && game_) writeFile(memory_ + kSavedGameFile, formatSavedGame({choice_, random_, game_->state()}));
    }

    void restoreGame() {
        const std::string path = memory_ + kSavedGameFile;
        if (!fileExists(path)) return;
        try {
            const SavedGame saved = parseSavedGame(readFile(path), rules_.board);
            game_.emplace(random_, fixes_, saved.mode.timeLimitSeconds(rules_), saved.game, rules_.board);
            random_ = saved.random;
            choice_ = saved.mode;
            pause();
        } catch (const std::exception& e) {
            SDL_Log("%s: %s", path.c_str(), e.what());
        }
    }

    void rememberChoices() {
        if (touch_)
            writeFile(memory_ + kChoicesFile,
                      formatChoices(choice_, audio_.soundOn(), audio_.musicOn(), name_.text()));
    }

    void pause() {
        if (playing()) paused_ = true;
    }

    // Everything happens when a finger is lifted, so that it can first slide
    // to the right place.
    void touch(const SDL_TouchFingerEvent& event) {
        const SDL_Point at{static_cast<int>(event.x * static_cast<float>(view_.layout().width)),
                           static_cast<int>(event.y * static_cast<float>(view_.layout().height))};
        if (event.type == SDL_FINGERDOWN) {
            fingers_[event.fingerId] = {at, onMessage()};
            lastFinger_ = event.fingerId;
            return;
        }
        const auto it = fingers_.find(event.fingerId);
        if (it == fingers_.end()) return;
        if (event.type == SDL_FINGERMOTION) {
            it->second.at = at;
            return;
        }
        const bool sameScreen = it->second.onMessage == onMessage();
        fingers_.erase(it);
        // A finger that was still choosing a Tile must not dismiss a message.
        if (sameScreen) tap(at);
    }

    void tap(SDL_Point at) {
        if (newRow_) return;  // the keyboard ends the typing
        if (paused_) {
            if (const auto button = view_.pausedButtonAt(at)) press(*button);
        } else if (showRecord_ || onMessage()) {
            proceed();
        } else if (!game_) {
            if (const auto button = view_.titleButtonAt(at)) press(*button);
            else if (view_.clickChoice(at.x, at.y, choice_)) rememberChoices();
        } else if (const auto button = view_.gameButtonAt(at)) {
            press(*button);
        } else if (const auto cell = view_.cellAt(at.x, at.y); cell && game_->board().at(*cell)) {
            game_->click(*cell);
        } else {
            game_->deselect();
        }
    }

    void press(Button button) {
        switch (button) {
            case Button::Play: proceed(); break;
            case Button::Record: showRecord_ = true; break;
            case Button::Sound:
                audio_.toggleSound();
                rememberChoices();
                break;
            case Button::Music:
                audio_.toggleMusic();
                rememberChoices();
                break;
            case Button::Pause: pause(); break;
            case Button::Resume: paused_ = false; break;
            case Button::Leave:
                paused_ = false;
                leaveGame();
                break;
        }
    }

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
            if (!onTitle() || !view_.clickChoice(event.x, event.y, choice_)) proceed();
        } else if (event.button != SDL_BUTTON_LEFT) {
            game_->deselect();
        } else if (const auto cell = view_.cellAt(event.x, event.y)) {
            game_->click(*cell);
        }
    }

    // Start a game, or dismiss what is on screen.
    void proceed() {
        if (showRecord_) closeRecord();
        else if (!game_) game_.emplace(random_, faceColor_, fixes_, choice_.timeLimitSeconds(rules_), rules_);
        else if (game_->phase() == Phase::GameOver) endGame();
        else game_->proceed();
    }

    // The result is saved right away, under the last name used; closeRecord()
    // replaces the name.
    void endGame() {
        const int score = game_->score();
        if (!choice_.entersRecord() || !record_.qualifies(score)) return leaveGame();
        newRow_ = record_.insert(name_.text(), score);
        saveRecord(folder_, rules_.board, record_);
        leaveGame();  // only now, as this also forgets the Saved Game
        showRecord_ = true;
        SDL_StartTextInput();
    }

    void closeRecord() {
        // The touch layout has no room for the table while a name is typed, so
        // it shows the table afterwards.
        const bool stay = touch_ && newRow_;
        if (newRow_) {
            name_.finish();
            record_.rename(*newRow_, name_.text());
            saveRecord(folder_, rules_.board, record_);
            rememberChoices();
            newRow_.reset();
            SDL_StopTextInput();
        }
        showRecord_ = stay;
    }

    void leaveGame() {
        faceColor_ = game_->faceColor();
        game_.reset();
        savedPhase_.reset();
        if (touch_) std::remove((memory_ + kSavedGameFile).c_str());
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
    struct Finger {
        SDL_Point at;
        bool onMessage;  // whether a message was up when it touched down
    };
    using Shown = std::tuple<Phase, int, int, int, std::optional<Point>, std::optional<Point>>;
    Shown shown_;
    bool handledEvent_ = true;
    const bool touch_;
    const Rules rules_;
    std::map<SDL_FingerID, Finger> fingers_;
    SDL_FingerID lastFinger_ = 0;
    bool paused_ = false;
    std::optional<Phase> savedPhase_;
    VbRandom random_;
    int faceColor_ = 0;  // carried from one game to the next
    std::string folder_, memory_;
    Record record_;
    bool showRecord_ = false;
    std::optional<int> newRow_;  // the row whose name is being typed
    NameField name_;             // kept from one game to the next
    std::optional<Game> game_;
    std::optional<Point> hover_;
    bool running_ = true;
};

void run(int argc, char** argv) {
    char* basePath = SDL_GetBasePath();
    const std::string base = basePath ? basePath : "";
    SDL_free(basePath);
    const std::string folder = dataFolder(base);
    const Settings settings = readSettings(base, folder, argc, argv);
    const Layout& layout = settings.touch ? kTouchLayout : kDesktopLayout;

    if (settings.touch) {
        SDL_SetHint(SDL_HINT_ORIENTATIONS, "LandscapeLeft LandscapeRight");
        SDL_SetHint(SDL_HINT_AUDIO_CATEGORY, "ambient");  // do not stop the player's own music
        SDL_SetHint(SDL_HINT_TOUCH_MOUSE_EVENTS, "0");
        SDL_SetHint(SDL_HINT_MOUSE_TOUCH_EVENTS, "1");  // to try it on Windows
    }
    const Libraries libraries;
    const auto window = own(SDL_CreateWindow("Kawai", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
                                             layout.width, layout.height,
                                             kPhone ? SDL_WINDOW_FULLSCREEN | SDL_WINDOW_ALLOW_HIGHDPI
                                                    : SDL_WINDOW_RESIZABLE),
                            "window");
    if (!kPhone) SDL_SetWindowMinimumSize(window.get(), layout.width, layout.height);
    const auto renderer = own(SDL_CreateRenderer(window.get(), -1, 0), "renderer");
    Screen screen(renderer.get(), layout.width, layout.height);

    SDL_StopTextInput();  // only wanted while a name is typed

    View view(renderer.get(), layout, settings.assets, base + "assets/fonts/NotoSans-Bold.ttf",
              parseKeyValues(readFile(base + "assets/lang/vi.ini")));
    Audio audio(settings.assets, settings.sound, settings.music);
    App(window.get(), screen, view, audio, settings, folder, memoryFolder(base)).run();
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
