#include "software_renderer.h"

#include "colors.h"
#include "rasterizer.h"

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
