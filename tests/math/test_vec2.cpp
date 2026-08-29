#include "cg/math/vec2.h"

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

void testDefaultConstruction() {
    const Vec2 value;
    checkVec2(value, {0.0f, 0.0f}, "default vector is zero");
}

void testArithmetic() {
    const Vec2 a{2.0f, 4.0f};
    const Vec2 b{1.0f, 3.0f};

    checkVec2(a + b, {3.0f, 7.0f}, "vector addition");
    checkVec2(a - b, {1.0f, 1.0f}, "vector subtraction");
    checkVec2(a * 2.0f, {4.0f, 8.0f}, "scalar multiplication");
    checkVec2(a / 2.0f, {1.0f, 2.0f}, "scalar division");
}

void testVectorProducts() {
    const Vec2 xAxis{1.0f, 0.0f};
    const Vec2 yAxis{0.0f, 1.0f};

    check(nearlyEqual(xAxis.dot(yAxis), 0.0f), "perpendicular dot product");
    check(nearlyEqual(xAxis.cross(yAxis), 1.0f), "counter-clockwise cross product");
    check(nearlyEqual(yAxis.cross(xAxis), -1.0f), "clockwise cross product");
}

void testLengthAndNormalization() {
    const Vec2 value{3.0f, 4.0f};

    check(nearlyEqual(value.lengthSquared(), 25.0f), "squared length");
    check(nearlyEqual(value.length(), 5.0f), "vector length");
    checkVec2(value.normalized(), {0.6f, 0.8f}, "normalization");
    check(
        nearlyEqual(value.normalized().length(), 1.0f),
        "normalized vector has unit length"
    );
}

void testZeroNormalization() {
    const Vec2 zero;
    checkVec2(zero.normalized(), {0.0f, 0.0f}, "zero normalization is safe");
}

} // namespace

int main() {
    testDefaultConstruction();
    testArithmetic();
    testVectorProducts();
    testLengthAndNormalization();
    testZeroNormalization();

    if (failureCount != 0) {
        std::cerr << failureCount << " Vec2 test(s) failed\n";
        return 1;
    }

    std::cout << "All Vec2 tests passed\n";
    return 0;
}
