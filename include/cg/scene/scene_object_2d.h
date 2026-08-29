#pragma once

#include "cg/geometry/geometry_2d.h"
#include "cg/scene/transform_2d.h"

/** Geometry together with its mutable model transform. */
struct PolygonObject2D {
    Polygon geometry;
    Transform2D transform;
};
