#pragma once

#include "cg/math/mat3.h"
#include "cg/config/settings.h"

/** Mutable 2D camera state and camera-specific behavior. */
class Camera2D {
public:
    void zoomAt(
        Vec2 screenPoint,
        int wheelSteps,
        const CameraSettings& settings
    );

    Mat3 matrix() const;

    /** Moves the viewport by a screen-space mouse drag delta. */
    void panBy(Vec2 screenDelta) { offset_ = offset_ + screenDelta; }

    void reset() {
        offset_ = {};
        zoom_ = 1.0f;
    }

    Vec2 offset() const { return offset_; }
    float zoom() const { return zoom_; }

private:
    Vec2 offset_{};
    float zoom_ = 1.0f;
};
