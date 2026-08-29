#pragma once

#include "cg/math/vec3.h"
#include "cg/math/vec4.h"

/** Vertex data stored by a mesh before the 3D transform pipeline. */
struct Vertex3D {
    Vec3 position;
    Vec4 color;
    Vec3 normal{};
};
