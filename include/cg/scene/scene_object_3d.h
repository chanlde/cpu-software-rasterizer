#pragma once

#include "cg/scene/mesh_3d.h"
#include "cg/scene/transform_3d.h"

struct SceneObject3D {
    Mesh3D mesh;
    Transform3D transform;
};
