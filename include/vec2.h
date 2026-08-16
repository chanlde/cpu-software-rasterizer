#pragma once

#include<cmath>



struct Vec2
{
    float  x;
    float  y;

    constexpr Vec2(float xValue = 0.0f,float yValue = 0.0f)
        :x(xValue),y(yValue){}

    constexpr Vec2 operator+(Vec2 other)const{
        return { 
            x+other.x,
            y+other.y
        };
    }

    constexpr Vec2 operator-(Vec2 other)const{
        return { 
            x-other.x,
            y-other.y
        };
    }    

    constexpr Vec2 operator*(float scalar)const{
        return { 
            x * scalar,
            y * scalar
        };
    }

    constexpr Vec2 operator/(float scalar)const{
        return { 
            x / scalar,
            y / scalar
        };
    }

    constexpr float dot(Vec2 other)const{
        return x * other.x + y * other.y; 
    }

    constexpr float cross(Vec2 other)const{
        return x * other.y - y * other.x; 
    }

    constexpr float lengthSquared() const {
        return x * x + y * y;
    }

    float length() const {
        return std::sqrt(lengthSquared());
    }

    Vec2 normalized() const {
        const float len = length();

        if (len == 0.0f) {
            return {0.0f, 0.0f};
        }

        return *this / len;
    }

};
