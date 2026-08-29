#include "cg/scene/mesh_3d.h"

Mesh3D makeCubeMesh(float halfExtent) {
    constexpr Vec4 kAlbedo{0.6f, 0.6f, 0.6f, 1.0f};
    const float e = halfExtent;

    Mesh3D mesh;
    mesh.vertices = {
        // Each face owns four vertices because a cube has hard normal seams.
        {{-e, -e, -e}, kAlbedo, {0.0f, 0.0f, -1.0f}},
        {{-e,  e, -e}, kAlbedo, {0.0f, 0.0f, -1.0f}},
        {{ e,  e, -e}, kAlbedo, {0.0f, 0.0f, -1.0f}},
        {{ e, -e, -e}, kAlbedo, {0.0f, 0.0f, -1.0f}},

        {{-e, -e,  e}, kAlbedo, {0.0f, 0.0f, 1.0f}},
        {{ e, -e,  e}, kAlbedo, {0.0f, 0.0f, 1.0f}},
        {{ e,  e,  e}, kAlbedo, {0.0f, 0.0f, 1.0f}},
        {{-e,  e,  e}, kAlbedo, {0.0f, 0.0f, 1.0f}},

        {{-e, -e, -e}, kAlbedo, {0.0f, -1.0f, 0.0f}},
        {{ e, -e, -e}, kAlbedo, {0.0f, -1.0f, 0.0f}},
        {{ e, -e,  e}, kAlbedo, {0.0f, -1.0f, 0.0f}},
        {{-e, -e,  e}, kAlbedo, {0.0f, -1.0f, 0.0f}},

        {{-e,  e, -e}, kAlbedo, {0.0f, 1.0f, 0.0f}},
        {{-e,  e,  e}, kAlbedo, {0.0f, 1.0f, 0.0f}},
        {{ e,  e,  e}, kAlbedo, {0.0f, 1.0f, 0.0f}},
        {{ e,  e, -e}, kAlbedo, {0.0f, 1.0f, 0.0f}},

        {{-e, -e, -e}, kAlbedo, {-1.0f, 0.0f, 0.0f}},
        {{-e, -e,  e}, kAlbedo, {-1.0f, 0.0f, 0.0f}},
        {{-e,  e,  e}, kAlbedo, {-1.0f, 0.0f, 0.0f}},
        {{-e,  e, -e}, kAlbedo, {-1.0f, 0.0f, 0.0f}},

        {{ e, -e, -e}, kAlbedo, {1.0f, 0.0f, 0.0f}},
        {{ e,  e, -e}, kAlbedo, {1.0f, 0.0f, 0.0f}},
        {{ e,  e,  e}, kAlbedo, {1.0f, 0.0f, 0.0f}},
        {{ e, -e,  e}, kAlbedo, {1.0f, 0.0f, 0.0f}}
    };

    mesh.indices.reserve(36);
    for (std::uint32_t face = 0; face < 6; ++face) {
        const std::uint32_t base = face * 4;
        mesh.indices.insert(
            mesh.indices.end(),
            {base, base + 1, base + 2, base, base + 2, base + 3}
        );
    }

    return mesh;
}

Mesh3D makeLightMarkerMesh(float radius) {
    constexpr Vec4 kMarkerColor{1.0f, 1.0f, 0.2f, 1.0f};

    Mesh3D mesh;
    mesh.vertices = {
        {{0.0f, radius, 0.0f}, kMarkerColor},
        {{0.0f, -radius, 0.0f}, kMarkerColor},
        {{radius, 0.0f, 0.0f}, kMarkerColor},
        {{-radius, 0.0f, 0.0f}, kMarkerColor},
        {{0.0f, 0.0f, radius}, kMarkerColor},
        {{0.0f, 0.0f, -radius}, kMarkerColor}
    };

    mesh.indices = {
        0, 4, 2,
        0, 3, 4,
        0, 5, 3,
        0, 2, 5,
        1, 2, 4,
        1, 4, 3,
        1, 3, 5,
        1, 5, 2
    };

    return mesh;
}
