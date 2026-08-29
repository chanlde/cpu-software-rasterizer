#include "cg/rendering/clipper.h"

#include <array>
#include <cmath>
#include <iostream>
#include <string_view>

namespace {

int failureCount = 0;

void check(bool condition, std::string_view message) {
    if (condition) {
        return;
    }

    std::cerr << "FAILED: " << message << '\n';
    ++failureCount;
}

bool approximatelyEqual(float a, float b) {
    return std::abs(a - b) < 1e-5f;
}

bool isInsideFrustum(Vec4 position) {
    return position.x >= -position.w
        && position.x <= position.w
        && position.y >= -position.w
        && position.y <= position.w
        && position.z >= 0.0f
        && position.z <= position.w;
}

ClipVertex vertex(Vec4 position, Vec4 color = {1.0f, 1.0f, 1.0f, 1.0f}) {
    return {position, color};
}

ClipVertex attributedVertex(
    Vec4 position,
    Vec3 worldPosition,
    Vec3 worldNormal
) {
    return {
        position,
        {1.0f, 1.0f, 1.0f, 1.0f},
        worldPosition,
        worldNormal
    };
}

void testInsideTrianglePassesUnchanged() {
    const ClippedPolygon clipped = clipTriangleToFrustum(
        vertex({-0.5f, -0.5f, 0.5f, 1.0f}),
        vertex({0.5f, -0.5f, 0.5f, 1.0f}),
        vertex({0.0f, 0.5f, 0.5f, 1.0f})
    );

    check(clipped.count == 3, "inside triangle keeps three vertices");
}

void testTriangleOutsideOnePlaneIsRejected() {
    const ClippedPolygon clipped = clipTriangleToFrustum(
        vertex({-2.0f, -0.5f, 0.5f, 1.0f}),
        vertex({-2.0f, 0.0f, 0.5f, 1.0f}),
        vertex({-2.0f, 0.5f, 0.5f, 1.0f})
    );

    check(clipped.count == 0, "fully left triangle is rejected");
}

void testCrossingEveryPlaneProducesInsideVertices() {
    const std::array<Vec4, 6> outsidePositions{
        Vec4{-2.0f, 0.0f, 0.5f, 1.0f},
        Vec4{2.0f, 0.0f, 0.5f, 1.0f},
        Vec4{0.0f, -2.0f, 0.5f, 1.0f},
        Vec4{0.0f, 2.0f, 0.5f, 1.0f},
        Vec4{0.0f, 0.0f, -0.5f, 1.0f},
        Vec4{0.0f, 0.0f, 2.0f, 1.0f}
    };

    for (Vec4 outsidePosition : outsidePositions) {
        const ClippedPolygon clipped = clipTriangleToFrustum(
            vertex({-0.5f, -0.5f, 0.5f, 1.0f}),
            vertex(outsidePosition),
            vertex({0.5f, 0.5f, 0.5f, 1.0f})
        );

        check(clipped.count == 4, "one outside vertex produces a quad");
        for (std::size_t i = 0; i < clipped.count; ++i) {
            check(
                isInsideFrustum(clipped[i].position),
                "clipped vertex satisfies all six planes"
            );
        }
    }
}

void testNearPlaneClipsAndInterpolatesColor() {
    const Vec4 red{1.0f, 0.0f, 0.0f, 1.0f};
    const Vec4 blue{0.0f, 0.0f, 1.0f, 1.0f};
    const ClippedPolygon clipped = clipTriangleToFrustum(
        vertex({-0.5f, -0.5f, 0.5f, 1.0f}, red),
        vertex({0.5f, -0.5f, -0.5f, 1.0f}, blue),
        vertex({0.0f, 0.5f, 0.5f, 1.0f}, red)
    );

    check(clipped.count == 4, "near-plane crossing produces a quad");

    bool foundInterpolatedIntersection = false;
    for (std::size_t i = 0; i < clipped.count; ++i) {
        const ClipVertex& clippedVertex = clipped[i];
        check(isInsideFrustum(clippedVertex.position), "near vertex is inside");
        if (approximatelyEqual(clippedVertex.position.z, 0.0f)
            && approximatelyEqual(clippedVertex.color.x, 0.5f)
            && approximatelyEqual(clippedVertex.color.z, 0.5f)) {
            foundInterpolatedIntersection = true;
        }
    }

    check(foundInterpolatedIntersection, "intersection color is interpolated");
}

void testClippingInterpolatesLightingAttributes() {
    const ClippedPolygon clipped = clipTriangleToFrustum(
        attributedVertex(
            {-0.5f, -0.5f, 0.5f, 1.0f},
            {0.0f, 0.0f, 0.0f},
            {1.0f, 0.0f, 0.0f}
        ),
        attributedVertex(
            {0.5f, -0.5f, -0.5f, 1.0f},
            {2.0f, 0.0f, 0.0f},
            {0.0f, 1.0f, 0.0f}
        ),
        attributedVertex(
            {0.0f, 0.5f, 0.5f, 1.0f},
            {0.0f, 2.0f, 0.0f},
            {1.0f, 0.0f, 0.0f}
        )
    );

    bool foundInterpolatedAttributes = false;
    for (std::size_t i = 0; i < clipped.count; ++i) {
        const ClipVertex& clippedVertex = clipped[i];
        if (approximatelyEqual(clippedVertex.position.z, 0.0f)
            && approximatelyEqual(clippedVertex.worldPosition.x, 1.0f)
            && approximatelyEqual(clippedVertex.worldPosition.y, 0.0f)
            && approximatelyEqual(clippedVertex.worldNormal.x, 0.5f)
            && approximatelyEqual(clippedVertex.worldNormal.y, 0.5f)) {
            foundInterpolatedAttributes = true;
        }
    }

    check(
        foundInterpolatedAttributes,
        "clipping interpolates world position and normal"
    );
}

void testLineSegmentIsClippedToFrustum() {
    ClipVertex start = vertex({-2.0f, 0.0f, 0.5f, 1.0f});
    ClipVertex end = vertex({0.0f, 0.0f, 0.5f, 1.0f});

    check(clipLineToFrustum(start, end), "crossing line remains visible");
    check(
        approximatelyEqual(start.position.x, -1.0f),
        "line starts at left clipping plane"
    );
    check(isInsideFrustum(start.position), "clipped line start is inside");
    check(isInsideFrustum(end.position), "clipped line end is inside");

    start = vertex({0.0f, 2.0f, 0.5f, 1.0f});
    end = vertex({0.5f, 2.0f, 0.5f, 1.0f});
    check(!clipLineToFrustum(start, end), "fully outside line is rejected");
}

} // namespace

int main() {
    testInsideTrianglePassesUnchanged();
    testTriangleOutsideOnePlaneIsRejected();
    testCrossingEveryPlaneProducesInsideVertices();
    testNearPlaneClipsAndInterpolatesColor();
    testClippingInterpolatesLightingAttributes();
    testLineSegmentIsClippedToFrustum();

    if (failureCount != 0) {
        std::cerr << failureCount << " clipper test(s) failed\n";
        return 1;
    }

    std::cout << "All clipper tests passed\n";
    return 0;
}
