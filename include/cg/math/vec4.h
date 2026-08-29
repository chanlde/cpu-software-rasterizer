#pragma once

#include "cg/math/vec3.h"

#include <cmath>

struct Vec4 {
    float x;
    float y;
    float z;
    float w;

    constexpr Vec4(
        float xValue = 0.0f,
        float yValue = 0.0f,
        float zValue = 0.0f,
        float wValue = 0.0f
    )
        : x(xValue),
          y(yValue),
          z(zValue),
          w(wValue) {}

    /** Converts a Vec3 to a homogeneous point (w = 1) or direction (w = 0). */
    constexpr Vec4(Vec3 value, float wValue)
        : x(value.x),
          y(value.y),
          z(value.z),
          w(wValue) {}

    constexpr Vec4 operator+(Vec4 other) const {
        return {
            x + other.x,
            y + other.y,
            z + other.z,
            w + other.w
        };
    }

    constexpr Vec4 operator-(Vec4 other) const {
        return {
            x - other.x,
            y - other.y,
            z - other.z,
            w - other.w
        };
    }

    constexpr Vec4 operator*(float scalar) const {
        return {
            x * scalar,
            y * scalar,
            z * scalar,
            w * scalar
        };
    }

    constexpr Vec4 operator/(float scalar) const {
        return {
            x / scalar,
            y / scalar,
            z / scalar,
            w / scalar
        };
    }

    constexpr float dot(Vec4 other) const {
        return x * other.x
             + y * other.y
             + z * other.z
             + w * other.w;
    }

    constexpr float lengthSquared() const {
        return x * x + y * y + z * z + w * w;
    }

    float length() const {
        return std::sqrt(lengthSquared());
    }

    Vec4 normalized() const {
        const float len = length();

        if (len == 0.0f) {
            return {};
        }

        return *this / len;
    }

    /** Returns the first three components without performing perspective division. */
    constexpr Vec3 xyz() const {
        return {x, y, z};
    }
};
