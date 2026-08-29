#pragma once

#include "cg/math/mat4.h"

struct Transform3D {
    Vec3 position{};
    Vec3 rotationDegrees{};
    Vec3 scale{1.0f, 1.0f, 1.0f};
};

/** Builds T * Rz * Ry * Rx * S for column-vector transforms. */
Mat4 makeTransformMatrix(const Transform3D& transform);
