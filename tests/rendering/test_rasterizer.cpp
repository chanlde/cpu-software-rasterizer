#include "cg/rendering/color.h"
#include "cg/rendering/rasterizer.h"

#include <iostream>
#include <string_view>
#include <type_traits>

namespace {

int failureCount = 0;

void check(bool condition, std::string_view message) {
    if (condition) {
        return;
    }

    std::cerr << "FAILED: " << message << '\n';
    ++failureCount;
}

void testSampleCountRemainsStronglyTyped() {
    static_assert(!std::is_convertible_v<int, SampleCount>);

    Framebuffer framebuffer(2, 2);
    DepthBuffer depthBuffer(2, 2);
    framebuffer.setSampleCount(SampleCount::Sixteen);
    depthBuffer.setSampleCount(SampleCount::Sixteen);

    check(
        framebuffer.sampleCount() == SampleCount::Sixteen,
        "framebuffer keeps the selected sample-count enum"
    );
    check(
        depthBuffer.sampleCount() == SampleCount::Sixteen,
        "depth buffer keeps the selected sample-count enum"
    );
    check(sampleGridWidth(SampleCount::One) == 1, "1 sample uses a 1x1 grid");
    check(sampleGridWidth(SampleCount::Four) == 2, "4 samples use a 2x2 grid");
    check(
        sampleGridWidth(SampleCount::Sixteen) == 4,
        "16 samples use a 4x4 grid"
    );
}

void testTriangleFillsInsideOnly() {
    Framebuffer framebuffer(8, 8);
    framebuffer.clear(Colors::Black);

    drawFilledTriangle(
        framebuffer,
        {1.0f, 1.0f},
        {6.0f, 1.0f},
        {1.0f, 6.0f},
        Colors::Red,
        SampleCount::One
    );

    check(framebuffer.getPixel(2, 2) == Colors::Red, "inside pixel is filled");
    check(framebuffer.getPixel(7, 7) == Colors::Black, "outside pixel is unchanged");
}

void testClockwiseTriangle() {
    Framebuffer framebuffer(8, 8);
    framebuffer.clear(Colors::Black);

    drawFilledTriangle(
        framebuffer,
        {1.0f, 6.0f},
        {6.0f, 1.0f},
        {1.0f, 1.0f},
        Colors::Green,
        SampleCount::One
    );

    check(
        framebuffer.getPixel(2, 2) == Colors::Green,
        "clockwise triangle is filled"
    );
}

void testOnlyEdgePixelsArePartiallyCovered() {
    Framebuffer framebuffer(8, 8);
    framebuffer.clear(Colors::Black);

    drawFilledTriangle(
        framebuffer,
        {1.0f, 1.0f},
        {6.0f, 1.0f},
        {1.0f, 6.0f},
        Colors::Red,
        SampleCount::Four
    );

    check(framebuffer.getPixel(2, 2) == Colors::Red, "interior pixel is fully covered");
    const Pixel edgePixel = framebuffer.getPixel(5, 1);
    check(
        edgePixel != Colors::Black && edgePixel != Colors::Red,
        "edge pixel has fractional coverage"
    );
}

void testDegenerateAndOffscreenTrianglesAreSafe() {
    Framebuffer framebuffer(8, 8);
    framebuffer.clear(Colors::Black);

    drawFilledTriangle(
        framebuffer,
        {1.0f, 1.0f},
        {2.0f, 2.0f},
        {3.0f, 3.0f},
        Colors::Red,
        SampleCount::Sixteen
    );
    drawFilledTriangle(
        framebuffer,
        {-20.0f, -20.0f},
        {-10.0f, -20.0f},
        {-20.0f, -10.0f},
        Colors::Red,
        SampleCount::Sixteen
    );

    for (int y = 0; y < framebuffer.height(); ++y) {
        for (int x = 0; x < framebuffer.width(); ++x) {
            check(
                framebuffer.getPixel(x, y) == Colors::Black,
                "degenerate and offscreen triangles do not write pixels"
            );
        }
    }
}

ScreenVertex makeScreenVertex(Vec2 position, float depth, Vec4 color) {
    return {
        position,
        depth,
        1.0f,
        color
    };
}

void testDepthMakesDrawOrderIrrelevant() {
    Framebuffer framebuffer(8, 8);
    DepthBuffer depthBuffer(8, 8);

    const Vec2 a{1.0f, 1.0f};
    const Vec2 b{6.0f, 1.0f};
    const Vec2 c{1.0f, 6.0f};
    const Vec4 red{1.0f, 0.0f, 0.0f, 1.0f};
    const Vec4 green{0.0f, 1.0f, 0.0f, 1.0f};

    const auto drawNear = [&] {
        drawShadedTriangle(
            framebuffer,
            depthBuffer,
            makeScreenVertex(a, 0.2f, red),
            makeScreenVertex(b, 0.2f, red),
            makeScreenVertex(c, 0.2f, red),
            SampleCount::One
        );
    };
    const auto drawFar = [&] {
        drawShadedTriangle(
            framebuffer,
            depthBuffer,
            makeScreenVertex(a, 0.8f, green),
            makeScreenVertex(b, 0.8f, green),
            makeScreenVertex(c, 0.8f, green),
            SampleCount::One
        );
    };

    framebuffer.clear(Colors::Black);
    depthBuffer.clear();
    drawNear();
    drawFar();
    check(framebuffer.getPixel(2, 2) == Colors::Red, "far triangle cannot cover near");

    framebuffer.clear(Colors::Black);
    depthBuffer.clear();
    drawFar();
    drawNear();
    check(framebuffer.getPixel(2, 2) == Colors::Red, "near triangle covers far");
}

void testMultisamplingDoesNotLeaveSharedEdgeSeams() {
    for (SampleCount sampleCount : {
             SampleCount::Four,
             SampleCount::Sixteen
         }) {
        Framebuffer framebuffer(8, 8);
        DepthBuffer depthBuffer(8, 8);
        framebuffer.setSampleCount(sampleCount);
        depthBuffer.setSampleCount(sampleCount);
        framebuffer.clear(Colors::Black);
        depthBuffer.clear();

        const Vec4 red{1.0f, 0.0f, 0.0f, 1.0f};
        const Vec4 green{0.0f, 1.0f, 0.0f, 1.0f};
        drawShadedTriangle(
            framebuffer,
            depthBuffer,
            makeScreenVertex({1.0f, 1.0f}, 0.5f, red),
            makeScreenVertex({1.0f, 7.0f}, 0.5f, red),
            makeScreenVertex({7.0f, 1.0f}, 0.5f, red),
            sampleCount
        );
        drawShadedTriangle(
            framebuffer,
            depthBuffer,
            makeScreenVertex({7.0f, 1.0f}, 0.5f, green),
            makeScreenVertex({1.0f, 7.0f}, 0.5f, green),
            makeScreenVertex({7.0f, 7.0f}, 0.5f, green),
            sampleCount
        );
        framebuffer.resolveSamples();

        for (int y = 1; y < 7; ++y) {
            for (int x = 1; x < 7; ++x) {
                const Pixel pixel = framebuffer.getPixel(x, y);
                const int redChannel = static_cast<int>((pixel >> 16) & 0xFFu);
                const int greenChannel = static_cast<int>((pixel >> 8) & 0xFFu);
                check(
                    redChannel + greenChannel >= 250,
                    "multisampled shared edge contains no background seam"
                );
            }
        }
    }
}

void testFramebufferPixelOperationsSurviveMultisampleResolve() {
    Framebuffer framebuffer(4, 4);
    framebuffer.setSampleCount(SampleCount::Four);
    framebuffer.clear(Colors::Black);
    framebuffer.fillRect(1, 1, 2, 2, Colors::Amber);
    framebuffer.resolveSamples();

    check(
        framebuffer.getPixel(1, 1) == Colors::Amber,
        "rectangle writes all color samples"
    );
    check(
        framebuffer.getPixel(0, 0) == Colors::Black,
        "rectangle leaves outside samples unchanged"
    );
}

void testNearlyDegenerateShadedTriangleIsRejected() {
    Framebuffer framebuffer(8, 8);
    DepthBuffer depthBuffer(8, 8);
    framebuffer.clear(Colors::Black);
    depthBuffer.clear();

    const Vec4 red{1.0f, 0.0f, 0.0f, 1.0f};
    drawShadedTriangle(
        framebuffer,
        depthBuffer,
        makeScreenVertex({1.0f, 1.0f}, 0.5f, red),
        makeScreenVertex({7.0f, 1.00000001f}, 0.5f, red),
        makeScreenVertex({4.0f, 1.00000002f}, 0.5f, red),
        SampleCount::Four
    );
    framebuffer.resolveSamples();

    for (int y = 0; y < framebuffer.height(); ++y) {
        for (int x = 0; x < framebuffer.width(); ++x) {
            check(
                framebuffer.getPixel(x, y) == Colors::Black,
                "nearly degenerate triangle does not write samples"
            );
        }
    }
}

} // namespace

int main() {
    testSampleCountRemainsStronglyTyped();
    testTriangleFillsInsideOnly();
    testClockwiseTriangle();
    testOnlyEdgePixelsArePartiallyCovered();
    testDegenerateAndOffscreenTrianglesAreSafe();
    testDepthMakesDrawOrderIrrelevant();
    testMultisamplingDoesNotLeaveSharedEdgeSeams();
    testFramebufferPixelOperationsSurviveMultisampleResolve();
    testNearlyDegenerateShadedTriangleIsRejected();

    if (failureCount != 0) {
        std::cerr << failureCount << " rasterizer test(s) failed\n";
        return 1;
    }

    std::cout << "All rasterizer tests passed\n";
    return 0;
}
