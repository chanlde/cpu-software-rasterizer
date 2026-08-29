#pragma once

#include "cg/scene/camera_3d.h"
#include "cg/scene/scene_object_3d.h"
#include "cg/lighting/point_light.h"
#include "cg/config/settings.h"
#include "cg/rendering/render_stats.h"

#include <SDL.h>
#include <string>

/** Dear ImGui overlay used to inspect and edit renderer state. */
class EditorUi {
public:
    EditorUi(SDL_Window* window, SDL_Renderer* renderer);
    ~EditorUi();

    EditorUi(const EditorUi&) = delete;
    EditorUi& operator=(const EditorUi&) = delete;

    bool valid() const { return initialized_; }
    const std::string& error() const { return error_; }

    void processEvent(const SDL_Event& event);
    void beginFrame();
    void draw(
        AppSettings& settings,
        SceneObject3D& object,
        PointLight& pointLight,
        Camera3D& camera,
        const FrameRenderStats& renderStats
    );
    void render(SDL_Renderer* renderer);

    bool wantsMouse() const;
    bool wantsKeyboard() const;

    static constexpr int inspectorWidth() { return 330; }

private:
    bool initialized_ = false;
    std::string error_;
};
