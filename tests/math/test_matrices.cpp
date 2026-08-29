#include "cg/math/mat3.h"
#include "cg/math/mat4.h"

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

void checkVec2(Vec2 actual, Vec2 expected, std::string_view message) {
    check(
        nearlyEqual(actual.x, expected.x)
            && nearlyEqual(actual.y, expected.y),
        message
    );
}

void checkVec3(Vec3 actual, Vec3 expected, std::string_view message) {
    check(
        nearlyEqual(actual.x, expected.x)
            && nearlyEqual(actual.y, expected.y)
            && nearlyEqual(actual.z, expected.z),
        message
    );
}

void testMat3PointAndVector() {
    const Mat3 translation = Mat3::translation(10.0f, 20.0f);

    checkVec2(
        translation.transformPoint({1.0f, 2.0f}),
        {11.0f, 22.0f},
        "Mat3 translation moves a point"
    );
    checkVec2(
        translation.transformVector({1.0f, 2.0f}),
        {1.0f, 2.0f},
        "Mat3 translation does not move a direction"
    );
}

void testMat3Composition() {
    const Mat3 transform =
        Mat3::translation(10.0f, 20.0f)
        * Mat3::rotationDegrees(90.0f)
        * Mat3::scale(2.0f, 2.0f);

    checkVec2(
        transform.transformPoint({1.0f, 0.0f}),
        {10.0f, 22.0f},
        "Mat3 applies rightmost transform first"
    );
}

void testMat4PointAndVector() {
    const Mat4 translation = Mat4::translation(10.0f, 20.0f, 30.0f);

    checkVec3(
        translation.transformPoint({1.0f, 2.0f, 3.0f}),
        {11.0f, 22.0f, 33.0f},
        "Mat4 translation moves a point"
    );
    checkVec3(
        translation.transformVector({1.0f, 2.0f, 3.0f}),
        {1.0f, 2.0f, 3.0f},
        "Mat4 translation does not move a direction"
    );
}

void testMat4Rotations() {
    checkVec3(
        Mat4::rotationXDegrees(90.0f).transformVector({0.0f, 1.0f, 0.0f}),
        {0.0f, 0.0f, 1.0f},
        "Mat4 X rotation"
    );
    checkVec3(
        Mat4::rotationYDegrees(90.0f).transformVector({0.0f, 0.0f, 1.0f}),
        {1.0f, 0.0f, 0.0f},
        "Mat4 Y rotation"
    );
    checkVec3(
        Mat4::rotationZDegrees(90.0f).transformVector({1.0f, 0.0f, 0.0f}),
        {0.0f, 1.0f, 0.0f},
        "Mat4 Z rotation"
    );
}

void testMat4Composition() {
    const Mat4 transform =
        Mat4::translation(10.0f, 20.0f, 30.0f)
        * Mat4::scale(2.0f, 3.0f, 4.0f);

    checkVec3(
        transform.transformPoint({1.0f, 1.0f, 1.0f}),
        {12.0f, 23.0f, 34.0f},
        "Mat4 applies rightmost transform first"
    );
}

void testPerspectiveDepthRange() {
    const Mat4 projection = Mat4::perspectiveDegrees(
        90.0f,
        1.0f,
        1.0f,
        10.0f
    );

    const Vec4 nearClip = projection * Vec4{{0.0f, 0.0f, -1.0f}, 1.0f};
    const Vec4 farClip = projection * Vec4{{0.0f, 0.0f, -10.0f}, 1.0f};
    const Vec4 rightClip = projection * Vec4{{1.0f, 0.0f, -1.0f}, 1.0f};

    check(nearlyEqual(nearClip.z / nearClip.w, 0.0f), "near plane maps to depth 0");
    check(nearlyEqual(farClip.z / farClip.w, 1.0f), "far plane maps to depth 1");
    check(nearlyEqual(rightClip.x / rightClip.w, 1.0f), "horizontal FOV projection");
}

} // namespace

int main() {
    testMat3PointAndVector();
    testMat3Composition();
    testMat4PointAndVector();
    testMat4Rotations();
    testMat4Composition();
    testPerspectiveDepthRange();

    if (failureCount != 0) {
        std::cerr << failureCount << " matrix test(s) failed\n";
        return 1;
    }

    std::cout << "All matrix tests passed\n";
    return 0;
}
