#pragma once

#include "cg/math/vec3.h"

/** A position-based light used by the teaching renderer. */
struct PointLight {
    Vec3 position{2.0f, 1.5f, 1.5f};
    Vec3 color{1.0f, 1.0f, 1.0f};
    float intensity = 8.0f;
};
