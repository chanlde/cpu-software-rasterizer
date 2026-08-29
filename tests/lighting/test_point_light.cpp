#include "cg/lighting/point_lighting.h"

#include <cmath>
#include <iostream>
#include <string_view>

namespace {

int failureCount = 0;

void check(bool condition, std::string_view message) {
    if (!condition) {
        std::cerr << "FAILED: " << message << '\n';
        ++failureCount;
    }
}

bool approximatelyEqual(float a, float b) {
    return std::abs(a - b) <= 1e-5f;
}

void testSurfaceFacingLightReceivesFullDiffuse() {
    const PointLight light{
        .position = {0.0f, 0.0f, 2.0f},
        .color = {1.0f, 1.0f, 1.0f},
        .intensity = 4.0f
    };
    const Vec4 shaded = shadePointLightDiffuse(
        {0.6f, 0.6f, 0.6f, 1.0f},
        {0.0f, 0.0f, 0.0f},
        {0.0f, 0.0f, 1.0f},
        light
    );

    check(approximatelyEqual(shaded.x, 0.6f), "facing surface keeps red");
    check(approximatelyEqual(shaded.y, 0.6f), "facing surface keeps green");
    check(approximatelyEqual(shaded.z, 0.6f), "facing surface keeps blue");
    check(approximatelyEqual(shaded.w, 1.0f), "lighting preserves alpha");
}

void testSurfacePerpendicularToLightReceivesNoDiffuse() {
    const PointLight light{
        .position = {0.0f, 0.0f, 2.0f}
    };
    const Vec4 shaded = shadePointLightDiffuse(
        {0.6f, 0.6f, 0.6f, 1.0f},
        {0.0f, 0.0f, 0.0f},
        {1.0f, 0.0f, 0.0f},
        light
    );

    check(approximatelyEqual(shaded.x, 0.0f), "perpendicular surface is dark");
    check(approximatelyEqual(shaded.w, 1.0f), "dark surface keeps alpha");
}

void testLightColorAndIntensityScaleAlbedo() {
    const PointLight light{
        .position = {0.0f, 0.0f, 2.0f},
        .color = {1.0f, 0.5f, 0.25f},
        .intensity = 2.0f
    };
    const Vec4 shaded = shadePointLightDiffuse(
        {0.8f, 0.6f, 0.4f, 0.75f},
        {0.0f, 0.0f, 0.0f},
        {0.0f, 0.0f, 1.0f},
        light
    );

    check(approximatelyEqual(shaded.x, 0.4f), "intensity scales red");
    check(approximatelyEqual(shaded.y, 0.15f), "light color scales green");
    check(approximatelyEqual(shaded.z, 0.05f), "light color scales blue");
    check(approximatelyEqual(shaded.w, 0.75f), "colored light preserves alpha");
}

void testInverseSquareDistanceAttenuation() {
    const PointLight light{
        .position = {0.0f, 0.0f, 1.0f},
        .intensity = 1.0f
    };
    const Vec3 nearDiffuse = evaluatePointLightDiffuse(
        {0.0f, 0.0f, 0.0f},
        {0.0f, 0.0f, 1.0f},
        light
    );
    const PointLight farLight{
        .position = {0.0f, 0.0f, 2.0f},
        .intensity = 1.0f
    };
    const Vec3 farDiffuse = evaluatePointLightDiffuse(
        {0.0f, 0.0f, 0.0f},
        {0.0f, 0.0f, 1.0f},
        farLight
    );

    check(approximatelyEqual(nearDiffuse.x, 1.0f), "unit distance keeps intensity");
    check(approximatelyEqual(farDiffuse.x, 0.25f), "double distance gives quarter intensity");
}

void testAmbientKeepsBackFacingSurfaceVisible() {
    LightingContext lighting{
        .pointLight = PointLight{
            .position = {0.0f, 0.0f, -2.0f}
        },
        .cameraPosition = {0.0f, 0.0f, 5.0f}
    };
    lighting.parameters.ambientStrength = 0.2f;
    lighting.parameters.specularStrength = 0.0f;

    const Vec4 shaded = shadePointLight(
        {0.5f, 0.5f, 0.5f, 0.75f},
        {},
        {0.0f, 0.0f, 1.0f},
        lighting
    );

    check(approximatelyEqual(shaded.x, 0.1f), "ambient lights back-facing red");
    check(approximatelyEqual(shaded.y, 0.1f), "ambient lights back-facing green");
    check(approximatelyEqual(shaded.z, 0.1f), "ambient lights back-facing blue");
    check(approximatelyEqual(shaded.w, 0.75f), "ambient preserves alpha");
}

void testBlinnPhongHighlightFacesCameraAndLight() {
    LightingContext lighting{
        .pointLight = PointLight{
            .position = {0.0f, 0.0f, 2.0f},
            .intensity = 4.0f
        },
        .cameraPosition = {0.0f, 0.0f, 5.0f}
    };
    lighting.parameters.ambientStrength = 0.0f;
    lighting.parameters.specularStrength = 0.5f;
    lighting.parameters.shininess = 32.0f;

    const Vec4 shaded = shadePointLight(
        {0.0f, 0.0f, 0.0f, 1.0f},
        {},
        {0.0f, 0.0f, 1.0f},
        lighting
    );

    check(approximatelyEqual(shaded.x, 0.5f), "aligned half-vector produces highlight");
    check(approximatelyEqual(shaded.y, 0.5f), "highlight follows light color");
    check(approximatelyEqual(shaded.z, 0.5f), "highlight is not multiplied by albedo");
}

} // namespace

int main() {
    testSurfaceFacingLightReceivesFullDiffuse();
    testSurfacePerpendicularToLightReceivesNoDiffuse();
    testLightColorAndIntensityScaleAlbedo();
    testInverseSquareDistanceAttenuation();
    testAmbientKeepsBackFacingSurfaceVisible();
    testBlinnPhongHighlightFacesCameraAndLight();
    return failureCount == 0 ? 0 : 1;
}
