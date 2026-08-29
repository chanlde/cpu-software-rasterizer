#include "cg/scene/camera_2d.h"

#include "cg/scene/transform_2d.h"

#include <algorithm>
#include <cmath>

void Camera2D::zoomAt(
    Vec2 screenPoint,
    int wheelSteps,
    const CameraSettings& settings
) {
    if (wheelSteps == 0) {
        return;
    }

    const float oldZoom = zoom_;
    const float nextZoom = std::clamp(
        zoom_ * std::pow(
            settings.zoomFactorPerWheelStep,
            static_cast<float>(wheelSteps)
        ),
        settings.minZoom,
        settings.maxZoom
    );

    // Keep the world point under the cursor fixed on screen.
    const Vec2 worldUnderCursor = (screenPoint - offset_) / oldZoom;
    zoom_ = nextZoom;
    offset_ = screenPoint - worldUnderCursor * zoom_;
}

Mat3 Camera2D::matrix() const {
    return makeCameraMatrix(offset_, zoom_);
}
