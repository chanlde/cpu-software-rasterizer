#include "cg/platform/input.h"

void Input::poll(const EventHandler& eventHandler) {
    state_.mouseLeftPressed = false;
    state_.mouseWheelDelta = 0;
    state_.mouseDeltaX = 0;
    state_.mouseDeltaY = 0;

    SDL_Event event{};
    while (SDL_PollEvent(&event) != 0) {
        if (eventHandler) {
            eventHandler(event);
        }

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
            state_.mouseDeltaX += event.motion.xrel;
            state_.mouseDeltaY += event.motion.yrel;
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
    state_.moveForwardHeld = keyboard[SDL_SCANCODE_W] != 0;
    state_.moveBackwardHeld = keyboard[SDL_SCANCODE_S] != 0;
    state_.moveLeftHeld = keyboard[SDL_SCANCODE_A] != 0;
    state_.moveRightHeld = keyboard[SDL_SCANCODE_D] != 0;
    state_.spaceHeld = keyboard[SDL_SCANCODE_SPACE] != 0;

    const Uint32 mouseButtons = SDL_GetMouseState(
        &state_.mouseX,
        &state_.mouseY
    );
    state_.mouseLeftHeld =
        (mouseButtons & SDL_BUTTON(SDL_BUTTON_LEFT)) != 0;
    state_.mouseMiddleHeld =
        (mouseButtons & SDL_BUTTON(SDL_BUTTON_MIDDLE)) != 0;
    state_.mouseRightHeld =
        (mouseButtons & SDL_BUTTON(SDL_BUTTON_RIGHT)) != 0;
}
