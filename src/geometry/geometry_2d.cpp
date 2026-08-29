#include "cg/geometry/geometry_2d.h"

#include <algorithm>
#include <cmath>
#include <limits>

Aabb computeBounds(const Polygon& polygon) {
    if (polygon.empty()) {
        return {};
    }

    Aabb bounds{
        std::numeric_limits<float>::max(),
        std::numeric_limits<float>::max(),
        std::numeric_limits<float>::lowest(),
        std::numeric_limits<float>::lowest()
    };

    for (const Vec2& point : polygon) {
        bounds.minX = std::min(bounds.minX, point.x);
        bounds.minY = std::min(bounds.minY, point.y);
        bounds.maxX = std::max(bounds.maxX, point.x);
        bounds.maxY = std::max(bounds.maxY, point.y);
    }

    return bounds;
}

Vec2 polygonCentroid(const Polygon& polygon) {
    if (polygon.empty()) {
        return {};
    }

    // Shoelace formula: valid for any simple polygon in vertex order.
    double areaTwice = 0.0;
    double centroidX = 0.0;
    double centroidY = 0.0;

    for (std::size_t i = 0; i < polygon.size(); ++i) {
        const Vec2& a = polygon[i];
        const Vec2& b = polygon[(i + 1) % polygon.size()];
        const double cross = static_cast<double>(a.x) * b.y
                           - static_cast<double>(a.y) * b.x;

        areaTwice += cross;
        centroidX += (static_cast<double>(a.x) + b.x) * cross;
        centroidY += (static_cast<double>(a.y) + b.y) * cross;
    }

    if (std::abs(areaTwice) < 1e-8) {
        // Degenerate polygon: use the average of its vertices as a fallback.
        Vec2 average{};
        for (const Vec2& point : polygon) {
            average = average + point;
        }
        return average / static_cast<float>(polygon.size());
    }

    return {
        static_cast<float>(centroidX / (3.0 * areaTwice)),
        static_cast<float>(centroidY / (3.0 * areaTwice))
    };
}

Polygon transformPolygon(const Polygon& polygon, const Mat3& transform) {
    Polygon result;
    result.reserve(polygon.size());

    for (const Vec2& point : polygon) {
        result.push_back(transform.transformPoint(point));
    }

    return result;
}
