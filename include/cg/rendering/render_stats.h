#pragma once

#include <cstddef>

/** Primitive counters produced while rendering one indexed mesh. */
struct MeshRenderStats {
    std::size_t submittedTriangles = 0;
    std::size_t invalidIndexTriangles = 0;
    std::size_t frustumRejectedTriangles = 0;
    std::size_t projectionRejectedTriangles = 0;
    std::size_t backfaceCulledTriangles = 0;
    std::size_t rasterizedTriangles = 0;
};

/** CPU timings and primitive counters for the most recently completed frame. */
struct FrameRenderStats {
    MeshRenderStats mesh;
    double clearMilliseconds = 0.0;
    double meshMilliseconds = 0.0;
    double axesMilliseconds = 0.0;
    double resolveMilliseconds = 0.0;

    double cpuRenderMilliseconds() const {
        return clearMilliseconds
            + meshMilliseconds
            + axesMilliseconds
            + resolveMilliseconds;
    }
};
