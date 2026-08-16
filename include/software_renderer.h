#pragma once

#include "framebuffer.h"
#include "geometry.h"
#include "settings.h"

class SoftwareRenderer {
public:
    /** Draws one transformed polygon using the current render settings. */
    void drawPolygon(
        Framebuffer& framebuffer,
        const Polygon& polygon,
        Pixel color,
        const RenderSettings& settings
    ) const;
};
