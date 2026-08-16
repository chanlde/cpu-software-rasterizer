#pragma once

#include <SDL.h>

struct InputState {
    bool quitRequested = false;
    bool leftHeld = false;
    bool rightHeld = false;
    bool mouseLeftPressed = false;
    int mouseWheelDelta = 0;
    int mouseX = 0;
    int mouseY = 0;
};

class Input {
public:
    void poll();

    const InputState& state() const { return state_; }

private:
    InputState state_;
};
