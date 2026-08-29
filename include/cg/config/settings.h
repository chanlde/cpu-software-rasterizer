#pragma once

#include "cg/lighting/point_lighting.h"
#include "cg/rendering/sample_count.h"

#include <string>

/** Runtime options shared by the renderer and the debug UI. */
struct RenderSettings {
    SampleCount sampleCount = SampleCount::Four;
    LightingParameters lighting;
    bool enableBackfaceCulling = true;
    bool enableFrustumClipping = true;
    bool showWorldAxes = true;
    bool showWireframe = false;
    bool showClippedVertices = false;
    bool showBoundingBox = false;
};

/** Window parameters that normally stay fixed for the whole application. */
struct WindowSettings {
    int width = 960;
    int height = 640;
    std::string title = "CPU Software Rasterizer";
};

/** Camera tuning values; Camera2D stores the changing camera state. */
struct CameraSettings {
    float minZoom = 0.2f;
    float maxZoom = 8.0f;
    float zoomFactorPerWheelStep = 1.1f;
};

/** Input-to-motion tuning values; the object transform stores current values. */
struct ControlSettings {
    float cameraMoveSpeedUnitsPerSecond = 3.0f;
    float mouseLookDegreesPerPixel = 0.08f;
    float rotationSpeedDegreesPerSecond = 180.0f;
    float xScaleFactor = 1.0f;
    float yScaleFactor = 1.0f;

};

/** Central application configuration and user-adjustable render options. */
struct AppSettings {
    WindowSettings window;
    CameraSettings camera;
    ControlSettings controls;
    RenderSettings render;
};
