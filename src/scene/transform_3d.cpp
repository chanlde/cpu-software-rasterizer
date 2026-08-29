#include "cg/scene/transform_3d.h"

Mat4 makeTransformMatrix(const Transform3D& transform) {
    return Mat4::translation(
               transform.position.x,
               transform.position.y,
               transform.position.z
           )
         * Mat4::rotationZDegrees(transform.rotationDegrees.z)
         * Mat4::rotationYDegrees(transform.rotationDegrees.y)
         * Mat4::rotationXDegrees(transform.rotationDegrees.x)
         * Mat4::scale(
               transform.scale.x,
               transform.scale.y,
               transform.scale.z
           );
}
