#include "cg/platform/display.h"

Display::Display(int width, int height, const char* title) {
    if (SDL_Init(SDL_INIT_VIDEO) != 0) {
        error_ = SDL_GetError();
        return;
    }

    window_ = SDL_CreateWindow(
        title,
        SDL_WINDOWPOS_CENTERED,
        SDL_WINDOWPOS_CENTERED,
        width,
        height,
        SDL_WINDOW_SHOWN
            | SDL_WINDOW_RESIZABLE
            | SDL_WINDOW_ALLOW_HIGHDPI
    );

    if (window_ == nullptr) {
        error_ = SDL_GetError();
        return;
    }

    SDL_SetWindowMinimumSize(window_, 640, 400);

    renderer_ = SDL_CreateRenderer(
        window_,
        -1,
        SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC
    );

    if (renderer_ == nullptr) {
        renderer_ = SDL_CreateRenderer(window_, -1, SDL_RENDERER_SOFTWARE);
    }

    if (renderer_ == nullptr) {
        error_ = SDL_GetError();
        return;
    }

    createTexture(width, height);
}

Display::~Display() {
    if (texture_ != nullptr) {
        SDL_DestroyTexture(texture_);
    }
    if (renderer_ != nullptr) {
        SDL_DestroyRenderer(renderer_);
    }
    if (window_ != nullptr) {
        SDL_DestroyWindow(window_);
    }
    SDL_Quit();
}

bool Display::createTexture(int width, int height) {
    SDL_Texture* replacement = SDL_CreateTexture(
        renderer_,
        SDL_PIXELFORMAT_ARGB8888,
        SDL_TEXTUREACCESS_STREAMING,
        width,
        height
    );
    if (replacement == nullptr) {
        error_ = SDL_GetError();
        return false;
    }

    if (texture_ != nullptr) {
        SDL_DestroyTexture(texture_);
    }
    texture_ = replacement;
    textureWidth_ = width;
    textureHeight_ = height;
    return true;
}

DisplaySize Display::windowSize() const {
    DisplaySize size;
    SDL_GetWindowSize(window_, &size.width, &size.height);
    return size;
}

void Display::drawFramebuffer(const Framebuffer& framebuffer) {
    if ((framebuffer.width() != textureWidth_
            || framebuffer.height() != textureHeight_)
        && !createTexture(framebuffer.width(), framebuffer.height())) {
        return;
    }

    SDL_UpdateTexture(
        texture_,
        nullptr,
        framebuffer.data(),
        framebuffer.pitchBytes()
    );

    SDL_SetRenderDrawColor(renderer_, 0, 0, 0, 255);
    SDL_RenderClear(renderer_);
    SDL_RenderCopy(renderer_, texture_, nullptr, nullptr);
}

void Display::present() {
    SDL_RenderPresent(renderer_);
}
