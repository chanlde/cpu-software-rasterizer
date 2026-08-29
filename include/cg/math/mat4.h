#pragma once

#include "cg/math/math_utils.h"
#include "cg/math/vec4.h"

#include <cmath>

/** Row-major 4x4 matrix multiplied by column vectors. */
struct Mat4 {
    float m[4][4]{};

    static Mat4 identity() {
        Mat4 result{};
        result.m[0][0] = 1.0f;
        result.m[1][1] = 1.0f;
        result.m[2][2] = 1.0f;
        result.m[3][3] = 1.0f;
        return result;
    }

    static Mat4 scale(float sx, float sy, float sz) {
        Mat4 result = identity();
        result.m[0][0] = sx;
        result.m[1][1] = sy;
        result.m[2][2] = sz;
        return result;
    }

    static Mat4 translation(float tx, float ty, float tz) {
        Mat4 result = identity();
        result.m[0][3] = tx;
        result.m[1][3] = ty;
        result.m[2][3] = tz;
        return result;
    }

    /**
     * Builds a right-handed view matrix looking from eye toward target.
     * The resulting camera space looks down -Z.
     */
    static Mat4 lookAt(Vec3 eye, Vec3 target, Vec3 upDirection) {
        constexpr float kDirectionEpsilon = 1e-12f;

        Vec3 forward = target - eye;
        if (forward.lengthSquared() <= kDirectionEpsilon) {
            return identity();
        }
        forward = forward.normalized();

        Vec3 right = forward.cross(upDirection);
        if (right.lengthSquared() <= kDirectionEpsilon) {
            const Vec3 fallbackUp = std::abs(forward.y) < 0.999f
                ? Vec3{0.0f, 1.0f, 0.0f}
                : Vec3{1.0f, 0.0f, 0.0f};
            right = forward.cross(fallbackUp);
        }
        right = right.normalized();

        const Vec3 correctedUp = right.cross(forward);

        Mat4 result = identity();
        result.m[0][0] = right.x;
        result.m[0][1] = right.y;
        result.m[0][2] = right.z;
        result.m[0][3] = -right.dot(eye);

        result.m[1][0] = correctedUp.x;
        result.m[1][1] = correctedUp.y;
        result.m[1][2] = correctedUp.z;
        result.m[1][3] = -correctedUp.dot(eye);

        result.m[2][0] = -forward.x;
        result.m[2][1] = -forward.y;
        result.m[2][2] = -forward.z;
        result.m[2][3] = forward.dot(eye);
        return result;
    }

    static Mat4 rotationXRadians(float angleRadians) {
        Mat4 result = identity();
        const float cosine = std::cos(angleRadians);
        const float sine = std::sin(angleRadians);

        result.m[1][1] = cosine;
        result.m[1][2] = -sine;
        result.m[2][1] = sine;
        result.m[2][2] = cosine;
        return result;
    }

    static Mat4 rotationYRadians(float angleRadians) {
        Mat4 result = identity();
        const float cosine = std::cos(angleRadians);
        const float sine = std::sin(angleRadians);

        result.m[0][0] = cosine;
        result.m[0][2] = sine;
        result.m[2][0] = -sine;
        result.m[2][2] = cosine;
        return result;
    }

    static Mat4 rotationZRadians(float angleRadians) {
        Mat4 result = identity();
        const float cosine = std::cos(angleRadians);
        const float sine = std::sin(angleRadians);

        result.m[0][0] = cosine;
        result.m[0][1] = -sine;
        result.m[1][0] = sine;
        result.m[1][1] = cosine;
        return result;
    }

    static Mat4 rotationXDegrees(float angleDegrees) {
        return rotationXRadians(radians(angleDegrees));
    }

    static Mat4 rotationYDegrees(float angleDegrees) {
        return rotationYRadians(radians(angleDegrees));
    }

    static Mat4 rotationZDegrees(float angleDegrees) {
        return rotationZRadians(radians(angleDegrees));
    }

    /**
     * Creates a right-handed perspective projection.
     *
     * The camera looks down -Z and the resulting NDC depth range is [0, 1].
     * Required inputs: 0 < fovY < pi, aspect > 0 and 0 < near < far.
     */
    static Mat4 perspectiveRadians(
        float fovYRadians,
        float aspectRatio,
        float nearPlane,
        float farPlane
    ) {
        const float focalLength = 1.0f / std::tan(fovYRadians * 0.5f);
        const float depthRange = nearPlane - farPlane;

        Mat4 result{};
        result.m[0][0] = focalLength / aspectRatio;
        result.m[1][1] = focalLength;
        result.m[2][2] = farPlane / depthRange;
        result.m[2][3] = farPlane * nearPlane / depthRange;
        result.m[3][2] = -1.0f;
        return result;
    }

    static Mat4 perspectiveDegrees(
        float fovYDegrees,
        float aspectRatio,
        float nearPlane,
        float farPlane
    ) {
        return perspectiveRadians(
            radians(fovYDegrees),
            aspectRatio,
            nearPlane,
            farPlane
        );
    }

    Vec4 operator*(Vec4 value) const {
        return {
            m[0][0] * value.x + m[0][1] * value.y
                + m[0][2] * value.z + m[0][3] * value.w,
            m[1][0] * value.x + m[1][1] * value.y
                + m[1][2] * value.z + m[1][3] * value.w,
            m[2][0] * value.x + m[2][1] * value.y
                + m[2][2] * value.z + m[2][3] * value.w,
            m[3][0] * value.x + m[3][1] * value.y
                + m[3][2] * value.z + m[3][3] * value.w
        };
    }

    Mat4 operator*(const Mat4& other) const {
        Mat4 result{};

        for (int row = 0; row < 4; ++row) {
            for (int column = 0; column < 4; ++column) {
                for (int k = 0; k < 4; ++k) {
                    result.m[row][column] +=
                        m[row][k] * other.m[k][column];
                }
            }
        }

        return result;
    }

    /** Applies an affine transform to a 3D point (w = 1). */
    Vec3 transformPoint(Vec3 point) const {
        return ((*this) * Vec4{point, 1.0f}).xyz();
    }

    /** Applies an affine transform to a 3D direction (w = 0). */
    Vec3 transformVector(Vec3 vector) const {
        return ((*this) * Vec4{vector, 0.0f}).xyz();
    }
};
