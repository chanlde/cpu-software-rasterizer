#include "rasterizer.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

namespace {

void drawLine(Framebuffer& framebuffer, Vec2 a, Vec2 b, Pixel color) {
    const float dx = b.x - a.x;
    const float dy = b.y - a.y;
    const int steps = static_cast<int>(std::ceil(std::max(
        std::abs(dx),
        std::abs(dy)
    )));

    if (steps == 0) {
        framebuffer.putPixel(
            static_cast<int>(std::lround(a.x)),
            static_cast<int>(std::lround(a.y)),
            color
        );
        return;
    }

    for (int step = 0; step <= steps; ++step) {
        const float t = static_cast<float>(step) / steps;
        framebuffer.putPixel(
            static_cast<int>(std::lround(a.x + dx * t)),
            static_cast<int>(std::lround(a.y + dy * t)),
            color
        );
    }
}


/** Packs four 8-bit channels into the framebuffer's ARGB8888 format. */
constexpr Pixel packArgb(
    std::uint8_t a,
    std::uint8_t r,
    std::uint8_t g,
    std::uint8_t b
) {
    return (static_cast<Pixel>(a) << 24)
         | (static_cast<Pixel>(r) << 16)
         | (static_cast<Pixel>(g) << 8)
         | static_cast<Pixel>(b);
}

/** Blends a foreground color according to its fractional pixel coverage. */
Pixel blendCoverage(Pixel background, Pixel foreground, float coverage) {
    coverage = std::clamp(coverage, 0.0f, 1.0f);

    const auto channel = [](Pixel color, int shift) {
        return static_cast<float>((color >> shift) & 0xFFu);
    };

    const float backgroundAlpha = channel(background, 24) / 255.0f;
    const float foregroundAlpha = channel(foreground, 24) / 255.0f;
    const float sourceAlpha = coverage * foregroundAlpha;
    const float outputAlpha =
        sourceAlpha + backgroundAlpha * (1.0f - sourceAlpha);

    const auto mix = [&](int shift) {
        const float source = channel(foreground, shift);
        const float destination = channel(background, shift);
        const float value =
            source * sourceAlpha
            + destination * backgroundAlpha * (1.0f - sourceAlpha);

        return outputAlpha > 0.0f ? value / outputAlpha : 0.0f;
    };

    return packArgb(
        static_cast<std::uint8_t>(std::lround(outputAlpha * 255.0f)),
        static_cast<std::uint8_t>(std::lround(mix(16))),
        static_cast<std::uint8_t>(std::lround(mix(8))),
        static_cast<std::uint8_t>(std::lround(mix(0)))
    );
}

} // namespace

/**
 * Rasterizes a simple polygon using a configurable square sample grid.
 *
 * SampleCount::One, ::Four and ::Sixteen correspond to 1x1, 2x2 and 4x4
 * regular grids. The average number of covered samples is used as the
 * pixel coverage for alpha blending.
 */
void drawFilledPolygon(
    Framebuffer& framebuffer,
    const Polygon& polygon,
    Pixel color,
    SampleCount sampleCount
) {
    if (polygon.size() < 3) {
        return;
    }

    const Aabb bounds = computeBounds(polygon);
    const int minX = std::max(
        0,
        static_cast<int>(std::floor(bounds.minX))
    );
    const int maxX = std::min(
        framebuffer.width() - 1,
        static_cast<int>(std::ceil(bounds.maxX))
    );
    const int minY = std::max(
        0,
        static_cast<int>(std::floor(bounds.minY))
    );
    const int maxY = std::min(
        framebuffer.height() - 1,
        static_cast<int>(std::ceil(bounds.maxY))
    );

    if (minX > maxX || minY > maxY) {
        return;
    }

    const int sampleCountValue = static_cast<int>(sampleCount);
    const int sampleSide = static_cast<int>(std::sqrt(sampleCountValue));

    for (int y = minY; y <= maxY; ++y) {
        // One byte is enough because the largest supported sample count is 16.
        std::vector<std::uint8_t> coveredPixels(
            static_cast<std::size_t>(maxX - minX + 1),
            0
        );

        for (int sampleY = 0; sampleY < sampleSide; ++sampleY) {
            const float yOffset =
                (sampleY + 0.5f) / static_cast<float>(sampleSide);
            const float sampleYPosition = static_cast<float>(y) + yOffset;
            std::vector<float> intersections;
            intersections.reserve(polygon.size());

            // Find where this horizontal sample line crosses polygon edges.
            for (std::size_t i = 0; i < polygon.size(); ++i) {
                const Vec2 a = polygon[i];
                const Vec2 b = polygon[(i + 1) % polygon.size()];

                if ((a.y <= sampleYPosition && b.y > sampleYPosition)
                    || (b.y <= sampleYPosition && a.y > sampleYPosition)) {
                    const float t =
                        (sampleYPosition - a.y) / (b.y - a.y);
                    intersections.push_back(a.x + t * (b.x - a.x));
                }
            }

            std::sort(intersections.begin(), intersections.end());

            // Even-odd pairs describe filled horizontal spans.
            for (std::size_t i = 0; i + 1 < intersections.size(); i += 2) {
                const float left = intersections[i];
                const float right = intersections[i + 1];

                for (int sampleX = 0; sampleX < sampleSide; ++sampleX) {
                    const float xOffset =
                        (sampleX + 0.5f) / static_cast<float>(sampleSide);
                    const int firstX = std::max(
                        minX,
                        static_cast<int>(std::ceil(left - xOffset))
                    );
                    const int endX = std::min(
                        maxX + 1,
                        static_cast<int>(std::ceil(right - xOffset))
                    );

                    for (int x = firstX; x < endX; ++x) {
                        ++coveredPixels[static_cast<std::size_t>(x - minX)];
                    }
                }
            }
        }

        for (int x = minX; x <= maxX; ++x) {
            const int coveredSamples =
                coveredPixels[static_cast<std::size_t>(x - minX)];
            if (coveredSamples == 0) {
                continue;
            }

            const float coverage =
                static_cast<float>(coveredSamples) / sampleCountValue;
            framebuffer.putPixel(
                x,
                y,
                blendCoverage(
                    framebuffer.getPixel(x, y),
                    color,
                    coverage
                )
            );
        }
    }
}

void drawPolygonOutline(
    Framebuffer& framebuffer,
    const Polygon& polygon,
    Pixel color
) {
    if (polygon.size() < 2) {
        return;
    }

    for (std::size_t i = 0; i < polygon.size(); ++i) {
        drawLine(
            framebuffer,
            polygon[i],
            polygon[(i + 1) % polygon.size()],
            color
        );
    }
}

void drawBoundingBox(
    Framebuffer& framebuffer,
    const Aabb& bounds,
    Pixel color
) {
    drawLine(framebuffer, {bounds.minX, bounds.minY}, {bounds.maxX, bounds.minY}, color);
    drawLine(framebuffer, {bounds.maxX, bounds.minY}, {bounds.maxX, bounds.maxY}, color);
    drawLine(framebuffer, {bounds.maxX, bounds.maxY}, {bounds.minX, bounds.maxY}, color);
    drawLine(framebuffer, {bounds.minX, bounds.maxY}, {bounds.minX, bounds.minY}, color);
}
