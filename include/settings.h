#pragma once

enum class SampleCount {
    One = 1,
    Four = 4,
    Sixteen = 16
};

/** Runtime options shared by the renderer and the debug UI. */
struct RenderSettings {
    SampleCount sampleCount = SampleCount::Four;
    bool showWireframe = false;
    bool showBoundingBox = false;
    bool showSamplePoints = false;
    float rotationSpeedDegreesPerSecond = 180.0f;
};
