#pragma once

#include "cg/math/mat4.h"
#include "cg/math/vec3.h"

/**
 * Mutable state for a right-handed perspective camera looking down -Z in
 * camera space. The framebuffer supplies the aspect ratio when requested.
 */
class Camera3D {
public:
    Camera3D() = default;
    Camera3D(
        Vec3 position,
        Vec3 target,
        Vec3 upDirection = {0.0f, 1.0f, 0.0f}
    );

    Mat4 viewMatrix() const;
    Mat4 projectionMatrix(float aspectRatio) const;
    Mat4 viewProjectionMatrix(float aspectRatio) const;

    /** Moves the camera and its target together without changing orientation. */
    void translate(Vec3 offset);

    /** Rotates the view direction without moving the camera position. */
    void look(float yawDegrees, float pitchDegrees);

    void setPosition(Vec3 position) { position_ = position; }
    void setTarget(Vec3 target) { target_ = target; }
    void setUpDirection(Vec3 upDirection) { upDirection_ = upDirection; }

    /** Updates lens parameters only when all values form a valid perspective. */
    bool setPerspective(
        float fovYDegrees,
        float nearPlane,
        float farPlane
    );

    Vec3 position() const { return position_; }
    Vec3 target() const { return target_; }
    Vec3 upDirection() const { return upDirection_; }
    Vec3 forward() const;
    Vec3 right() const;

    float fovYDegrees() const { return fovYDegrees_; }
    float nearPlane() const { return nearPlane_; }
    float farPlane() const { return farPlane_; }

private:
    Vec3 position_{};
    Vec3 target_{0.0f, 0.0f, -1.0f};
    Vec3 upDirection_{0.0f, 1.0f, 0.0f};

    float fovYDegrees_ = 60.0f;
    float nearPlane_ = 0.1f;
    float farPlane_ = 100.0f;
};
