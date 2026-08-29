#include "cg/math/vec3.h"
#include "cg/math/vec4.h"

#include <cmath>
#include <iostream>
#include <string_view>

namespace {

constexpr float kTolerance = 1e-5f;
int failureCount = 0;

void check(bool condition, std::string_view message) {
    if (!condition) {
        std::cerr << "FAILED: " << message << '\n';
        ++failureCount;
    }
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

void testVec3ProductsAndNormalization() {
    const Vec3 xAxis{1.0f, 0.0f, 0.0f};
    const Vec3 yAxis{0.0f, 1.0f, 0.0f};
    check(nearlyEqual(xAxis.dot(yAxis), 0.0f), "Vec3 dot product");
    checkVec3(
        xAxis.cross(yAxis),
        {0.0f, 0.0f, 1.0f},
        "Vec3 cross product"
    );
    checkVec3(
        Vec3{3.0f, 4.0f, 0.0f}.normalized(),
        {0.6f, 0.8f, 0.0f},
        "Vec3 normalization"
    );
    checkVec3(Vec3{}.normalized(), {}, "zero Vec3 normalization is safe");
}

void testVec4HomogeneousConversion() {
    const Vec3 point{2.0f, 3.0f, 4.0f};
    const Vec4 homogeneousPoint{point, 1.0f};
    const Vec4 homogeneousVector{point, 0.0f};

    checkVec3(
        homogeneousPoint.xyz(),
        point,
        "Vec4 preserves xyz components"
    );
    check(nearlyEqual(homogeneousPoint.w, 1.0f), "point uses homogeneous w=1");
    check(nearlyEqual(homogeneousVector.w, 0.0f), "direction uses homogeneous w=0");
    check(
        nearlyEqual(
            Vec4{1.0f, 2.0f, 3.0f, 4.0f}.dot(
                {2.0f, 0.0f, 1.0f, 0.0f}
            ),
            5.0f
        ),
        "Vec4 dot product"
    );
}

} // namespace

int main() {
    testVec3ProductsAndNormalization();
    testVec4HomogeneousConversion();

    if (failureCount != 0) {
        std::cerr << failureCount << " vector test(s) failed\n";
        return 1;
    }

    std::cout << "All 3D vector tests passed\n";
    return 0;
}
