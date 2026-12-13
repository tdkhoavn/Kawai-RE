#pragma once

#include <map>
#include <string>
#include <vector>

#include "app/sdl.h"
#include "core/game.h"

namespace kawai {

// Sound effects and music. Missing files or a missing sound card only mean
// silence. Must be destroyed before Mix_CloseAudio.
class Audio {
public:
    Audio(const std::string& assets, bool sound, bool music);

    void play(const std::vector<Sound>& sounds);
    // Start the next song when one ends. Call regularly.
    void update();
    void toggleSound() { soundOn_ = !soundOn_; }
    void toggleMusic();

private:
    bool soundOn_, musicOn_;
    std::map<Sound, SdlPtr<Mix_Chunk>> sounds_;
    std::vector<SdlPtr<Mix_Music>> songs_;
    std::size_t nextSong_ = 0;
};

}  // namespace kawai
