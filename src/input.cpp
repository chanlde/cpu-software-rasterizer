#include "input.h"

void Input::poll() {
    state_.mouseLeftPressed = false;
    state_.mouseWheelDelta = 0;

    SDL_Event event{};
    while (SDL_PollEvent(&event) != 0) {
        if (event.type == SDL_QUIT) {
            state_.quitRequested = true;
        }

        if (event.type == SDL_KEYDOWN &&
            event.key.keysym.sym == SDLK_ESCAPE) {
            state_.quitRequested = true;
        }

        if (event.type == SDL_MOUSEMOTION) {
            state_.mouseX = event.motion.x;
            state_.mouseY = event.motion.y;
        }

        if (event.type == SDL_MOUSEBUTTONDOWN &&
            event.button.button == SDL_BUTTON_LEFT) {
            state_.mouseLeftPressed = true;
            state_.mouseX = event.button.x;
            state_.mouseY = event.button.y;
        }

        if (event.type == SDL_MOUSEWHEEL) {
            state_.mouseWheelDelta += event.wheel.y;
        }
    }

    const Uint8* keyboard = SDL_GetKeyboardState(nullptr);
    state_.leftHeld = keyboard[SDL_SCANCODE_LEFT] != 0;
    state_.rightHeld = keyboard[SDL_SCANCODE_RIGHT] != 0;
}
