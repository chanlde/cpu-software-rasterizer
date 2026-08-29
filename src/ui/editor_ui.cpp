#include "cg/ui/editor_ui.h"

#include <imgui.h>
#include <imgui_impl_sdl2.h>
#include <imgui_impl_sdlrenderer2.h>

#include <algorithm>
#include <cmath>

namespace {

void applyEditorStyle() {
    ImGuiStyle& style = ImGui::GetStyle();
    style.WindowRounding = 0.0f;
    style.ChildRounding = 4.0f;
    style.FrameRounding = 4.0f;
    style.PopupRounding = 4.0f;
    style.ScrollbarRounding = 4.0f;
    style.GrabRounding = 4.0f;
    style.WindowPadding = {14.0f, 12.0f};
    style.FramePadding = {8.0f, 5.0f};
    style.ItemSpacing = {8.0f, 8.0f};
    style.ItemInnerSpacing = {6.0f, 4.0f};

    ImVec4* colors = style.Colors;
    colors[ImGuiCol_WindowBg] = {0.055f, 0.071f, 0.102f, 0.98f};
    colors[ImGuiCol_Header] = {0.12f, 0.20f, 0.31f, 1.0f};
    colors[ImGuiCol_HeaderHovered] = {0.16f, 0.29f, 0.45f, 1.0f};
    colors[ImGuiCol_HeaderActive] = {0.18f, 0.36f, 0.56f, 1.0f};
    colors[ImGuiCol_Button] = {0.13f, 0.27f, 0.42f, 1.0f};
    colors[ImGuiCol_ButtonHovered] = {0.18f, 0.38f, 0.59f, 1.0f};
    colors[ImGuiCol_ButtonActive] = {0.14f, 0.31f, 0.50f, 1.0f};
    colors[ImGuiCol_CheckMark] = {0.31f, 0.75f, 0.95f, 1.0f};
    colors[ImGuiCol_SliderGrab] = {0.31f, 0.68f, 0.90f, 1.0f};
    colors[ImGuiCol_SliderGrabActive] = {0.40f, 0.80f, 1.0f, 1.0f};
}

void drawTransformSection(
    SceneObject3D& object
) {
    if (!ImGui::CollapsingHeader(
            "Object Transform",
            ImGuiTreeNodeFlags_DefaultOpen
        )) {
        return;
    }

    ImGui::DragFloat3(
        "Object Position",
        &object.transform.position.x,
        0.05f
    );
    ImGui::DragFloat3(
        "Rotation (deg XYZ)",
        &object.transform.rotationDegrees.x,
        1.0f,
        -3600.0f,
        3600.0f,
        "%.1f deg"
    );
    ImGui::DragFloat3(
        "Scale",
        &object.transform.scale.x,
        0.01f,
        0.01f,
        20.0f,
        "%.2f"
    );

    if (ImGui::Button("Reset Transform", {-1.0f, 0.0f})) {
        object.transform = {};
    }
}

void drawCameraSection(Camera3D& camera) {
    if (!ImGui::CollapsingHeader("Camera", ImGuiTreeNodeFlags_DefaultOpen)) {
        return;
    }

    Vec3 position = camera.position();
    Vec3 target = camera.target();
    Vec3 upDirection = camera.upDirection();
    if (ImGui::DragFloat3("Position", &position.x, 0.05f)) {
        camera.setPosition(position);
    }
    if (ImGui::DragFloat3("Target", &target.x, 0.05f)) {
        camera.setTarget(target);
    }
    if (ImGui::DragFloat3("Up Direction", &upDirection.x, 0.01f)) {
        camera.setUpDirection(upDirection);
    }

    float fovYDegrees = camera.fovYDegrees();
    float nearPlane = camera.nearPlane();
    float farPlane = camera.farPlane();
    bool perspectiveChanged = ImGui::SliderFloat(
        "Vertical FOV",
        &fovYDegrees,
        10.0f,
        150.0f,
        "%.1f deg"
    );
    perspectiveChanged |= ImGui::DragFloat(
        "Near Plane",
        &nearPlane,
        0.01f,
        0.01f,
        std::max(0.02f, farPlane - 0.01f),
        "%.2f"
    );
    perspectiveChanged |= ImGui::DragFloat(
        "Far Plane",
        &farPlane,
        0.5f,
        nearPlane + 0.01f,
        10000.0f,
        "%.1f"
    );
    if (perspectiveChanged) {
        camera.setPerspective(fovYDegrees, nearPlane, farPlane);
    }

    const Vec3 forward = camera.forward();
    ImGui::TextDisabled(
        "Forward: %.2f, %.2f, %.2f",
        forward.x,
        forward.y,
        forward.z
    );

    if (ImGui::Button("Reset Camera", {-1.0f, 0.0f})) {
        camera = Camera3D{{0.0f, 0.0f, 5.0f}, {0.0f, 0.0f, 0.0f}};
    }
}

void drawPointLightSection(
    PointLight& light,
    LightingParameters& parameters
) {
    if (!ImGui::CollapsingHeader(
            "Point Light",
            ImGuiTreeNodeFlags_DefaultOpen
        )) {
        return;
    }

    ImGui::DragFloat3("Light Position", &light.position.x, 0.05f);
    ImGui::ColorEdit3("Light Color", &light.color.x);
    ImGui::DragFloat(
        "Light Intensity",
        &light.intensity,
        0.05f,
        0.0f,
        100.0f,
        "%.2f"
    );
    ImGui::ColorEdit3("Ambient Color", &parameters.ambientColor.x);
    ImGui::SliderFloat(
        "Ambient Strength",
        &parameters.ambientStrength,
        0.0f,
        1.0f,
        "%.2f"
    );
    ImGui::SliderFloat(
        "Specular Strength",
        &parameters.specularStrength,
        0.0f,
        2.0f,
        "%.2f"
    );
    ImGui::SliderFloat(
        "Shininess",
        &parameters.shininess,
        1.0f,
        256.0f,
        "%.0f"
    );
    ImGui::DragFloat(
        "Minimum Light Distance",
        &parameters.minimumLightDistance,
        0.01f,
        0.01f,
        5.0f,
        "%.2f"
    );

    if (ImGui::Button("Reset Point Light", {-1.0f, 0.0f})) {
        light = {};
        parameters = {};
    }
}

void drawRasterizerSection(RenderSettings& settings) {
    if (!ImGui::CollapsingHeader(
            "Rasterizer",
            ImGuiTreeNodeFlags_DefaultOpen
        )) {
        return;
    }

    int sampleIndex = settings.sampleCount == SampleCount::One
        ? 0
        : settings.sampleCount == SampleCount::Four ? 1 : 2;
    constexpr const char* kSampleLabels[] = {"1 sample", "4 samples", "16 samples"};

    if (ImGui::Combo("Anti-aliasing", &sampleIndex, kSampleLabels, 3)) {
        constexpr SampleCount kSampleValues[] = {
            SampleCount::One,
            SampleCount::Four,
            SampleCount::Sixteen
        };
        settings.sampleCount = kSampleValues[sampleIndex];
    }

    ImGui::Checkbox("Back-face Culling", &settings.enableBackfaceCulling);
    ImGui::Checkbox("Full Frustum Clipping", &settings.enableFrustumClipping);
}

void drawDebugSection(RenderSettings& settings) {
    if (!ImGui::CollapsingHeader("Debug", ImGuiTreeNodeFlags_DefaultOpen)) {
        return;
    }

    ImGui::Checkbox("World Axes", &settings.showWorldAxes);
    ImGui::Checkbox(
        "Rasterized Triangle Edges",
        &settings.showWireframe
    );
    ImGui::TextDisabled(
        "Shows the post-clip triangles counted as Rasterized."
    );
    ImGui::Checkbox(
        "Clipped Polygon Vertices",
        &settings.showClippedVertices
    );
    ImGui::TextDisabled(
        "Marks unique post-clip vertex positions with yellow squares."
    );
    ImGui::Checkbox("Bounding Box", &settings.showBoundingBox);
}

void drawPerformanceSection(const FrameRenderStats& stats) {
    if (!ImGui::CollapsingHeader("Performance")) {
        return;
    }

    ImGui::Text("CPU render: %.3f ms", stats.cpuRenderMilliseconds());
    ImGui::TextDisabled(
        "Clear %.3f | Mesh %.3f",
        stats.clearMilliseconds,
        stats.meshMilliseconds
    );
    ImGui::TextDisabled(
        "Axes %.3f | Resolve %.3f",
        stats.axesMilliseconds,
        stats.resolveMilliseconds
    );
    ImGui::Separator();
    ImGui::Text("Submitted: %zu", stats.mesh.submittedTriangles);
    ImGui::Text("Rasterized: %zu", stats.mesh.rasterizedTriangles);
    ImGui::TextDisabled(
        "Back-face culled: %zu",
        stats.mesh.backfaceCulledTriangles
    );
    ImGui::TextDisabled(
        "Frustum rejected: %zu",
        stats.mesh.frustumRejectedTriangles
    );
    ImGui::TextDisabled(
        "Projection rejected: %zu",
        stats.mesh.projectionRejectedTriangles
    );
    ImGui::TextDisabled(
        "Invalid indices: %zu",
        stats.mesh.invalidIndexTriangles
    );
}

} // namespace

EditorUi::EditorUi(SDL_Window* window, SDL_Renderer* renderer) {
    if (window == nullptr || renderer == nullptr) {
        error_ = "SDL window or renderer is unavailable";
        return;
    }

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGui::StyleColorsDark();
    applyEditorStyle();

    ImGuiIO& io = ImGui::GetIO();
    io.IniFilename = nullptr;
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;

    if (!ImGui_ImplSDL2_InitForSDLRenderer(window, renderer)) {
        error_ = "Dear ImGui SDL2 platform backend initialization failed";
        ImGui::DestroyContext();
        return;
    }

    if (!ImGui_ImplSDLRenderer2_Init(renderer)) {
        error_ = "Dear ImGui SDL renderer backend initialization failed";
        ImGui_ImplSDL2_Shutdown();
        ImGui::DestroyContext();
        return;
    }

    initialized_ = true;
}

EditorUi::~EditorUi() {
    if (!initialized_) {
        return;
    }

    ImGui_ImplSDLRenderer2_Shutdown();
    ImGui_ImplSDL2_Shutdown();
    ImGui::DestroyContext();
}

void EditorUi::processEvent(const SDL_Event& event) {
    if (initialized_) {
        ImGui_ImplSDL2_ProcessEvent(&event);
    }
}

void EditorUi::beginFrame() {
    if (!initialized_) {
        return;
    }

    ImGui_ImplSDLRenderer2_NewFrame();
    ImGui_ImplSDL2_NewFrame();
    ImGui::NewFrame();
}

void EditorUi::draw(
    AppSettings& settings,
    SceneObject3D& object,
    PointLight& pointLight,
    Camera3D& camera,
    const FrameRenderStats& renderStats
) {
    if (!initialized_) {
        return;
    }

    ImGuiIO& io = ImGui::GetIO();
    const float width = std::min(
        static_cast<float>(EditorUi::inspectorWidth()),
        io.DisplaySize.x
    );
    ImGui::SetNextWindowPos({io.DisplaySize.x - width, 0.0f});
    ImGui::SetNextWindowSize({width, io.DisplaySize.y});

    constexpr ImGuiWindowFlags kWindowFlags =
        ImGuiWindowFlags_NoMove
        | ImGuiWindowFlags_NoResize
        | ImGuiWindowFlags_NoCollapse
        | ImGuiWindowFlags_NoSavedSettings;

    ImGui::Begin("Inspector", nullptr, kWindowFlags);
    ImGui::TextDisabled("CPU SOFTWARE RASTERIZER");
    ImGui::Separator();

    drawTransformSection(object);
    drawPointLightSection(pointLight, settings.render.lighting);
    drawCameraSection(camera);

    if (ImGui::CollapsingHeader(
            "Controls",
            ImGuiTreeNodeFlags_DefaultOpen
        )) {
        ImGui::TextDisabled("Viewport mouse controls");
        ImGui::BulletText("Left drag: rotate first-person view");
        ImGui::BulletText("Right / middle drag: pan camera");
        ImGui::BulletText("Mouse wheel: zoom camera");
        ImGui::BulletText("W / S: move camera forward / backward");
        ImGui::BulletText("A / D: move camera left / right");
        ImGui::BulletText("Left / right keys: rotate Y");
        ImGui::DragFloat(
            "Camera Move Speed",
            &settings.controls.cameraMoveSpeedUnitsPerSecond,
            0.1f,
            0.0f,
            100.0f,
            "%.1f units/s"
        );
        ImGui::SliderFloat(
            "Mouse Look Sensitivity",
            &settings.controls.mouseLookDegreesPerPixel,
            0.01f,
            0.50f,
            "%.2f deg/pixel"
        );
        ImGui::DragFloat(
            "Rotation Speed",
            &settings.controls.rotationSpeedDegreesPerSecond,
            5.0f,
            0.0f,
            1440.0f,
            "%.0f deg/s"
        );
    }

    drawRasterizerSection(settings.render);
    drawDebugSection(settings.render);
    drawPerformanceSection(renderStats);

    ImGui::Separator();
    ImGui::Text("%.1f FPS", io.Framerate);
    ImGui::SameLine();
    ImGui::TextDisabled("%.2f ms", 1000.0f / std::max(io.Framerate, 1.0f));
    ImGui::End();
}

void EditorUi::render(SDL_Renderer* renderer) {
    if (!initialized_) {
        return;
    }

    ImGui::Render();

    // SDL mouse/window coordinates are expressed in logical points on macOS,
    // while an SDL_Renderer created for a Retina window draws into physical
    // pixels. The ImGui SDL renderer backend scales clip rectangles for this
    // difference, but SDL must scale the geometry coordinates as well.
    //
    // Apply the framebuffer scale only while drawing the UI. Keeping the
    // software framebuffer at the logical window size avoids quadrupling the
    // CPU rasterization work on a 2x Retina display.
    float previousScaleX = 1.0f;
    float previousScaleY = 1.0f;
    SDL_RenderGetScale(renderer, &previousScaleX, &previousScaleY);

    const ImVec2 framebufferScale = ImGui::GetIO().DisplayFramebufferScale;
    const float scaleX =
        std::isfinite(framebufferScale.x) && framebufferScale.x > 0.0f
        ? framebufferScale.x
        : 1.0f;
    const float scaleY =
        std::isfinite(framebufferScale.y) && framebufferScale.y > 0.0f
        ? framebufferScale.y
        : 1.0f;

    SDL_RenderSetScale(renderer, scaleX, scaleY);
    ImGui_ImplSDLRenderer2_RenderDrawData(ImGui::GetDrawData(), renderer);
    SDL_RenderSetScale(renderer, previousScaleX, previousScaleY);
}

bool EditorUi::wantsMouse() const {
    return initialized_ && ImGui::GetIO().WantCaptureMouse;
}

bool EditorUi::wantsKeyboard() const {
    return initialized_ && ImGui::GetIO().WantCaptureKeyboard;
}
