#pragma once

#include "cg/scene/camera_3d.h"
#include "cg/lighting/point_light.h"
#include "cg/rendering/depth_buffer.h"
#include "cg/platform/display.h"
#include "cg/ui/editor_ui.h"
#include "cg/rendering/framebuffer.h"
#include "cg/rendering/render_stats.h"
#include "cg/platform/input.h"
#include "cg/scene/scene_object_3d.h"
#include "cg/config/settings.h"
#include "cg/rendering/software_renderer.h"

/** Owns the application loop and coordinates input, transforms and rendering. */
class Application {
public:
    explicit Application(AppSettings settings = {});

    int run();

private:
    void processInput();
    void update(float deltaSeconds);
    void render();
    void resizeRenderTargets();
    int viewportWidth() const;

    // Configuration must be initialized before objects that consume it.
    AppSettings settings_;

    // Platform and frame lifecycle.
    Display display_;
    Framebuffer framebuffer_;
    DepthBuffer depthBuffer_;
    Input input_;

    // Scene state.
    SceneObject3D object_;
    PointLight pointLight_;
    Mesh3D lightMarkerMesh_;
    Camera3D camera_;

    // Rendering and debug UI.
    SoftwareRenderer renderer_;
    FrameRenderStats renderStats_;
    EditorUi editorUi_;
};
