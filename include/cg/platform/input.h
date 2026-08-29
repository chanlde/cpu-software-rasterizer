#pragma once

#include <SDL.h>
#include <functional>

struct InputState {
    bool quitRequested = false;
    bool leftHeld = false;
    bool rightHeld = false;
    bool moveForwardHeld = false;
    bool moveBackwardHeld = false;
    bool moveLeftHeld = false;
    bool moveRightHeld = false;
    bool mouseLeftPressed = false;
    bool mouseLeftHeld = false;
    bool mouseMiddleHeld = false;
    bool mouseRightHeld = false;
    bool spaceHeld = false;
    int mouseWheelDelta = 0;
    int mouseX = 0;
    int mouseY = 0;
    int mouseDeltaX = 0;
    int mouseDeltaY = 0;
};

class Input {
public:
    using EventHandler = std::function<void(const SDL_Event&)>;

    void poll(const EventHandler& eventHandler = {});

    const InputState& state() const { return state_; }

private:
    InputState state_;
};
