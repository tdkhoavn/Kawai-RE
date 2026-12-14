#include "app/screen.h"

#include <algorithm>
#include <cmath>

namespace kawai {

namespace {
constexpr int kMaxMultiple = 4;
}

Screen::Screen(SDL_Renderer* renderer, int width, int height)
    : renderer_(renderer), width_(width), height_(height), frame_(createTarget(1)) {
    // Also makes SDL report the mouse in the coordinates of the frame.
    SDL_RenderSetLogicalSize(renderer, width, height);
}

SdlPtr<SDL_Texture> Screen::createTarget(int multiple) {
    auto texture = own(SDL_CreateTexture(renderer_, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_TARGET,
                                         width_ * multiple, height_ * multiple),
                       "render target");
    SDL_SetTextureBlendMode(texture.get(), SDL_BLENDMODE_NONE);
    return texture;
}

void Screen::begin() { SDL_SetRenderTarget(renderer_, frame_.get()); }

void Screen::present() {
    SDL_SetRenderTarget(renderer_, nullptr);
    int width = 0, height = 0;
    SDL_GetRendererOutputSize(renderer_, &width, &height);
    const double scale = std::min(double(width) / width_, double(height) / height_);
    const int multiple = std::clamp(static_cast<int>(std::ceil(scale)), 1, kMaxMultiple);

    SDL_Texture* source = frame_.get();
    if (multiple > 1) {
        if (multiple != multiple_) {
            enlarged_ = createTarget(multiple);
            multiple_ = multiple;
        }
        SDL_SetTextureScaleMode(source, SDL_ScaleModeNearest);
        SDL_SetRenderTarget(renderer_, enlarged_.get());
        SDL_RenderCopy(renderer_, source, nullptr, nullptr);
        SDL_SetRenderTarget(renderer_, nullptr);
        source = enlarged_.get();
    }
    SDL_SetTextureScaleMode(source, scale == multiple ? SDL_ScaleModeNearest : SDL_ScaleModeLinear);
    SDL_SetRenderDrawColor(renderer_, 0, 0, 0, 255);
    SDL_RenderClear(renderer_);
    SDL_RenderCopy(renderer_, source, nullptr, nullptr);
    SDL_RenderPresent(renderer_);
}

}  // namespace kawai
