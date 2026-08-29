#pragma once

#include "cg/math/mat3.h"

struct Transform2D {
    Vec2 position{};
    Vec2 pivot{};
    Vec2 scale{1.0f, 1.0f};
    float rotationDegrees = 0.0f;
};

/** Builds a column-vector 2D model matrix from a transform description. */
Mat3 makeTransformMatrix(const Transform2D& transform);

/** Builds a screen-space camera matrix for cursor-centered zooming. */
Mat3 makeCameraMatrix(Vec2 offset, float zoom);
