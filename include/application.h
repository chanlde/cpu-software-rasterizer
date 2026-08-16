#pragma once

#include "display.h"
#include "framebuffer.h"
#include "geometry.h"
#include "input.h"
#include "settings.h"
#include "software_renderer.h"
#include "transform2d.h"
#include "ui/menu.h"

/** Owns the application loop and coordinates input, transforms and rendering. */
class Application {
public:
    Application(int width, int height, const char* title);

    int run();

private:
    void processInput();
    void update(float deltaSeconds);
    void render();

    int width_;
    int height_;
    Display display_;
    Framebuffer framebuffer_;
    Polygon shape_;
    Vec2 pivot_;
    Input input_;
    RenderSettings settings_;
    SoftwareRenderer renderer_;
    MenuBar menu_;
    float angleDegrees_ = 0.0f;
    float zoom_ = 1.0f;
    Vec2 cameraOffset_{};
};
