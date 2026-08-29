#pragma once

#include "cg/rendering/pixel.h"

constexpr Pixel argb(
    unsigned char r,
    unsigned char g,
    unsigned char b,
    unsigned char a = 255
) {
    return (static_cast<Pixel>(a) << 24)
         | (static_cast<Pixel>(r) << 16)
         | (static_cast<Pixel>(g) << 8)
         | static_cast<Pixel>(b);
}

namespace Colors {

constexpr Pixel Black = argb(0, 0, 0);
constexpr Pixel White = argb(255, 255, 255);
constexpr Pixel Red   = argb(255, 0, 0);
constexpr Pixel Green = argb(0, 255, 0);
constexpr Pixel Blue  = argb(0, 0, 255);

constexpr Pixel Yellow = argb(255, 255, 0);
constexpr Pixel Cyan   = argb(0, 255, 255);
constexpr Pixel Magenta = argb(255, 0, 255);

constexpr Pixel DarkNavy = argb(13, 20, 38);
constexpr Pixel Amber   = argb(250, 204, 21);

}
