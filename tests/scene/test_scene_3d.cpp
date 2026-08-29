#include "cg/scene/camera_3d.h"
#include "cg/lighting/point_light.h"
#include "cg/rendering/color.h"
#include "cg/rendering/depth_buffer.h"
#include "cg/scene/mesh_3d.h"
#include "cg/rendering/software_renderer.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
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

void testCubeMeshShape() {
    const Mesh3D cube = makeCubeMesh();
    check(cube.vertices.size() == 24, "cube has four vertices per hard face");
    check(cube.indices.size() == 36, "cube has twelve indexed triangles");
    check(
        std::all_of(
            cube.indices.begin(),
            cube.indices.end(),
            [&](std::uint32_t index) { return index < cube.vertices.size(); }
        ),
        "cube indices are valid"
    );
    check(
        std::all_of(
            cube.vertices.begin(),
            cube.vertices.end(),
            [](const Vertex3D& vertex) {
                return std::abs(vertex.normal.lengthSquared() - 1.0f) < 1e-5f
                    && vertex.position.dot(vertex.normal) > 0.0f;
            }
        ),
        "cube has unit outward normals"
    );
}

void testLightMarkerMeshShape() {
    const Mesh3D marker = makeLightMarkerMesh();
    check(marker.vertices.size() == 6, "light marker has six vertices");
    check(marker.indices.size() == 24, "light marker has eight triangles");
    check(
        std::all_of(
            marker.indices.begin(),
            marker.indices.end(),
            [&](std::uint32_t index) {
                return index < marker.vertices.size();
            }
        ),
        "light marker indices are valid"
    );
}

void testCubeRendersWithDepth() {
    Framebuffer framebuffer(128, 128);
    DepthBuffer depthBuffer(128, 128);
    framebuffer.clear(Colors::DarkNavy);
    depthBuffer.clear();

    const Mesh3D cube = makeCubeMesh();
    const Camera3D camera{
        {0.0f, 0.0f, 5.0f},
        {0.0f, 0.0f, 0.0f}
    };
    SoftwareRenderer renderer;
    RenderSettings settings;
    settings.sampleCount = SampleCount::One;

    renderer.drawMesh3D(
        framebuffer,
        depthBuffer,
        cube,
        Mat4::rotationYDegrees(25.0f) * Mat4::rotationXDegrees(20.0f),
        camera.viewProjectionMatrix(1.0f),
        settings
    );

    int coloredPixelCount = 0;
    float closestDepth = 1.0f;
    for (int y = 0; y < framebuffer.height(); ++y) {
        for (int x = 0; x < framebuffer.width(); ++x) {
            if (framebuffer.getPixel(x, y) != Colors::DarkNavy) {
                ++coloredPixelCount;
                closestDepth = std::min(closestDepth, depthBuffer.get(x, y));
            }
        }
    }

    check(coloredPixelCount > 500, "projected cube covers visible pixels");
    check(closestDepth >= 0.0f && closestDepth < 1.0f, "cube writes valid depth");
}

void testDrawMeshAppliesPointLight() {
    Mesh3D triangle;
    triangle.vertices = {
        {{-0.7f, -0.6f, 0.0f}, {0.6f, 0.6f, 0.6f, 1.0f}},
        {{0.7f, -0.6f, 0.0f}, {0.6f, 0.6f, 0.6f, 1.0f}},
        {{0.0f, 0.7f, 0.0f}, {0.6f, 0.6f, 0.6f, 1.0f}}
    };
    triangle.indices = {0, 1, 2};

    Framebuffer framebuffer(96, 96);
    DepthBuffer depthBuffer(96, 96);
    SoftwareRenderer renderer;
    RenderSettings settings;
    settings.sampleCount = SampleCount::One;
    const Camera3D camera{{0.0f, 0.0f, 5.0f}, {0.0f, 0.0f, 0.0f}};

    const auto renderAndSumRgb = [&](const PointLight& light) {
        framebuffer.clear(Colors::Black);
        depthBuffer.clear();
        LightingContext lighting{
            .pointLight = light,
            .cameraPosition = camera.position()
        };
        lighting.parameters.ambientStrength = 0.0f;
        lighting.parameters.specularStrength = 0.0f;
        renderer.drawMesh3D(
            framebuffer,
            depthBuffer,
            triangle,
            Mat4::identity(),
            camera.viewProjectionMatrix(1.0f),
            settings,
            std::nullopt,
            &lighting
        );

        std::uint64_t rgbSum = 0;
        const std::size_t pixelCount =
            static_cast<std::size_t>(framebuffer.width())
            * static_cast<std::size_t>(framebuffer.height());
        for (std::size_t i = 0; i < pixelCount; ++i) {
            rgbSum += framebuffer.data()[i] & 0x00FFFFFFu;
        }
        return rgbSum;
    };

    const PointLight frontLight{
        .position = {0.0f, 0.0f, 2.0f}
    };
    const PointLight backLight{
        .position = {0.0f, 0.0f, -2.0f}
    };
    check(
        renderAndSumRgb(frontLight) > 0,
        "drawMesh3D lights a triangle facing the point light"
    );
    check(
        renderAndSumRgb(backLight) == 0,
        "drawMesh3D leaves direct diffuse dark behind the triangle"
    );
}

void testCubeCentersInsideViewport() {
    Framebuffer framebuffer(180, 120);
    DepthBuffer depthBuffer(180, 120);
    framebuffer.clear(Colors::DarkNavy);
    depthBuffer.clear();

    const Camera3D camera{{0.0f, 0.0f, 5.0f}, {0.0f, 0.0f, 0.0f}};
    SoftwareRenderer renderer;
    RenderSettings settings;
    settings.sampleCount = SampleCount::One;
    renderer.drawMesh3D(
        framebuffer,
        depthBuffer,
        makeCubeMesh(),
        Mat4::identity(),
        camera.viewProjectionMatrix(1.0f),
        settings,
        RenderViewport{
            .x = 0,
            .y = 0,
            .width = 120,
            .height = 120
        }
    );

    int minColoredX = framebuffer.width();
    int maxColoredX = -1;
    bool wroteIntoInspector = false;
    for (int y = 0; y < framebuffer.height(); ++y) {
        for (int x = 0; x < framebuffer.width(); ++x) {
            if (framebuffer.getPixel(x, y) == Colors::DarkNavy) {
                continue;
            }
            minColoredX = std::min(minColoredX, x);
            maxColoredX = std::max(maxColoredX, x);
            wroteIntoInspector |= x >= 120;
        }
    }

    check(maxColoredX >= 0, "viewport cube is visible");
    check(!wroteIntoInspector, "viewport cube stays outside inspector");
    check(
        std::abs((minColoredX + maxColoredX) - 119) <= 2,
        "cube is horizontally centered in viewport"
    );
}

void testInvalidExplicitViewportDoesNotBecomeFullscreen() {
    Framebuffer framebuffer(64, 64);
    DepthBuffer depthBuffer(64, 64);
    framebuffer.clear(Colors::Black);
    depthBuffer.clear();

    const Camera3D camera{{0.0f, 0.0f, 5.0f}, {0.0f, 0.0f, 0.0f}};
    SoftwareRenderer renderer;
    RenderSettings settings;
    settings.sampleCount = SampleCount::One;
    const MeshRenderStats stats = renderer.drawMesh3D(
        framebuffer,
        depthBuffer,
        makeCubeMesh(),
        Mat4::identity(),
        camera.viewProjectionMatrix(1.0f),
        settings,
        RenderViewport{
            .x = 0,
            .y = 0,
            .width = 0,
            .height = 64
        }
    );

    check(
        stats.rasterizedTriangles == 0,
        "an invalid explicit viewport is rejected"
    );
    check(
        std::all_of(
            framebuffer.data(),
            framebuffer.data()
                + static_cast<std::size_t>(framebuffer.width())
                    * static_cast<std::size_t>(framebuffer.height()),
            [](Pixel pixel) { return pixel == Colors::Black; }
        ),
        "an invalid explicit viewport does not silently become fullscreen"
    );
}

void testTriangleCrossingNearPlaneKeepsVisiblePart() {
    Framebuffer framebuffer(96, 96);
    DepthBuffer depthBuffer(96, 96);
    framebuffer.clear(Colors::Black);
    depthBuffer.clear();

    Mesh3D triangle;
    triangle.vertices = {
        {{-0.6f, -0.5f, -1.0f}, {1.0f, 0.0f, 0.0f, 1.0f}},
        {{0.6f, -0.5f, -1.0f}, {0.0f, 1.0f, 0.0f, 1.0f}},
        {{0.0f, 0.4f, 0.1f}, {0.0f, 0.0f, 1.0f, 1.0f}}
    };
    triangle.indices = {0, 1, 2};

    SoftwareRenderer renderer;
    RenderSettings settings;
    settings.sampleCount = SampleCount::One;
    renderer.drawMesh3D(
        framebuffer,
        depthBuffer,
        triangle,
        Mat4::identity(),
        Mat4::perspectiveDegrees(90.0f, 1.0f, 0.1f, 10.0f),
        settings
    );

    int coloredPixelCount = 0;
    bool depthsAreValid = true;
    for (int y = 0; y < framebuffer.height(); ++y) {
        for (int x = 0; x < framebuffer.width(); ++x) {
            if (framebuffer.getPixel(x, y) == Colors::Black) {
                continue;
            }

            ++coloredPixelCount;
            const float depth = depthBuffer.get(x, y);
            depthsAreValid &= depth >= 0.0f && depth <= 1.0f;
        }
    }

    check(
        coloredPixelCount > 0,
        "near-plane crossing keeps the visible triangle portion"
    );
    check(depthsAreValid, "clipped triangle writes valid depth");

    framebuffer.clear(Colors::Black);
    depthBuffer.clear();
    settings.enableFrustumClipping = false;
    renderer.drawMesh3D(
        framebuffer,
        depthBuffer,
        triangle,
        Mat4::identity(),
        Mat4::perspectiveDegrees(90.0f, 1.0f, 0.1f, 10.0f),
        settings
    );

    int unclippedPixelCount = 0;
    for (int y = 0; y < framebuffer.height(); ++y) {
        for (int x = 0; x < framebuffer.width(); ++x) {
            unclippedPixelCount += framebuffer.getPixel(x, y) != Colors::Black;
        }
    }
    check(
        unclippedPixelCount == 0,
        "disabled full clipping uses safe whole-triangle rejection"
    );
}

void testBackfaceCullingUsesCounterClockwiseMeshWinding() {
    Framebuffer framebuffer(64, 64);
    DepthBuffer depthBuffer(64, 64);
    Mesh3D triangle;
    triangle.vertices = {
        {{-0.6f, -0.6f, 0.5f}, {1.0f, 0.0f, 0.0f, 1.0f}},
        {{0.6f, -0.6f, 0.5f}, {1.0f, 0.0f, 0.0f, 1.0f}},
        {{0.0f, 0.6f, 0.5f}, {1.0f, 0.0f, 0.0f, 1.0f}}
    };

    SoftwareRenderer renderer;
    RenderSettings settings;
    settings.sampleCount = SampleCount::One;
    settings.enableBackfaceCulling = true;

    const auto renderAndCount = [&] {
        framebuffer.clear(Colors::Black);
        depthBuffer.clear();
        renderer.drawMesh3D(
            framebuffer,
            depthBuffer,
            triangle,
            Mat4::identity(),
            Mat4::identity(),
            settings
        );

        int count = 0;
        for (int y = 0; y < framebuffer.height(); ++y) {
            for (int x = 0; x < framebuffer.width(); ++x) {
                count += framebuffer.getPixel(x, y) != Colors::Black;
            }
        }
        return count;
    };

    triangle.indices = {0, 1, 2};
    check(renderAndCount() > 0, "front-facing triangle survives culling");

    triangle.indices = {0, 2, 1};
    check(renderAndCount() == 0, "back-facing triangle is culled");

    settings.enableBackfaceCulling = false;
    check(renderAndCount() > 0, "back face renders when culling is disabled");
}

void testWorldAxesRenderInAxisColors() {
    Framebuffer framebuffer(128, 128);
    DepthBuffer depthBuffer(128, 128);
    framebuffer.clear(Colors::Black);
    depthBuffer.clear();

    const Camera3D camera{{0.0f, 0.0f, 5.0f}, {0.0f, 0.0f, 0.0f}};
    SoftwareRenderer renderer;
    renderer.drawWorldAxes(
        framebuffer,
        depthBuffer,
        camera.viewProjectionMatrix(1.0f),
        2.0f
    );

    int redPixels = 0;
    int greenPixels = 0;
    int bluePixels = 0;
    for (int y = 0; y < framebuffer.height(); ++y) {
        for (int x = 0; x < framebuffer.width(); ++x) {
            const Pixel pixel = framebuffer.getPixel(x, y);
            redPixels += pixel == Colors::Red;
            greenPixels += pixel == Colors::Green;
            bluePixels += pixel == Colors::Blue;
        }
    }

    check(redPixels > 0, "world X axis is red");
    check(greenPixels > 0, "world Y axis is green");
    check(bluePixels > 0, "world Z axis is blue");
}

void testCubeCrossingNearPlaneRemainsFinite() {
    Framebuffer framebuffer(96, 96);
    DepthBuffer depthBuffer(96, 96);
    const Camera3D camera{{0.0f, 0.0f, 0.0f}, {0.0f, 0.0f, -1.0f}};
    SoftwareRenderer renderer;
    RenderSettings settings;
    settings.sampleCount = SampleCount::Four;
    settings.enableBackfaceCulling = false;

    for (float centerZ : {-0.05f, -0.25f, -0.5f, -1.0f, -1.5f}) {
        framebuffer.setSampleCount(SampleCount::Four);
        depthBuffer.setSampleCount(SampleCount::Four);
        framebuffer.clear(Colors::DarkNavy);
        depthBuffer.clear();

        renderer.drawMesh3D(
            framebuffer,
            depthBuffer,
            makeCubeMesh(),
            Mat4::translation(0.0f, 0.0f, centerZ),
            camera.viewProjectionMatrix(1.0f),
            settings
        );
        framebuffer.resolveSamples();

        int visiblePixels = 0;
        bool depthsAreFinite = true;
        for (int y = 0; y < framebuffer.height(); ++y) {
            for (int x = 0; x < framebuffer.width(); ++x) {
                if (framebuffer.getPixel(x, y) == Colors::DarkNavy) {
                    continue;
                }
                ++visiblePixels;
                const float depth = depthBuffer.get(x, y);
                depthsAreFinite &= std::isfinite(depth)
                    && depth >= 0.0f
                    && depth <= 1.0f;
            }
        }

        check(visiblePixels > 0, "near-plane crossing cube remains visible");
        check(depthsAreFinite, "near-plane crossing depths remain finite");
    }
}

} // namespace

int main() {
    testCubeMeshShape();
    testLightMarkerMeshShape();
    testCubeRendersWithDepth();
    testDrawMeshAppliesPointLight();
    testCubeCentersInsideViewport();
    testInvalidExplicitViewportDoesNotBecomeFullscreen();
    testTriangleCrossingNearPlaneKeepsVisiblePart();
    testBackfaceCullingUsesCounterClockwiseMeshWinding();
    testWorldAxesRenderInAxisColors();
    testCubeCrossingNearPlaneRemainsFinite();

    if (failureCount != 0) {
        std::cerr << failureCount << " scene3d test(s) failed\n";
        return 1;
    }

    std::cout << "All Scene3D tests passed\n";
    return 0;
}
