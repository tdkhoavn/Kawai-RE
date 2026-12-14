#pragma once

#include "app/sdl.h"

namespace kawai {

// Scales the game to the window, as large as fits without distortion. A frame
// is drawn at its own size, enlarged to the next whole multiple with hard
// pixel edges, then shrunk smoothly to fit. This stays much sharper than
// smoothing the small picture directly.
class Screen {
public:
    Screen(SDL_Renderer* renderer, int width, int height);

    // Draw between these two calls.
    void begin();
    void present();

private:
    SdlPtr<SDL_Texture> createTarget(int multiple);

    SDL_Renderer* renderer_;
    int width_, height_;
    SdlPtr<SDL_Texture> frame_, enlarged_;
    int multiple_ = 1;  // size of enlarged_
};

}  // namespace kawai
