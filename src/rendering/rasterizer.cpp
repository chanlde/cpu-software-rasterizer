#include "cg/rendering/rasterizer.h"

#include <algorithm>
#include <array>
#include <cassert>
#include <cmath>
#include <cstdint>
#include <vector>

namespace {

/** E(x, y) = a*x + b*y + c for one directed triangle edge. */
struct EdgeEquation {
    float a;
    float b;
    float c;

    float evaluate(float x, float y) const {
        return a * x + b * y + c;
    }

    void reverseSign() {
        a = -a;
        b = -b;
        c = -c;
    }

    /** Largest change of E from the pixel center to any point in the pixel. */
    float pixelRadius() const {
        return 0.5f * (std::abs(a) + std::abs(b));
    }
};

EdgeEquation makeEdgeEquation(Vec2 start, Vec2 end) {
    const float dx = end.x - start.x;
    const float dy = end.y - start.y;

    // Equivalent to (end - start).cross(point - start).
    return {-dy, dx, dy * start.x - dx * start.y};
}

/** Implements the conventional top-left ownership rule for shared edges. */
bool isTopLeftEdge(Vec2 start, Vec2 end) {
    const float dx = end.x - start.x;
    const float dy = end.y - start.y;
    return dy < 0.0f || (dy == 0.0f && dx > 0.0f);
}

bool sampleIsInside(float edgeValue, bool includeOnEdge) {
    return edgeValue > 0.0f || (edgeValue == 0.0f && includeOnEdge);
}

/** 同一屏幕位置相对于三角形三条边的边函数值。 */
struct TriangleEdgeValues {
    float ab = 0.0f;
    float bc = 0.0f;
    float ca = 0.0f;

    TriangleEdgeValues& operator+=(const TriangleEdgeValues& other) {
        ab += other.ab;
        bc += other.bc;
        ca += other.ca;
        return *this;
    }
};

enum class PixelClassification {
    FullyOutside,
    NeedsSampling,
    FullyInside
};

PixelClassification classifyPixel(
    const TriangleEdgeValues& center,
    const TriangleEdgeValues& radius
) {
    const bool fullyInside =
        center.ab >= radius.ab
        && center.bc >= radius.bc
        && center.ca >= radius.ca;
    if (fullyInside) {
        return PixelClassification::FullyInside;
    }

    const bool fullyOutside =
        center.ab < -radius.ab
        || center.bc < -radius.bc
        || center.ca < -radius.ca;
    return fullyOutside
        ? PixelClassification::FullyOutside
        : PixelClassification::NeedsSampling;
}

/** 一个三角形的所有像素共享的 MSAA 网格和插值数据。 */
struct SampleGridSetup {
    int side = 0;
    float areaTwice = 0.0f;
    TriangleEdgeValues firstOffset;
    TriangleEdgeValues stepX;
    TriangleEdgeValues stepY;
    bool includeAB = false;
    bool includeBC = false;
    bool includeCA = false;
    float depthA = 1.0f;
    float depthB = 1.0f;
    float depthC = 1.0f;
};

/** 一个像素完成 MSAA 覆盖测试后产生的掩码、深度和插值数据。 */
struct SampleCoverage {
    std::uint32_t mask = 0;
    std::array<float, 16> depths{};
    int count = 0;
    TriangleEdgeValues edgeSum;

    bool empty() const {
        return count == 0;
    }
};

SampleCoverage evaluateSampleCoverage(
    const SampleGridSetup& grid,
    const TriangleEdgeValues& pixelCenter,
    bool fullyInside
) {
    // 从像素中心移动到规则采样网格的第一个采样点。
    SampleCoverage coverage;
    TriangleEdgeValues sampleRow = pixelCenter;
    sampleRow += grid.firstOffset;
    int sampleIndex = 0;

    for (int sampleY = 0; sampleY < grid.side; ++sampleY) {
        TriangleEdgeValues sample = sampleRow;

        for (int sampleX = 0; sampleX < grid.side; ++sampleX) {
            const bool covered = fullyInside
                || (sampleIsInside(sample.ab, grid.includeAB)
                    && sampleIsInside(sample.bc, grid.includeBC)
                    && sampleIsInside(sample.ca, grid.includeCA));

            if (covered) {
                // 每个 bit 对应一个采样点；同时保存其独立深度。
                coverage.mask |= 1u << sampleIndex;
                ++coverage.count;
                coverage.edgeSum += sample;

                const float alpha = sample.bc / grid.areaTwice;
                const float beta = sample.ca / grid.areaTwice;
                const float gamma = sample.ab / grid.areaTwice;
                coverage.depths[static_cast<std::size_t>(sampleIndex)] =
                    alpha * grid.depthA
                    + beta * grid.depthB
                    + gamma * grid.depthC;
            }

            sample += grid.stepX;
            ++sampleIndex;
        }

        sampleRow += grid.stepY;
    }

    return coverage;
}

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

Pixel colorToPixel(Vec4 color) {
    const auto channel = [](float value) {
        return static_cast<std::uint8_t>(std::lround(
            std::clamp(value, 0.0f, 1.0f) * 255.0f
        ));
    };

    return packArgb(
        channel(color.w),
        channel(color.x),
        channel(color.y),
        channel(color.z)
    );
}

struct ShadedPixel {
    Pixel color = 0;
    bool valid = false;
};

ShadedPixel shadeCoveredSamples(
    const SampleCoverage& coverage,
    float areaTwice,
    const ScreenVertex& a,
    const ScreenVertex& b,
    const ScreenVertex& c,
    const LightingContext* lighting
) {
    if (coverage.empty()) {
        return {};
    }

    // 使用所有已覆盖采样点的平均重心坐标计算一次像素颜色。
    const float inverseCovered = 1.0f / coverage.count;
    const float alpha = coverage.edgeSum.bc * inverseCovered / areaTwice;
    const float beta = coverage.edgeSum.ca * inverseCovered / areaTwice;
    const float gamma = coverage.edgeSum.ab * inverseCovered / areaTwice;
    const float inverseW =
        alpha * a.inverseW
        + beta * b.inverseW
        + gamma * c.inverseW;
    if (inverseW <= 0.0f) {
        return {};
    }

    const Vec4 colorOverW =
        a.colorOverW * alpha
        + b.colorOverW * beta
        + c.colorOverW * gamma;
    Vec4 color = colorOverW / inverseW;

    if (lighting != nullptr) {
        const Vec3 worldPositionOverW =
            a.worldPositionOverW * alpha
            + b.worldPositionOverW * beta
            + c.worldPositionOverW * gamma;
        const Vec3 worldNormalOverW =
            a.worldNormalOverW * alpha
            + b.worldNormalOverW * beta
            + c.worldNormalOverW * gamma;
        color = shadePointLight(
            color,
            worldPositionOverW / inverseW,
            worldNormalOverW / inverseW,
            *lighting
        );
    }

    return {
        colorToPixel(color),
        true
    };
}

} // namespace

PixelBounds clipToFramebuffer(
    const Framebuffer& framebuffer,
    const Aabb& bounds
) {
    PixelBounds pixels{
        static_cast<int>(std::floor(bounds.minX)),
        static_cast<int>(std::ceil(bounds.maxX)),
        static_cast<int>(std::floor(bounds.minY)),
        static_cast<int>(std::ceil(bounds.maxY))
    };

    pixels.minX = std::max(0, pixels.minX);
    pixels.maxX = std::min(framebuffer.width() - 1, pixels.maxX);
    pixels.minY = std::max(0, pixels.minY);
    pixels.maxY = std::min(framebuffer.height() - 1, pixels.maxY);
    return pixels;
}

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

    const int sampleTotal = static_cast<int>(sampleCountValue(sampleCount));
    const int sampleSide = sampleGridWidth(sampleCount);
    if (sampleSide == 0) {
        return;
    }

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
                static_cast<float>(coveredSamples) / sampleTotal;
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
    const Vec2 topLeft{bounds.minX, bounds.minY};
    const Vec2 topRight{bounds.maxX, bounds.minY};
    const Vec2 bottomRight{bounds.maxX, bounds.maxY};
    const Vec2 bottomLeft{bounds.minX, bounds.maxY};

    drawLine(framebuffer, topLeft, topRight, color);
    drawLine(framebuffer, topRight, bottomRight, color);
    drawLine(framebuffer, bottomRight, bottomLeft, color);
    drawLine(framebuffer, bottomLeft, topLeft, color);
}

void drawFilledTriangle(
    Framebuffer& framebuffer,
    Vec2 a,
    Vec2 b,
    Vec2 c,
    Pixel color,
    SampleCount sampleCount
) {
    if (!std::isfinite(a.x) || !std::isfinite(a.y)
        || !std::isfinite(b.x) || !std::isfinite(b.y)
        || !std::isfinite(c.x) || !std::isfinite(c.y)) {
        return;
    }

    EdgeEquation edgeAB = makeEdgeEquation(a, b);
    EdgeEquation edgeBC = makeEdgeEquation(b, c);
    EdgeEquation edgeCA = makeEdgeEquation(c, a);

    const float signedAreaTwice = edgeAB.evaluate(c.x, c.y);
    if (std::abs(signedAreaTwice) < 1e-6f) {
        return;
    }

    // Normalize both clockwise and counter-clockwise triangles so that
    // points inside the triangle always have three non-negative values.
    if (signedAreaTwice < 0.0f) {
        edgeAB.reverseSign();
        edgeBC.reverseSign();
        edgeCA.reverseSign();
    }

    const Aabb bounds{
        std::min({a.x, b.x, c.x}),
        std::min({a.y, b.y, c.y}),
        std::max({a.x, b.x, c.x}),
        std::max({a.y, b.y, c.y})
    };
    const PixelBounds clippedBounds = clipToFramebuffer(framebuffer, bounds);
    if (clippedBounds.empty()) {
        return;
    }

    const int sampleTotal = static_cast<int>(sampleCountValue(sampleCount));
    const int sampleSide = sampleGridWidth(sampleCount);
    if (sampleSide == 0) {
        return;
    }

    const float radiusAB = edgeAB.pixelRadius();
    const float radiusBC = edgeBC.pixelRadius();
    const float radiusCA = edgeCA.pixelRadius();

    const float firstCenterX = static_cast<float>(clippedBounds.minX) + 0.5f;
    const float firstCenterY = static_cast<float>(clippedBounds.minY) + 0.5f;
    float rowAB = edgeAB.evaluate(firstCenterX, firstCenterY);
    float rowBC = edgeBC.evaluate(firstCenterX, firstCenterY);
    float rowCA = edgeCA.evaluate(firstCenterX, firstCenterY);

    const float sampleStep = 1.0f / static_cast<float>(sampleSide);
    const float firstSampleFromCenter = 0.5f * sampleStep - 0.5f;
    const float sampleStartAB =
        (edgeAB.a + edgeAB.b) * firstSampleFromCenter;
    const float sampleStartBC =
        (edgeBC.a + edgeBC.b) * firstSampleFromCenter;
    const float sampleStartCA =
        (edgeCA.a + edgeCA.b) * firstSampleFromCenter;

    const float sampleStepXAB = edgeAB.a * sampleStep;
    const float sampleStepXBC = edgeBC.a * sampleStep;
    const float sampleStepXCA = edgeCA.a * sampleStep;
    const float sampleStepYAB = edgeAB.b * sampleStep;
    const float sampleStepYBC = edgeBC.b * sampleStep;
    const float sampleStepYCA = edgeCA.b * sampleStep;

    const bool opaque = ((color >> 24) & 0xFFu) == 0xFFu;
    const int framebufferWidth = framebuffer.width();
    Pixel* const pixels = framebuffer.data();
    for (int y = clippedBounds.minY; y <= clippedBounds.maxY; ++y) {
        float centerAB = rowAB;
        float centerBC = rowBC;
        float centerCA = rowCA;
        Pixel* const pixelRow = pixels
            + static_cast<std::size_t>(y)
                * static_cast<std::size_t>(framebufferWidth);

        for (int x = clippedBounds.minX; x <= clippedBounds.maxX; ++x) {
            // A linear edge equation has an exact min/max over the pixel
            // square. Most pixels can therefore be accepted or rejected
            // without evaluating any subpixel samples.
            const bool fullyInside =
                centerAB >= radiusAB
                && centerBC >= radiusBC
                && centerCA >= radiusCA;
            const bool fullyOutside =
                centerAB < -radiusAB
                || centerBC < -radiusBC
                || centerCA < -radiusCA;

            if (fullyInside) {
                pixelRow[x] = opaque
                    ? color
                    : blendCoverage(pixelRow[x], color, 1.0f);
            } else if (!fullyOutside) {
                int coveredSamples = 0;
                float sampleRowAB = centerAB + sampleStartAB;
                float sampleRowBC = centerBC + sampleStartBC;
                float sampleRowCA = centerCA + sampleStartCA;

                for (int sampleY = 0; sampleY < sampleSide; ++sampleY) {
                    float sampleAB = sampleRowAB;
                    float sampleBC = sampleRowBC;
                    float sampleCA = sampleRowCA;

                    for (int sampleX = 0; sampleX < sampleSide; ++sampleX) {
                        if (sampleAB >= 0.0f
                            && sampleBC >= 0.0f
                            && sampleCA >= 0.0f) {
                            ++coveredSamples;
                        }

                        sampleAB += sampleStepXAB;
                        sampleBC += sampleStepXBC;
                        sampleCA += sampleStepXCA;
                    }

                    sampleRowAB += sampleStepYAB;
                    sampleRowBC += sampleStepYBC;
                    sampleRowCA += sampleStepYCA;
                }

                if (coveredSamples == sampleTotal && opaque) {
                    pixelRow[x] = color;
                } else if (coveredSamples > 0) {
                    const float coverage =
                        static_cast<float>(coveredSamples)
                        / static_cast<float>(sampleTotal);
                    pixelRow[x] = blendCoverage(pixelRow[x], color, coverage);
                }
            }

            // E(x + 1, y) = E(x, y) + edge.a.
            centerAB += edgeAB.a;
            centerBC += edgeBC.a;
            centerCA += edgeCA.a;
        }

        // E(x, y + 1) = E(x, y) + edge.b.
        rowAB += edgeAB.b;
        rowBC += edgeBC.b;
        rowCA += edgeCA.b;
    }
}

void drawDepthLine(
    Framebuffer& framebuffer,
    DepthBuffer& depthBuffer,
    const ScreenVertex& a,
    const ScreenVertex& b,
    Pixel color
) {
    assert(depthBuffer.sampleCount() == framebuffer.sampleCount());
    if (depthBuffer.sampleCount() != framebuffer.sampleCount()) {
        return;
    }

    const float dx = b.position.x - a.position.x;
    const float dy = b.position.y - a.position.y;
    const int steps = std::max(
        1,
        static_cast<int>(std::ceil(std::max(std::abs(dx), std::abs(dy))))
    );

    for (int step = 0; step <= steps; ++step) {
        const float t = static_cast<float>(step) / steps;
        const int x = static_cast<int>(std::lround(a.position.x + dx * t));
        const int y = static_cast<int>(std::lround(a.position.y + dy * t));
        if (x < 0 || x >= framebuffer.width()
            || y < 0 || y >= framebuffer.height()) {
            continue;
        }

        const float depth = a.depth + (b.depth - a.depth) * t;
        if (depth < 0.0f || depth > 1.0f) {
            continue;
        }

        for (int sample = 0;
             sample < static_cast<int>(sampleCountValue(
                 framebuffer.sampleCount()
             ));
             ++sample) {
            if (depth < depthBuffer.getSample(x, y, sample)) {
                depthBuffer.setSample(x, y, sample, depth);
                framebuffer.putSample(x, y, sample, color);
            }
        }
    }
}

void drawShadedTriangle(
    Framebuffer& framebuffer,
    DepthBuffer& depthBuffer,
    const ScreenVertex& a,
    const ScreenVertex& b,
    const ScreenVertex& c,
    SampleCount sampleCount,
    const LightingContext* lighting
) {
    // Step 1：为三条有向边建立边函数，并计算三角形的带符号面积。
    // 边函数的正负值用于判断一个采样点位于边的哪一侧。
    EdgeEquation edgeAB = makeEdgeEquation(a.position, b.position);
    EdgeEquation edgeBC = makeEdgeEquation(b.position, c.position);
    EdgeEquation edgeCA = makeEdgeEquation(c.position, a.position);

    const float signedAreaTwice = edgeAB.evaluate(
        c.position.x,
        c.position.y
    );
    if (!std::isfinite(signedAreaTwice)
        || std::abs(signedAreaTwice) < 1e-6f) {
        return;
    }

    // Step 2：统一边函数的内部方向，并确定共享边的归属规则。
    // Top-left 规则保证相邻三角形不会重复填充或漏掉公共边。
    const bool reverseWinding = signedAreaTwice < 0.0f;
    if (reverseWinding) {
        edgeAB.reverseSign();
        edgeBC.reverseSign();
        edgeCA.reverseSign();
    }
    const float areaTwice = std::abs(signedAreaTwice);
    const bool includeAB = reverseWinding
        ? isTopLeftEdge(b.position, a.position)
        : isTopLeftEdge(a.position, b.position);
    const bool includeBC = reverseWinding
        ? isTopLeftEdge(c.position, b.position)
        : isTopLeftEdge(b.position, c.position);
    const bool includeCA = reverseWinding
        ? isTopLeftEdge(a.position, c.position)
        : isTopLeftEdge(c.position, a.position);

    // Step 3：计算屏幕包围盒，并裁剪到 framebuffer 的有效范围。
    // 后续只遍历这个矩形，不扫描整个屏幕。
    const Aabb bounds{
        std::min({a.position.x, b.position.x, c.position.x}),
        std::min({a.position.y, b.position.y, c.position.y}),
        std::max({a.position.x, b.position.x, c.position.x}),
        std::max({a.position.y, b.position.y, c.position.y})
    };
    const PixelBounds clippedBounds = clipToFramebuffer(framebuffer, bounds);
    if (clippedBounds.empty()) {
        return;
    }

    // Step 4：确认 MSAA 网格尺寸，并检查颜色、深度缓冲区的
    // 采样数量是否与本次光栅化设置一致。
    const int sampleTotal = static_cast<int>(sampleCountValue(sampleCount));
    const int sampleSide = sampleGridWidth(sampleCount);
    if (sampleSide == 0) {
        return;
    }
    assert(framebuffer.sampleCount() == sampleCount);
    assert(depthBuffer.sampleCount() == sampleCount);
    if (framebuffer.sampleCount() != sampleCount
        || depthBuffer.sampleCount() != sampleCount) {
        return;
    }

    // Step 5：预计算边函数的像素范围和增量。
    // 光栅化时通过加法移动到相邻像素/采样点，避免重复做叉乘。
    const TriangleEdgeValues pixelRadius{
        edgeAB.pixelRadius(),
        edgeBC.pixelRadius(),
        edgeCA.pixelRadius()
    };

    const float firstCenterX = static_cast<float>(clippedBounds.minX) + 0.5f;
    const float firstCenterY = static_cast<float>(clippedBounds.minY) + 0.5f;
    float rowAB = edgeAB.evaluate(firstCenterX, firstCenterY);
    float rowBC = edgeBC.evaluate(firstCenterX, firstCenterY);
    float rowCA = edgeCA.evaluate(firstCenterX, firstCenterY);

    const float sampleStep = 1.0f / static_cast<float>(sampleSide);
    const float firstSampleFromCenter = 0.5f * sampleStep - 0.5f;
    const SampleGridSetup sampleGrid{
        .side = sampleSide,
        .areaTwice = areaTwice,
        .firstOffset = {
            (edgeAB.a + edgeAB.b) * firstSampleFromCenter,
            (edgeBC.a + edgeBC.b) * firstSampleFromCenter,
            (edgeCA.a + edgeCA.b) * firstSampleFromCenter
        },
        .stepX = {
            edgeAB.a * sampleStep,
            edgeBC.a * sampleStep,
            edgeCA.a * sampleStep
        },
        .stepY = {
            edgeAB.b * sampleStep,
            edgeBC.b * sampleStep,
            edgeCA.b * sampleStep
        },
        .includeAB = includeAB,
        .includeBC = includeBC,
        .includeCA = includeCA,
        .depthA = a.depth,
        .depthB = b.depth,
        .depthC = c.depth
    };

    // Step 6：逐行、逐列遍历三角形的屏幕包围盒。
    for (int y = clippedBounds.minY; y <= clippedBounds.maxY; ++y) {
        float centerAB = rowAB;
        float centerBC = rowBC;
        float centerCA = rowCA;

        for (int x = clippedBounds.minX; x <= clippedBounds.maxX; ++x) {
            const TriangleEdgeValues pixelCenter{
                centerAB,
                centerBC,
                centerCA
            };
            const PixelClassification classification =
                classifyPixel(pixelCenter, pixelRadius);

            if (classification != PixelClassification::FullyOutside) {
                // Step 6.1：对边缘像素逐采样测试；完全内部像素直接覆盖。
                const SampleCoverage coverage = evaluateSampleCoverage(
                    sampleGrid,
                    pixelCenter,
                    classification == PixelClassification::FullyInside
                );

                // Step 6.2：用已覆盖采样点的平均位置进行透视正确插值。
                const ShadedPixel shaded = shadeCoveredSamples(
                    coverage,
                    areaTwice,
                    a,
                    b,
                    c,
                    lighting
                );

                if (shaded.valid) {
                    const bool opaque =
                        ((shaded.color >> 24) & 0xFFu) == 0xFFu;

                    // Step 6.3：每个被覆盖采样点独立执行深度测试和写入。
                    for (int sample = 0; sample < sampleTotal; ++sample) {
                        if ((coverage.mask & (1u << sample)) == 0) {
                            continue;
                        }

                        const float depth = coverage.depths[
                            static_cast<std::size_t>(sample)
                        ];
                        if (depth < 0.0f
                            || depth > 1.0f
                            || depth >= depthBuffer.getSample(x, y, sample)) {
                            continue;
                        }

                        depthBuffer.setSample(x, y, sample, depth);
                        framebuffer.putSample(
                            x,
                            y,
                            sample,
                            opaque
                                ? shaded.color
                                : blendCoverage(
                                    framebuffer.getSample(x, y, sample),
                                    shaded.color,
                                    1.0f
                                )
                        );
                    }
                }
            }

            // 移动到右侧相邻像素：E(x + 1, y) = E(x, y) + a。
            centerAB += edgeAB.a;
            centerBC += edgeBC.a;
            centerCA += edgeCA.a;
        }

        // 移动到下一行：E(x, y + 1) = E(x, y) + b。
        rowAB += edgeAB.b;
        rowBC += edgeBC.b;
        rowCA += edgeCA.b;
    }
}
