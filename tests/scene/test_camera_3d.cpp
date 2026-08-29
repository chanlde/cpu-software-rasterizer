#include "cg/scene/camera_3d.h"

#include <cmath>
#include <iostream>
#include <string_view>

namespace {

constexpr float kTolerance = 1e-5f;
int failureCount = 0;

void check(bool condition, std::string_view message) {
    if (condition) {
        return;
    }

    std::cerr << "FAILED: " << message << '\n';
    ++failureCount;
}

bool nearlyEqual(float actual, float expected) {
    return std::abs(actual - expected) <= kTolerance;
}

void checkVec3(Vec3 actual, Vec3 expected, std::string_view message) {
    check(
        nearlyEqual(actual.x, expected.x)
            && nearlyEqual(actual.y, expected.y)
            && nearlyEqual(actual.z, expected.z),
        message
    );
}

void testDefaultCameraUsesIdentityView() {
    const Camera3D camera;
    const Vec3 cameraSpace = camera.viewMatrix().transformPoint(
        {1.0f, 2.0f, -3.0f}
    );

    checkVec3(cameraSpace, {1.0f, 2.0f, -3.0f}, "default view is identity");
}

void testViewMovesWorldRelativeToCamera() {
    const Camera3D camera{
        {0.0f, 0.0f, 5.0f},
        {0.0f, 0.0f, 0.0f}
    };

    checkVec3(
        camera.viewMatrix().transformPoint({0.0f, 0.0f, 0.0f}),
        {0.0f, 0.0f, -5.0f},
        "world origin is five units in front of camera"
    );
    checkVec3(
        camera.viewMatrix().transformPoint(camera.position()),
        {0.0f, 0.0f, 0.0f},
        "camera position maps to camera-space origin"
    );
}

void testTranslationPreservesOrientation() {
    Camera3D camera;
    camera.translate({2.0f, 3.0f, 4.0f});

    checkVec3(camera.position(), {2.0f, 3.0f, 4.0f}, "camera moves");
    checkVec3(camera.target(), {2.0f, 3.0f, 3.0f}, "target moves with camera");
    checkVec3(camera.forward(), {0.0f, 0.0f, -1.0f}, "forward is preserved");
}

void testLookPreservesPositionAndTargetDistance() {
    Camera3D camera{
        {0.0f, 0.0f, 5.0f},
        {0.0f, 0.0f, 0.0f}
    };

    camera.look(90.0f, 0.0f);

    checkVec3(camera.position(), {0.0f, 0.0f, 5.0f}, "look keeps position");
    checkVec3(camera.target(), {5.0f, 0.0f, 5.0f}, "yaw turns view right");
    check(
        nearlyEqual((camera.position() - camera.target()).length(), 5.0f),
        "look keeps target distance"
    );
}

void testLookPitchCannotReachPole() {
    Camera3D camera{
        {0.0f, 0.0f, 5.0f},
        {0.0f, 0.0f, 0.0f}
    };

    camera.look(0.0f, 180.0f);

    check(
        std::abs(camera.forward().dot(camera.upDirection())) < 1.0f,
        "look pitch stays away from the up-axis singularity"
    );
}

void testPerspectiveParameters() {
    Camera3D camera;
    check(camera.setPerspective(90.0f, 1.0f, 10.0f), "valid perspective accepted");
    check(!camera.setPerspective(180.0f, 1.0f, 10.0f), "invalid FOV rejected");
    check(!camera.setPerspective(60.0f, 10.0f, 1.0f), "invalid planes rejected");

    const Mat4 projection = camera.projectionMatrix(1.0f);
    const Vec4 nearClip = projection * Vec4{{0.0f, 0.0f, -1.0f}, 1.0f};
    const Vec4 farClip = projection * Vec4{{0.0f, 0.0f, -10.0f}, 1.0f};

    check(nearlyEqual(nearClip.z / nearClip.w, 0.0f), "camera near depth is 0");
    check(nearlyEqual(farClip.z / farClip.w, 1.0f), "camera far depth is 1");
}

} // namespace

int main() {
    testDefaultCameraUsesIdentityView();
    testViewMovesWorldRelativeToCamera();
    testTranslationPreservesOrientation();
    testLookPreservesPositionAndTargetDistance();
    testLookPitchCannotReachPole();
    testPerspectiveParameters();

    if (failureCount != 0) {
        std::cerr << failureCount << " Camera3D test(s) failed\n";
        return 1;
    }

    std::cout << "All Camera3D tests passed\n";
    return 0;
}
