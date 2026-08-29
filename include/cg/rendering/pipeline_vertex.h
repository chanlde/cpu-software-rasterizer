#pragma once

#include "cg/math/vec2.h"
#include "cg/math/vec3.h"
#include "cg/math/vec4.h"

/** A vertex after MVP transformation and before perspective division. */
struct ClipVertex {
    Vec4 position;
    Vec4 color;
    Vec3 worldPosition{};
    Vec3 worldNormal{};
};

/** Data required by the rasterizer after viewport transformation. */
struct ScreenVertex {
    Vec2 position;
    float depth = 1.0f;
    float inverseW = 1.0f;
    Vec4 colorOverW;
    Vec3 worldPositionOverW{};
    Vec3 worldNormalOverW{};
};
