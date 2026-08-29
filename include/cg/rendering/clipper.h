#pragma once

#include "cg/rendering/pipeline_vertex.h"

#include <array>
#include <cstddef>

/**
 * Ordered convex polygon produced by clipping one triangle to the frustum.
 * A triangle clipped by six planes can gain at most one vertex per plane.
 */
struct ClippedPolygon {
    static constexpr std::size_t kCapacity = 9;

    std::array<ClipVertex, kCapacity> vertices{};
    std::size_t count = 0;

    const ClipVertex& operator[](std::size_t index) const {
        return vertices[index];
    }
};

/** Clips one triangle against -w<=x,y<=w and 0<=z<=w. */
ClippedPolygon clipTriangleToFrustum(
    const ClipVertex& a,
    const ClipVertex& b,
    const ClipVertex& c
);

/** Clips a line segment in place against the same six frustum planes. */
bool clipLineToFrustum(ClipVertex& start, ClipVertex& end);
