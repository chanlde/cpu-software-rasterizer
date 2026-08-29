#include "cg/scene/camera_3d.h"

#include <algorithm>
#include <cmath>

namespace {

Vec3 rotateAroundAxis(Vec3 value, Vec3 axis, float angleRadians) {
    axis = axis.normalized();
    if (axis.lengthSquared() == 0.0f) {
        return value;
    }

    const float cosine = std::cos(angleRadians);
    const float sine = std::sin(angleRadians);
    return value * cosine
        + axis.cross(value) * sine
        + axis * (axis.dot(value) * (1.0f - cosine));
}

} // namespace

Camera3D::Camera3D(Vec3 position, Vec3 target, Vec3 upDirection)
    : position_(position),
      target_(target),
      upDirection_(upDirection) {}

Mat4 Camera3D::viewMatrix() const {
    return Mat4::lookAt(position_, target_, upDirection_);
}

Mat4 Camera3D::projectionMatrix(float aspectRatio) const {
    return Mat4::perspectiveDegrees(
        fovYDegrees_,
        aspectRatio,
        nearPlane_,
        farPlane_
    );
}

Mat4 Camera3D::viewProjectionMatrix(float aspectRatio) const {
    return projectionMatrix(aspectRatio) * viewMatrix();
}

void Camera3D::translate(Vec3 offset) {
    position_ = position_ + offset;
    target_ = target_ + offset;
}

void Camera3D::look(float yawDegrees, float pitchDegrees) {
    const float targetDistance = (target_ - position_).length();
    if (targetDistance == 0.0f) {
        return;
    }

    Vec3 lookUp = upDirection_.normalized();
    if (lookUp.lengthSquared() == 0.0f) {
        lookUp = {0.0f, 1.0f, 0.0f};
    }

    // Positive yaw turns the view to the camera's right.
    Vec3 newForward = rotateAroundAxis(
        forward(),
        lookUp,
        radians(-yawDegrees)
    );

    const Vec3 lookRight = newForward.cross(lookUp).normalized();
    if (lookRight.lengthSquared() > 0.0f) {
        constexpr float kMaximumPitchDegrees = 89.0f;
        const float currentPitch = std::asin(std::clamp(
            newForward.dot(lookUp),
            -1.0f,
            1.0f
        ));
        const float desiredPitch = std::clamp(
            currentPitch + radians(pitchDegrees),
            radians(-kMaximumPitchDegrees),
            radians(kMaximumPitchDegrees)
        );
        newForward = rotateAroundAxis(
            newForward,
            lookRight,
            desiredPitch - currentPitch
        );
    }

    target_ = position_ + newForward.normalized() * targetDistance;
}

bool Camera3D::setPerspective(
    float fovYDegrees,
    float nearPlane,
    float farPlane
) {
    const bool valid =
        std::isfinite(fovYDegrees)
        && std::isfinite(nearPlane)
        && std::isfinite(farPlane)
        && fovYDegrees > 0.0f
        && fovYDegrees < 180.0f
        && nearPlane > 0.0f
        && farPlane > nearPlane;

    if (!valid) {
        return false;
    }

    fovYDegrees_ = fovYDegrees;
    nearPlane_ = nearPlane;
    farPlane_ = farPlane;
    return true;
}

Vec3 Camera3D::forward() const {
    return (target_ - position_).normalized();
}

Vec3 Camera3D::right() const {
    return forward().cross(upDirection_).normalized();
}
