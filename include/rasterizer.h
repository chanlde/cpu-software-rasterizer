#pragma once

#include "framebuffer.h"
#include "geometry.h"
#include "settings.h"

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
