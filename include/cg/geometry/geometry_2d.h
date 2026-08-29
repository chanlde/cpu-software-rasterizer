#pragma once

#include "cg/math/mat3.h"

#include <vector>

using Polygon = std::vector<Vec2>;

struct Aabb {
    float minX = 0.0f;
    float minY = 0.0f;
    float maxX = 0.0f;
    float maxY = 0.0f;
};

struct PixelBounds {
    int minX = 0;
    int maxX = -1;
    int minY = 0;
    int maxY = -1;

    bool empty() const {
        return minX > maxX || minY > maxY;
    }
};

Aabb computeBounds(const Polygon& polygon);
Vec2 polygonCentroid(const Polygon& polygon);

Polygon transformPolygon(const Polygon& polygon, const Mat3& transform);
