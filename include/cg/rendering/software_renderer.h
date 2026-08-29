#pragma once

#include "cg/rendering/depth_buffer.h"
#include "cg/rendering/framebuffer.h"
#include "cg/rendering/pipeline_vertex.h"
#include "cg/rendering/render_stats.h"
#include "cg/geometry/geometry_2d.h"
#include "cg/lighting/point_lighting.h"
#include "cg/math/mat4.h"
#include "cg/scene/mesh_3d.h"
#include "cg/config/settings.h"

#include <optional>
#include <vector>

struct RenderViewport {
    int x = 0;
    int y = 0;
    int width = 0;
    int height = 0;
};

class SoftwareRenderer {
public:
    /** Draws one transformed polygon using the current render settings. */
    void drawPolygon(
        Framebuffer& framebuffer,
        const Polygon& polygon,
        Pixel color,
        const RenderSettings& settings
    ) const;

    void drawTriangle(
        Framebuffer& framebuffer,
        const Polygon& triangle,
        Pixel color,
        SampleCount sampleCount
    ) const;

    /** Draws depth-tested, bidirectional world-space X/Y/Z axes. */
    void drawWorldAxes(
        Framebuffer& framebuffer,
        DepthBuffer& depthBuffer,
        const Mat4& viewProjectionMatrix,
        float extent = 100.0f,
        std::optional<RenderViewport> viewport = std::nullopt
    ) const;

    /** Transforms and rasterizes an indexed 3D mesh. */
    MeshRenderStats drawMesh3D(
        Framebuffer& framebuffer,
        DepthBuffer& depthBuffer,
        const Mesh3D& mesh,
        const Mat4& modelMatrix,
        const Mat4& viewProjectionMatrix,
        const RenderSettings& settings,
        std::optional<RenderViewport> viewport = std::nullopt,
        const LightingContext* lighting = nullptr
    );

private:
    // Reused every frame to avoid allocating transformed vertex storage in
    // the render loop. A renderer instance is intentionally single-threaded.
    std::vector<ClipVertex> transformedVertices_;
    std::vector<Vec2> debugClippedVertexPositions_;
};
