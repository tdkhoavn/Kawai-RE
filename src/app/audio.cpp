#include "app/audio.h"

#include <utility>

namespace kawai {

Audio::Audio(const std::string& assets, bool sound, bool music) : soundOn_(sound), musicOn_(music) {
    constexpr std::pair<Sound, int> ids[] = {
        {Sound::Deselect, 201}, {Sound::Select, 202},       {Sound::Match, 203},
        {Sound::Mismatch, 204}, {Sound::StageCleared, 205}, {Sound::NoMoves, 206},
    };
    for (const auto& [id, number] : ids) {
        const std::string path = assets + "/sounds/" + std::to_string(number) + ".wav";
        if (Mix_Chunk* chunk = Mix_LoadWAV(path.c_str())) sounds_[id].reset(chunk);
        else SDL_Log("%s: %s", path.c_str(), Mix_GetError());
    }
    // The Original also contains a song 103 but never plays it.
    for (const int number : {101, 102}) {
        const std::string path = assets + "/music/" + std::to_string(number) + ".mid";
        if (Mix_Music* song = Mix_LoadMUS(path.c_str())) songs_.emplace_back(song);
        else SDL_Log("%s: %s", path.c_str(), Mix_GetError());
    }
}

void Audio::play(const std::vector<Sound>& sounds) {
    if (!soundOn_) return;
    for (const Sound sound : sounds) {
        const auto it = sounds_.find(sound);
        if (it != sounds_.end()) Mix_PlayChannel(-1, it->second.get(), 0);
    }
}

void Audio::update() {
    if (!musicOn_ || songs_.empty() || Mix_PlayingMusic()) return;
    if (Mix_PlayMusic(songs_[nextSong_].get(), 1) != 0) {
        SDL_Log("music: %s", Mix_GetError());
        musicOn_ = false;
    }
    nextSong_ = (nextSong_ + 1) % songs_.size();
}

void Audio::toggleMusic() {
    musicOn_ = !musicOn_;
    if (!musicOn_) Mix_HaltMusic();
}

}  // namespace kawai
