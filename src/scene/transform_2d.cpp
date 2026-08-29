#include "cg/scene/transform_2d.h"

Mat3 makeTransformMatrix(const Transform2D& transform) {
    return Mat3::translation(transform.position.x, transform.position.y)
         * Mat3::translation(transform.pivot.x, transform.pivot.y)
         * Mat3::rotationDegrees(transform.rotationDegrees)
         * Mat3::scale(transform.scale.x, transform.scale.y)
         * Mat3::translation(-transform.pivot.x, -transform.pivot.y);
}

Mat3 makeCameraMatrix(Vec2 offset, float zoom) {
    return Mat3::translation(offset.x, offset.y)
         * Mat3::scale(zoom, zoom);
}
