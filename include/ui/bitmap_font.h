#pragma once

#include "framebuffer.h"

#include <string_view>

/** Draws a small built-in 5x7 bitmap font into the framebuffer. */
void drawText(
    Framebuffer& framebuffer,
    int x,
    int y,
    std::string_view text,
    Pixel color,
    int scale = 1
);
