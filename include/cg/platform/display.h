#pragma once

#include "cg/rendering/framebuffer.h"

#include <SDL.h>
#include <string>

struct DisplaySize {
    int width = 0;
    int height = 0;
};

class Display {
public:
    Display(int width, int height, const char* title);
    ~Display();

    Display(const Display&) = delete;
    Display& operator=(const Display&) = delete;

    bool valid() const { return window_ != nullptr && texture_ != nullptr; }
    const std::string& error() const { return error_; }

    SDL_Window* window() const { return window_; }
    SDL_Renderer* renderer() const { return renderer_; }

    DisplaySize windowSize() const;

    void drawFramebuffer(const Framebuffer& framebuffer);
    void present();

private:
    bool createTexture(int width, int height);

    SDL_Window* window_ = nullptr;
    SDL_Renderer* renderer_ = nullptr;
    SDL_Texture* texture_ = nullptr;
    int textureWidth_ = 0;
    int textureHeight_ = 0;
    std::string error_;
};
