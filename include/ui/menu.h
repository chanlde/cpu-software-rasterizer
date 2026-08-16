#pragma once

#include "framebuffer.h"
#include "input.h"
#include "settings.h"

class MenuBar {
public:
    /** Processes a click and updates the shared render settings. */
    void handleInput(const InputState& input, RenderSettings& settings);

    /** Draws the menu bar on top of the current framebuffer contents. */
    void draw(Framebuffer& framebuffer, const RenderSettings& settings) const;

    static constexpr int height = 32;
};
