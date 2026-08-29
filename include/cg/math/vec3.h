#pragma once

#include <cmath>

struct Vec3 {
    float x;
    float y;
    float z;

    constexpr Vec3(
        float xValue = 0.0f,
        float yValue = 0.0f,
        float zValue = 0.0f
    )
        : x(xValue),
          y(yValue),
          z(zValue) {}

    constexpr Vec3 operator+(Vec3 other) const {
        return {x + other.x, y + other.y, z + other.z};
    }

    constexpr Vec3 operator-(Vec3 other) const {
        return {x - other.x, y - other.y, z - other.z};
    }

    constexpr Vec3 operator*(float scalar) const {
        return {x * scalar, y * scalar, z * scalar};
    }

    constexpr Vec3 operator/(float scalar) const {
        return {x / scalar, y / scalar, z / scalar};
    }

    constexpr float dot(Vec3 other) const {
        return x * other.x + y * other.y + z * other.z;
    }

    constexpr Vec3 cross(Vec3 other) const {
        return {
            y * other.z - z * other.y,
            z * other.x - x * other.z,
            x * other.y - y * other.x
        };
    }

    constexpr float lengthSquared() const {
        return x * x + y * y + z * z;
    }

    float length() const {
        return std::sqrt(lengthSquared());
    }

    Vec3 normalized() const {
        const float len = length();
        if (len == 0.0f) {
            return {};
        }
        return *this / len;
    }
};
