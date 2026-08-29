#include "cg/rendering/software_renderer.h"

#include "cg/rendering/clipper.h"
#include "cg/rendering/color.h"
#include "cg/rendering/rasterizer.h"
#include "cg/lighting/point_lighting.h"

#include <array>
#include <cmath>

namespace {

// 将一个裁剪空间顶点做透视除法，并映射到屏幕视口。
bool projectToScreen(
    const ClipVertex& input,
    const RenderViewport& viewport,
    ScreenVertex& output
) {
    constexpr float kMinimumW = 1e-6f;
    if (!std::isfinite(input.position.w)
        || input.position.w <= kMinimumW) {
        return false;
    }

    const float inverseW = 1.0f / input.position.w;
    const Vec3 ndc{
        input.position.x * inverseW,
        input.position.y * inverseW,
        input.position.z * inverseW
    };
    if (!std::isfinite(ndc.x)
        || !std::isfinite(ndc.y)
        || !std::isfinite(ndc.z)) {
        return false;
    }

    output.position = {
        static_cast<float>(viewport.x)
            + (ndc.x * 0.5f + 0.5f) * static_cast<float>(viewport.width),
        static_cast<float>(viewport.y)
            + (1.0f - (ndc.y * 0.5f + 0.5f))
                * static_cast<float>(viewport.height)
    };
    output.depth = ndc.z;
    output.inverseW = inverseW;
    output.colorOverW = input.color * inverseW;
    output.worldPositionOverW = input.worldPosition * inverseW;
    output.worldNormalOverW = input.worldNormal * inverseW;
    return true;
}

using ClipTriangle = std::array<ClipVertex, 3>;

// 使用模型矩阵左上角 3x3 的逆转置矩阵变换法线。
// 这在物体使用非均匀缩放时仍能保持法线垂直于表面。
Vec3 transformNormal(const Mat4& modelMatrix, Vec3 normal) {
    const Vec3 column0{
        modelMatrix.m[0][0],
        modelMatrix.m[1][0],
        modelMatrix.m[2][0]
    };
    const Vec3 column1{
        modelMatrix.m[0][1],
        modelMatrix.m[1][1],
        modelMatrix.m[2][1]
    };
    const Vec3 column2{
        modelMatrix.m[0][2],
        modelMatrix.m[1][2],
        modelMatrix.m[2][2]
    };
    const Vec3 cofactor0 = column1.cross(column2);
    const Vec3 cofactor1 = column2.cross(column0);
    const Vec3 cofactor2 = column0.cross(column1);
    const float determinant = column0.dot(cofactor0);
    if (!std::isfinite(determinant) || std::abs(determinant) < 1e-8f) {
        return {};
    }

    return (
        cofactor0 * normal.x
        + cofactor1 * normal.y
        + cofactor2 * normal.z
    ) / determinant;
}

// 顶点阶段：把所有顶点变换到裁剪空间。
// 光照开启时，额外保留每个顶点的世界坐标和世界空间法线。
void transformMeshVertices(
    const Mesh3D& mesh,
    const Mat4& modelMatrix,
    const Mat4& viewProjectionMatrix,
    bool keepLightingAttributes,
    std::vector<ClipVertex>& transformedVertices
) {
    transformedVertices.resize(mesh.vertices.size());

    if (!keepLightingAttributes) {
        const Mat4 mvp = viewProjectionMatrix * modelMatrix;
        for (std::size_t i = 0; i < mesh.vertices.size(); ++i) {
            const Vertex3D& vertex = mesh.vertices[i];
            transformedVertices[i] = {
                mvp * Vec4{vertex.position, 1.0f},
                vertex.color
            };
        }
        return;
    }

    for (std::size_t i = 0; i < mesh.vertices.size(); ++i) {
        const Vertex3D& vertex = mesh.vertices[i];
        const Vec3 worldPosition = (
            modelMatrix * Vec4{vertex.position, 1.0f}
        ).xyz();
        transformedVertices[i] = {
            viewProjectionMatrix * Vec4{worldPosition, 1.0f},
            vertex.color,
            worldPosition,
            transformNormal(modelMatrix, vertex.normal)
        };
    }
}

// 图元装配阶段：读取三个顶点组成三角形。
// 没有提供顶点法线时，用几何面法线作为可靠的平面着色后备值。
bool prepareTriangle(
    std::size_t indexOffset,
    const Mesh3D& mesh,
    const std::vector<ClipVertex>& transformedVertices,
    const LightingContext* lighting,
    ClipTriangle& triangle,
    MeshRenderStats& stats
) {
    const std::array<std::uint32_t, 3> indices{
        mesh.indices[indexOffset],
        mesh.indices[indexOffset + 1],
        mesh.indices[indexOffset + 2]
    };
    for (std::uint32_t index : indices) {
        if (index >= transformedVertices.size()) {
            ++stats.invalidIndexTriangles;
            return false;
        }
    }

    triangle = {
        transformedVertices[indices[0]],
        transformedVertices[indices[1]],
        transformedVertices[indices[2]]
    };

    if (lighting == nullptr) {
        return true;
    }

    const Vec3 worldA = triangle[0].worldPosition;
    const Vec3 worldB = triangle[1].worldPosition;
    const Vec3 worldC = triangle[2].worldPosition;
    const Vec3 faceNormal = (worldB - worldA).cross(worldC - worldA);
    for (ClipVertex& vertex : triangle) {
        if (vertex.worldNormal.lengthSquared() == 0.0f) {
            vertex.worldNormal = faceNormal;
        }
    }
    return true;
}

// 裁剪阶段：把三角形裁剪到六个视锥平面内，结果可能变成多边形。
ClippedPolygon clipPreparedTriangle(
    const ClipTriangle& triangle,
    bool enableFrustumClipping
) {
    if (enableFrustumClipping) {
        return clipTriangleToFrustum(
            triangle[0],
            triangle[1],
            triangle[2]
        );
    }

    ClippedPolygon clipped;
    clipped.vertices[0] = triangle[0];
    clipped.vertices[1] = triangle[1];
    clipped.vertices[2] = triangle[2];
    clipped.count = 3;
    return clipped;
}

// 调试辅助：记录裁剪后的屏幕顶点，并过滤几乎重合的重复点。
void rememberDebugVertex(
    std::vector<Vec2>& positions,
    Vec2 position
) {
    constexpr float kSamePositionThresholdSquared = 0.25f;
    for (Vec2 existing : positions) {
        if ((existing - position).lengthSquared()
            <= kSamePositionThresholdSquared) {
            return;
        }
    }
    positions.push_back(position);
}

// 调试辅助：根据设置绘制三角形线框或屏幕包围盒。
void drawTriangleDebugOverlays(
    Framebuffer& framebuffer,
    const ScreenVertex& a,
    const ScreenVertex& b,
    const ScreenVertex& c,
    const RenderSettings& settings
) {
    if (!settings.showWireframe && !settings.showBoundingBox) {
        return;
    }

    const Polygon screenTriangle{
        a.position,
        b.position,
        c.position
    };
    if (settings.showWireframe) {
        drawPolygonOutline(framebuffer, screenTriangle, Colors::White);
    }
    if (settings.showBoundingBox) {
        drawBoundingBox(
            framebuffer,
            computeBounds(screenTriangle),
            Colors::Cyan
        );
    }
}

// 光栅化阶段：把裁剪后的凸多边形拆成三角形，
// 再完成投影、背面剔除和逐像素绘制。
void rasterizeClippedPolygon(
    Framebuffer& framebuffer,
    DepthBuffer& depthBuffer,
    const ClippedPolygon& clipped,
    const RenderViewport& viewport,
    const RenderSettings& settings,
    const LightingContext* lighting,
    std::vector<Vec2>& debugVertexPositions,
    MeshRenderStats& stats
) {
    // 使用三角扇拆分凸多边形：(0, 1, 2)、(0, 2, 3)……
    for (std::size_t vertexIndex = 1;
         vertexIndex + 1 < clipped.count;
         ++vertexIndex) {
        ScreenVertex screenA;
        ScreenVertex screenB;
        ScreenVertex screenC;
        if (!projectToScreen(clipped[0], viewport, screenA)
            || !projectToScreen(clipped[vertexIndex], viewport, screenB)
            || !projectToScreen(
                clipped[vertexIndex + 1],
                viewport,
                screenC
            )) {
            ++stats.projectionRejectedTriangles;
            continue;
        }

        const Vec2 edgeAB = screenB.position - screenA.position;
        const Vec2 edgeAC = screenC.position - screenA.position;
        const float signedAreaTwice = edgeAB.cross(edgeAC);
        if (settings.enableBackfaceCulling && signedAreaTwice >= 0.0f) {
            ++stats.backfaceCulledTriangles;
            continue;
        }

        drawShadedTriangle(
            framebuffer,
            depthBuffer,
            screenA,
            screenB,
            screenC,
            settings.sampleCount,
            lighting
        );
        ++stats.rasterizedTriangles;

        if (settings.showClippedVertices) {
            rememberDebugVertex(debugVertexPositions, screenA.position);
            rememberDebugVertex(debugVertexPositions, screenB.position);
            rememberDebugVertex(debugVertexPositions, screenC.position);
        }
        drawTriangleDebugOverlays(
            framebuffer,
            screenA,
            screenB,
            screenC,
            settings
        );
    }
}

// 最后绘制裁剪顶点标记，避免标记在深度测试中被模型遮住。
void drawDebugVertexMarkers(
    Framebuffer& framebuffer,
    const std::vector<Vec2>& positions
) {
    for (Vec2 position : positions) {
        const int centerX =
            static_cast<int>(std::floor(position.x + 0.5f));
        const int centerY =
            static_cast<int>(std::floor(position.y + 0.5f));
        framebuffer.fillRect(centerX - 4, centerY - 4, 9, 9, Colors::Black);
        framebuffer.fillRect(centerX - 2, centerY - 2, 5, 5, Colors::Yellow);
    }
}

} // namespace

void SoftwareRenderer::drawPolygon(
    Framebuffer& framebuffer,
    const Polygon& polygon,
    Pixel color,
    const RenderSettings& settings
) const {
    drawFilledPolygon(
        framebuffer,
        polygon,
        color,
        settings.sampleCount
    );

    if (settings.showWireframe) {
        drawPolygonOutline(framebuffer, polygon, Colors::White);
    }

    if (settings.showBoundingBox) {
        drawBoundingBox(framebuffer, computeBounds(polygon), Colors::Cyan);
    }
}

void SoftwareRenderer::drawTriangle(
    Framebuffer& framebuffer,
    const Polygon& triangle,
    Pixel color,
    SampleCount sampleCount
) const {
    if (triangle.size() != 3) {
        return;
    }

    drawFilledTriangle(
        framebuffer,
        triangle[0],
        triangle[1],
        triangle[2],
        color,
        sampleCount
    );
}

void SoftwareRenderer::drawWorldAxes(
    Framebuffer& framebuffer,
    DepthBuffer& depthBuffer,
    const Mat4& viewProjectionMatrix,
    float extent,
    std::optional<RenderViewport> viewport
) const {
    if (!std::isfinite(extent) || extent <= 0.0f) {
        return;
    }
    const RenderViewport framebufferViewport{
        .x = 0,
        .y = 0,
        .width = framebuffer.width(),
        .height = framebuffer.height()
    };
    const RenderViewport resolvedViewport =
        viewport.value_or(framebufferViewport);
    if (resolvedViewport.width <= 0 || resolvedViewport.height <= 0) {
        return;
    }

    const auto drawAxis = [&](Vec3 start, Vec3 end, Pixel color) {
        ClipVertex clipStart{
            viewProjectionMatrix * Vec4{start, 1.0f},
            {}
        };
        ClipVertex clipEnd{
            viewProjectionMatrix * Vec4{end, 1.0f},
            {}
        };
        if (!clipLineToFrustum(clipStart, clipEnd)) {
            return;
        }

        ScreenVertex screenStart;
        ScreenVertex screenEnd;
        if (!projectToScreen(clipStart, resolvedViewport, screenStart)
            || !projectToScreen(clipEnd, resolvedViewport, screenEnd)) {
            return;
        }

        drawDepthLine(
            framebuffer,
            depthBuffer,
            screenStart,
            screenEnd,
            color
        );
    };

    drawAxis(
        {-extent, 0.0f, 0.0f},
        {extent, 0.0f, 0.0f},
        Colors::Red
    );
    drawAxis(
        {0.0f, -extent, 0.0f},
        {0.0f, extent, 0.0f},
        Colors::Green
    );
    drawAxis(
        {0.0f, 0.0f, -extent},
        {0.0f, 0.0f, extent},
        Colors::Blue
    );
}

MeshRenderStats SoftwareRenderer::drawMesh3D(
    Framebuffer& framebuffer,
    DepthBuffer& depthBuffer,
    const Mesh3D& mesh,
    const Mat4& modelMatrix,
    const Mat4& viewProjectionMatrix,
    const RenderSettings& settings,
    std::optional<RenderViewport> viewport,
    const LightingContext* lighting
) {
    // Step 1：统计提交的三角形，并验证索引能否按三个一组读取。
    MeshRenderStats stats;
    debugClippedVertexPositions_.clear();
    stats.submittedTriangles = mesh.indices.size() / 3;
    if (mesh.indices.size() % 3 != 0) {
        return stats;
    }

    // Step 2：确定绘制区域；没有传入视口时使用整个 framebuffer。
    const RenderViewport framebufferViewport{
        .x = 0,
        .y = 0,
        .width = framebuffer.width(),
        .height = framebuffer.height()
    };
    const RenderViewport resolvedViewport =
        viewport.value_or(framebufferViewport);
    if (resolvedViewport.width <= 0 || resolvedViewport.height <= 0) {
        return stats;
    }

    // Step 3：每个网格顶点只变换一次，后续三角形通过索引复用结果。
    transformMeshVertices(
        mesh,
        modelMatrix,
        viewProjectionMatrix,
        lighting != nullptr,
        transformedVertices_
    );

    // Step 4：逐个组装三角形，依次完成裁剪、背面剔除和逐像素光照。
    for (std::size_t i = 0; i < mesh.indices.size(); i += 3) {
        // 4.1 根据三个索引取得顶点，并为缺失法线提供面法线回退。
        ClipTriangle triangle;
        if (!prepareTriangle(
                i,
                mesh,
                transformedVertices_,
                lighting,
                triangle,
                stats
            )) {
            continue;
        }

        // 4.2 裁剪到视锥体内；完全在外面的三角形不会进入光栅化。
        const ClippedPolygon clipped = clipPreparedTriangle(
            triangle,
            settings.enableFrustumClipping
        );
        if (clipped.count < 3) {
            ++stats.frustumRejectedTriangles;
            continue;
        }

        // 4.3 透视除法 -> 屏幕映射 -> 背面剔除 -> 深度测试与像素写入。
        rasterizeClippedPolygon(
            framebuffer,
            depthBuffer,
            clipped,
            resolvedViewport,
            settings,
            lighting,
            debugClippedVertexPositions_,
            stats
        );
    }

    // Step 5：主体渲染结束后，再叠加可选的裁剪顶点调试标记。
    if (settings.showClippedVertices) {
        drawDebugVertexMarkers(
            framebuffer,
            debugClippedVertexPositions_
        );
    }

    return stats;
}
