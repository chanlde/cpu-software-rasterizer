#pragma once

#include <cmath>
#include "vec2.h"

constexpr float kPi = 3.14159265358979323846f;

constexpr float radians(float degrees) {
    return degrees * kPi / 180.0f;
}

struct HVec2 {
    float x;
    float y;
    float w;
};

struct Mat3
{
    /* data */
    float m[3][3];

    static Mat3 identity(){
        Mat3 result{};
        result.m[0][0] = 1.0f;
        result.m[1][1] = 1.0f;
        result.m[2][2] = 1.0f;
        return result;
    }

    static Mat3 scale(float sx, float sy){
        Mat3 result = identity();
        result.m[0][0] = sx;
        result.m[1][1] = sy;
    
        return result;
    }

    static Mat3 rotationRadians(float rad) {
        Mat3 result = identity();

        const float c = std::cos(rad);
        const float s = std::sin(rad);

        result.m[0][0] = c;
        result.m[0][1] = -s;
        result.m[1][0] = s;
        result.m[1][1] = c;

        return result;
    }

    static Mat3 rotationDegrees(float degrees) {
        return rotationRadians(radians(degrees));
    }

    static Mat3 translation(float tx, float ty) {
        Mat3 result = identity();
        result.m[0][2] = tx;
        result.m[1][2] = ty;
        return result;
    }

    HVec2 operator*(HVec2 v) const {
        return {
            m[0][0] * v.x + m[0][1] * v.y + m[0][2] * v.w,
            m[1][0] * v.x + m[1][1] * v.y + m[1][2] * v.w,
            m[2][0] * v.x + m[2][1] * v.y + m[2][2] * v.w
        };
    }

       // 矩阵 × 矩阵
    Mat3 operator*(const Mat3& other) const {
        Mat3 result{};

        for (int row = 0; row < 3; ++row) {
            for (int col = 0; col < 3; ++col) {
                for (int k = 0; k < 3; ++k) {
                    result.m[row][col] +=
                        m[row][k] * other.m[k][col];
                }
            }
        }

        return result;
    }

    // 对普通二维点进行变换
    Vec2 transformPoint(Vec2 point) const {
        HVec2 input{point.x, point.y, 1.0f};
        HVec2 result = (*this) * input;

        return {
            result.x / result.w,
            result.y / result.w
        };
    }

};
