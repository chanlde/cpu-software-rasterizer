#pragma once

#include "framebuffer.h"

#include <SDL.h>
#include <string>

class Display {
public:
    Display(int width, int height, const char* title);
    ~Display();

    Display(const Display&) = delete;
    Display& operator=(const Display&) = delete;

    bool valid() const { return window_ != nullptr && texture_ != nullptr; }
    const std::string& error() const { return error_; }

    void present(const Framebuffer& framebuffer);

private:
    SDL_Window* window_ = nullptr;
    SDL_Renderer* renderer_ = nullptr;
    SDL_Texture* texture_ = nullptr;
    std::string error_;
};
