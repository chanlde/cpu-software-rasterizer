#pragma once

#include "cg/math/math_utils.h"
#include "cg/math/vec2.h"
#include "cg/math/vec3.h"

#include <cmath>

/** Row-major 3x3 matrix multiplied by column vectors. */
struct Mat3 {
    float m[3][3]{};

    static Mat3 identity() {
        Mat3 result{};
        result.m[0][0] = 1.0f;
        result.m[1][1] = 1.0f;
        result.m[2][2] = 1.0f;
        return result;
    }

    static Mat3 scale(float sx, float sy) {
        Mat3 result = identity();
        result.m[0][0] = sx;
        result.m[1][1] = sy;
        return result;
    }

    static Mat3 rotationRadians(float angleRadians) {
        Mat3 result = identity();
        const float cosine = std::cos(angleRadians);
        const float sine = std::sin(angleRadians);

        result.m[0][0] = cosine;
        result.m[0][1] = -sine;
        result.m[1][0] = sine;
        result.m[1][1] = cosine;
        return result;
    }

    static Mat3 rotationDegrees(float angleDegrees) {
        return rotationRadians(radians(angleDegrees));
    }

    static Mat3 translation(float tx, float ty) {
        Mat3 result = identity();
        result.m[0][2] = tx;
        result.m[1][2] = ty;
        return result;
    }

    Vec3 operator*(Vec3 value) const {
        return {
            m[0][0] * value.x + m[0][1] * value.y + m[0][2] * value.z,
            m[1][0] * value.x + m[1][1] * value.y + m[1][2] * value.z,
            m[2][0] * value.x + m[2][1] * value.y + m[2][2] * value.z
        };
    }

    Mat3 operator*(const Mat3& other) const {
        Mat3 result{};

        for (int row = 0; row < 3; ++row) {
            for (int column = 0; column < 3; ++column) {
                for (int k = 0; k < 3; ++k) {
                    result.m[row][column] +=
                        m[row][k] * other.m[k][column];
                }
            }
        }

        return result;
    }

    /** Transforms a 2D position. The homogeneous component is 1. */
    Vec2 transformPoint(Vec2 point) const {
        const Vec3 result = (*this) * Vec3{point.x, point.y, 1.0f};

        if (result.z == 0.0f) {
            return {};
        }

        return {result.x / result.z, result.y / result.z};
    }

    /** Transforms a 2D direction. Translation is ignored because w is 0. */
    Vec2 transformVector(Vec2 vector) const {
        const Vec3 result = (*this) * Vec3{vector.x, vector.y, 0.0f};
        return {result.x, result.y};
    }
};
