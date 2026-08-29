#include "cg/app/application.h"

#include "cg/rendering/color.h"
#include "cg/scene/mesh_3d.h"
#include "cg/scene/transform_3d.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <iostream>
#include <utility>

namespace {

using FrameClock = std::chrono::steady_clock;

double elapsedMilliseconds(
    FrameClock::time_point start,
    FrameClock::time_point end
) {
    return std::chrono::duration<double, std::milli>(end - start).count();
}

} // namespace

Application::Application(AppSettings settings)
    : settings_(std::move(settings)),
      display_(
          settings_.window.width,
          settings_.window.height,
          settings_.window.title.c_str()
      ),
      framebuffer_(settings_.window.width, settings_.window.height),
      depthBuffer_(settings_.window.width, settings_.window.height),
      object_{makeCubeMesh(), {}},
      pointLight_{},
      lightMarkerMesh_{makeLightMarkerMesh()},
      camera_({0.0f, 0.0f, 5.0f}, {0.0f, 0.0f, 0.0f}),
      editorUi_(display_.window(), display_.renderer()) {}

int Application::run() {
    if (!display_.valid()) {
        std::cerr << "Display initialization failed: "
                  << display_.error() << '\n';
        return 1;
    }

    if (!editorUi_.valid()) {
        std::cerr << "Editor UI initialization failed: "
                  << editorUi_.error() << '\n';
        return 1;
    }

    Uint64 lastCounter = SDL_GetPerformanceCounter();

    while (!input_.state().quitRequested) {
        const Uint64 currentCounter = SDL_GetPerformanceCounter();
        const float unboundedDeltaSeconds = static_cast<float>(
            static_cast<double>(currentCounter - lastCounter)
            / SDL_GetPerformanceFrequency()
        );
        // Avoid a large movement jump after pausing at a debugger breakpoint.
        const float deltaSeconds = std::min(unboundedDeltaSeconds, 0.1f);
        lastCounter = currentCounter;

        processInput();
        update(deltaSeconds);
        render();
    }

    return 0;
}

void Application::processInput() {
    input_.poll([this](const SDL_Event& event) {
        editorUi_.processEvent(event);
    });
    editorUi_.beginFrame();
}

void Application::update(float deltaSeconds) {
    resizeRenderTargets();

    const InputState& input = input_.state();
    const bool pointerInViewport =
        input.mouseX >= 0
        && input.mouseX < viewportWidth()
        && input.mouseY >= 0
        && input.mouseY < framebuffer_.height();

    if (pointerInViewport && !editorUi_.wantsMouse()) {
        if (input.mouseLeftHeld) {
            camera_.look(
                static_cast<float>(input.mouseDeltaX)
                    * settings_.controls.mouseLookDegreesPerPixel,
                -static_cast<float>(input.mouseDeltaY)
                    * settings_.controls.mouseLookDegreesPerPixel
            );
        }

        const Vec3 cameraToTarget = camera_.target() - camera_.position();
        const float cameraDistance = cameraToTarget.length();
        if ((input.mouseMiddleHeld || input.mouseRightHeld)
            && cameraDistance > 0.0f) {
            const float unitsPerPixel = cameraDistance * 0.0015f;
            const Vec3 cameraUp = camera_.right().cross(camera_.forward());
            const Vec3 offset =
                camera_.right()
                    * (-static_cast<float>(input.mouseDeltaX) * unitsPerPixel)
                + cameraUp
                    * (static_cast<float>(input.mouseDeltaY) * unitsPerPixel);
            camera_.translate(offset);
        }

        if (input.mouseWheelDelta != 0 && cameraDistance > 0.0f) {
            const float zoomFactor = std::pow(
                settings_.camera.zoomFactorPerWheelStep,
                -static_cast<float>(input.mouseWheelDelta)
            );
            const float newDistance = std::clamp(
                cameraDistance * zoomFactor,
                std::max(camera_.nearPlane() * 2.0f, 0.05f),
                camera_.farPlane() * 0.9f
            );
            camera_.setPosition(
                camera_.target() - camera_.forward() * newDistance
            );
        }
    }

    if (editorUi_.wantsKeyboard()) {
        return;
    }

    const float forwardInput =
        static_cast<float>(input.moveForwardHeld)
        - static_cast<float>(input.moveBackwardHeld);
    const float rightInput =
        static_cast<float>(input.moveRightHeld)
        - static_cast<float>(input.moveLeftHeld);
    Vec3 cameraMovement =
        camera_.forward() * forwardInput
        + camera_.right() * rightInput;
    if (cameraMovement.lengthSquared() > 1.0f) {
        cameraMovement = cameraMovement.normalized();
    }
    camera_.translate(
        cameraMovement
        * settings_.controls.cameraMoveSpeedUnitsPerSecond
        * deltaSeconds
    );

    const float direction =
        static_cast<float>(input.rightHeld)
        - static_cast<float>(input.leftHeld);

    object_.transform.rotationDegrees.y +=
        direction
        * settings_.controls.rotationSpeedDegreesPerSecond
        * deltaSeconds;
}

void Application::resizeRenderTargets() {
    const DisplaySize displaySize = display_.windowSize();
    const int width = std::max(1, displaySize.width);
    const int height = std::max(1, displaySize.height);

    if (framebuffer_.width() == width && framebuffer_.height() == height) {
        return;
    }

    framebuffer_.resize(width, height);
    depthBuffer_.resize(width, height);
}

int Application::viewportWidth() const {
    return std::max(1, framebuffer_.width() - EditorUi::inspectorWidth());
}

void Application::render() {
    const FrameClock::time_point clearStart = FrameClock::now();
    framebuffer_.setSampleCount(settings_.render.sampleCount);
    depthBuffer_.setSampleCount(settings_.render.sampleCount);
    framebuffer_.clear(Colors::DarkNavy);
    depthBuffer_.clear();
    const FrameClock::time_point clearEnd = FrameClock::now();

    const float aspectRatio =
        static_cast<float>(viewportWidth())
        / static_cast<float>(framebuffer_.height());
    const Mat4 viewProjection = camera_.viewProjectionMatrix(aspectRatio);
    const RenderViewport viewport{
        .x = 0,
        .y = 0,
        .width = viewportWidth(),
        .height = framebuffer_.height()
    };
    const LightingContext lighting{
        .pointLight = pointLight_,
        .cameraPosition = camera_.position(),
        .parameters = settings_.render.lighting
    };
    const FrameClock::time_point meshStart = FrameClock::now();
    renderStats_.mesh = renderer_.drawMesh3D(
        framebuffer_,
        depthBuffer_,
        object_.mesh,
        makeTransformMatrix(object_.transform),
        viewProjection,
        settings_.render,
        viewport,
        &lighting
    );

    const Transform3D lightMarkerTransform{
        .position = pointLight_.position
    };
    renderer_.drawMesh3D(
        framebuffer_,
        depthBuffer_,
        lightMarkerMesh_,
        makeTransformMatrix(lightMarkerTransform),
        viewProjection,
        settings_.render,
        viewport
    );

    const FrameClock::time_point meshEnd = FrameClock::now();

    const FrameClock::time_point axesStart = FrameClock::now();
    if (settings_.render.showWorldAxes) {
        const float axisExtent =
            camera_.position().length() + camera_.farPlane();
        renderer_.drawWorldAxes(
            framebuffer_,
            depthBuffer_,
            viewProjection,
            axisExtent,
            viewport
        );
    }
    const FrameClock::time_point axesEnd = FrameClock::now();

    const FrameClock::time_point resolveStart = FrameClock::now();
    framebuffer_.resolveSamples();
    const FrameClock::time_point resolveEnd = FrameClock::now();

    renderStats_.clearMilliseconds = elapsedMilliseconds(clearStart, clearEnd);
    renderStats_.meshMilliseconds = elapsedMilliseconds(meshStart, meshEnd);
    renderStats_.axesMilliseconds = elapsedMilliseconds(axesStart, axesEnd);
    renderStats_.resolveMilliseconds = elapsedMilliseconds(
        resolveStart,
        resolveEnd
    );

    display_.drawFramebuffer(framebuffer_);
    editorUi_.draw(
        settings_,
        object_,
        pointLight_,
        camera_,
        renderStats_
    );
    editorUi_.render(display_.renderer());
    display_.present();
}
