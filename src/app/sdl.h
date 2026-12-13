#pragma once

#include <SDL.h>
#include <SDL_mixer.h>
#include <SDL_ttf.h>

#include <memory>
#include <stdexcept>
#include <string>

namespace kawai {

struct SdlDeleter {
    void operator()(SDL_Window* p) const { SDL_DestroyWindow(p); }
    void operator()(SDL_Renderer* p) const { SDL_DestroyRenderer(p); }
    void operator()(SDL_Texture* p) const { SDL_DestroyTexture(p); }
    void operator()(SDL_Surface* p) const { SDL_FreeSurface(p); }
    void operator()(TTF_Font* p) const { TTF_CloseFont(p); }
    void operator()(Mix_Chunk* p) const { Mix_FreeChunk(p); }
    void operator()(Mix_Music* p) const { Mix_FreeMusic(p); }
};

template <class T>
using SdlPtr = std::unique_ptr<T, SdlDeleter>;

// Take ownership of what SDL just returned, or throw SDL's error.
template <class T>
SdlPtr<T> own(T* p, const std::string& what) {
    if (!p) throw std::runtime_error(what + ": " + SDL_GetError());
    return SdlPtr<T>(p);
}

inline bool fileExists(const std::string& path) {
    SDL_RWops* file = SDL_RWFromFile(path.c_str(), "rb");
    if (file) SDL_RWclose(file);
    return file != nullptr;
}

// Paths are UTF-8, so files are read through SDL rather than <fstream>.
inline std::string readFile(const std::string& path) {
    std::size_t size = 0;
    void* data = SDL_LoadFile(path.c_str(), &size);
    if (!data) throw std::runtime_error(path + ": " + SDL_GetError());
    std::string text(static_cast<const char*>(data), size);
    SDL_free(data);
    return text;
}

}  // namespace kawai
