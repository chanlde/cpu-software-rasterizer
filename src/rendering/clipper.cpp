#include "cg/rendering/clipper.h"

#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstdint>

namespace {

enum class ClipPlane : std::uint8_t {
    Left = 1U << 0U,
    Right = 1U << 1U,
    Bottom = 1U << 2U,
    Top = 1U << 3U,
    Near = 1U << 4U,
    Far = 1U << 5U
};

constexpr std::array<ClipPlane, 6> kClipPlanes{
    ClipPlane::Left,
    ClipPlane::Right,
    ClipPlane::Bottom,
    ClipPlane::Top,
    ClipPlane::Near,
    ClipPlane::Far
};

constexpr std::uint8_t planeBit(ClipPlane plane) {
    return static_cast<std::uint8_t>(plane);
}

float signedDistance(Vec4 position, ClipPlane plane) {
    switch (plane) {
    case ClipPlane::Left:
        return position.x + position.w;
    case ClipPlane::Right:
        return position.w - position.x;
    case ClipPlane::Bottom:
        return position.y + position.w;
    case ClipPlane::Top:
        return position.w - position.y;
    case ClipPlane::Near:
        return position.z;
    case ClipPlane::Far:
        return position.w - position.z;
    }

    return -1.0f;
}

std::uint8_t clipCode(Vec4 position) {
    std::uint8_t code = 0;
    for (ClipPlane plane : kClipPlanes) {
        const float distance = signedDistance(position, plane);
        if (!std::isfinite(distance) || distance < 0.0f) {
            code |= planeBit(plane);
        }
    }
    return code;
}

void append(ClippedPolygon& polygon, const ClipVertex& vertex) {
    assert(polygon.count < polygon.vertices.size());
    polygon.vertices[polygon.count++] = vertex;
}

ClipVertex interpolate(
    const ClipVertex& from,
    const ClipVertex& to,
    float fromDistance,
    float toDistance
) {
    const float denominator = fromDistance - toDistance;
    const float t = std::clamp(fromDistance / denominator, 0.0f, 1.0f);
    return {
        from.position + (to.position - from.position) * t,
        from.color + (to.color - from.color) * t,
        from.worldPosition + (to.worldPosition - from.worldPosition) * t,
        from.worldNormal + (to.worldNormal - from.worldNormal) * t
    };
}

ClippedPolygon clipAgainstPlane(
    const ClippedPolygon& input,
    ClipPlane plane
) {
    ClippedPolygon output;
    if (input.count == 0) {
        return output;
    }

    ClipVertex previous = input[input.count - 1];
    float previousDistance = signedDistance(previous.position, plane);
    bool previousInside =
        std::isfinite(previousDistance) && previousDistance >= 0.0f;

    for (std::size_t i = 0; i < input.count; ++i) {
        const ClipVertex current = input[i];
        const float currentDistance = signedDistance(current.position, plane);
        const bool currentInside =
            std::isfinite(currentDistance) && currentDistance >= 0.0f;

        if (previousInside != currentInside
            && std::isfinite(previousDistance)
            && std::isfinite(currentDistance)) {
            append(
                output,
                interpolate(
                    previous,
                    current,
                    previousDistance,
                    currentDistance
                )
            );
        }

        if (currentInside) {
            append(output, current);
        }

        previous = current;
        previousDistance = currentDistance;
        previousInside = currentInside;
    }

    return output;
}

} // namespace

ClippedPolygon clipTriangleToFrustum(
    const ClipVertex& a,
    const ClipVertex& b,
    const ClipVertex& c
) {
    const std::uint8_t codeA = clipCode(a.position);
    const std::uint8_t codeB = clipCode(b.position);
    const std::uint8_t codeC = clipCode(c.position);

    // All three vertices are outside the same plane: trivial rejection.
    if ((codeA & codeB & codeC) != 0) {
        return {};
    }

    ClippedPolygon polygon;
    append(polygon, a);
    append(polygon, b);
    append(polygon, c);

    // All vertices already satisfy all six planes: trivial acceptance.
    if ((codeA | codeB | codeC) == 0) {
        return polygon;
    }

    for (ClipPlane plane : kClipPlanes) {
        polygon = clipAgainstPlane(polygon, plane);
        if (polygon.count < 3) {
            return {};
        }
    }

    return polygon;
}

bool clipLineToFrustum(ClipVertex& start, ClipVertex& end) {
    const std::uint8_t startCode = clipCode(start.position);
    const std::uint8_t endCode = clipCode(end.position);
    if ((startCode & endCode) != 0) {
        return false;
    }
    if ((startCode | endCode) == 0) {
        return true;
    }

    for (ClipPlane plane : kClipPlanes) {
        const float startDistance = signedDistance(start.position, plane);
        const float endDistance = signedDistance(end.position, plane);
        if (!std::isfinite(startDistance) || !std::isfinite(endDistance)) {
            return false;
        }

        const bool startInside = startDistance >= 0.0f;
        const bool endInside = endDistance >= 0.0f;
        if (!startInside && !endInside) {
            return false;
        }
        if (startInside == endInside) {
            continue;
        }

        const ClipVertex intersection = interpolate(
            start,
            end,
            startDistance,
            endDistance
        );
        if (startInside) {
            end = intersection;
        } else {
            start = intersection;
        }
    }

    return true;
}
