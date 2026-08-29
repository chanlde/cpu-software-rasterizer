#pragma once

#include "cg/rendering/depth_buffer.h"
#include "cg/rendering/framebuffer.h"
#include "cg/rendering/pipeline_vertex.h"
#include "cg/rendering/sample_count.h"
#include "cg/geometry/geometry_2d.h"
#include "cg/lighting/point_lighting.h"

/**
 * Rasterizes a simple polygon with configurable square coverage sampling.
 *
 * Polygon vertices must be ordered around the boundary. Concave simple
 * polygons are supported; self-intersecting polygons are not guaranteed.
 */
void drawFilledPolygon(
    Framebuffer& framebuffer,
    const Polygon& polygon,
    Pixel color,
    SampleCount sampleCount = SampleCount::Four
);

void drawPolygonOutline(
    Framebuffer& framebuffer,
    const Polygon& polygon,
    Pixel color
);

void drawBoundingBox(
    Framebuffer& framebuffer,
    const Aabb& bounds,
    Pixel color
);

void drawFilledTriangle(
    Framebuffer& framebuffer,
    Vec2 a,
    Vec2 b,
    Vec2 c,
    Pixel color,
    SampleCount sampleCount = SampleCount::Four
);

/** Draws a projected line while testing and writing interpolated depth. */
void drawDepthLine(
    Framebuffer& framebuffer,
    DepthBuffer& depthBuffer,
    const ScreenVertex& a,
    const ScreenVertex& b,
    Pixel color
);

/** Rasterizes one projected triangle with depth and vertex-color interpolation. */
void drawShadedTriangle(
    Framebuffer& framebuffer,
    DepthBuffer& depthBuffer,
    const ScreenVertex& a,
    const ScreenVertex& b,
    const ScreenVertex& c,
    SampleCount sampleCount = SampleCount::Four,
    const LightingContext* lighting = nullptr
);

PixelBounds clipToFramebuffer(
    const Framebuffer& framebuffer,
    const Aabb& bounds
);
