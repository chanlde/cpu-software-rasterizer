#pragma once

#include "cg/scene/vertex_3d.h"

#include <cstdint>
#include <vector>

struct Mesh3D {
    std::vector<Vertex3D> vertices;
    std::vector<std::uint32_t> indices;
};

/** Creates a cube centered at the origin using 8 vertices and 12 triangles. */
Mesh3D makeCubeMesh(float halfExtent = 1.0f);

/** Creates a small octahedron used to visualize a point-light position. */
Mesh3D makeLightMarkerMesh(float radius = 0.1f);
