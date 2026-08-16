#include "application.h"

#include "colors.h"

#include <algorithm>
#include <cmath>
#include <iostream>

Application::Application(int width, int height, const char* title)
    : width_(width),
      height_(height),
      display_(width, height, title),
      framebuffer_(width, height),
      shape_{{
          {200.0f, 200.0f},
          {200.0f, 600.0f},
          {600.0f, 600.0f},
          {600.0f, 200.0f}
      }},
      pivot_(polygonCentroid(shape_)) {}

int Application::run() {
    if (!display_.valid()) {
        std::cerr << "Display initialization failed: "
                  << display_.error() << '\n';
        return 1;
    }

    Uint64 lastCounter = SDL_GetPerformanceCounter();

    while (!input_.state().quitRequested) {
        const Uint64 currentCounter = SDL_GetPerformanceCounter();
        const float deltaSeconds = static_cast<float>(
            static_cast<double>(currentCounter - lastCounter)
            / SDL_GetPerformanceFrequency()
        );
        lastCounter = currentCounter;

        processInput();
        update(deltaSeconds);
        render();
    }

    return 0;
}

void Application::processInput() {
    input_.poll();
    menu_.handleInput(input_.state(), settings_);

    if (input_.state().mouseWheelDelta == 0) {
        return;
    }

    const float oldZoom = zoom_;
    const float nextZoom = std::clamp(
        zoom_ * std::pow(
            1.1f,
            static_cast<float>(input_.state().mouseWheelDelta)
        ),
        0.2f,
        8.0f
    );

    // Keep the world point currently under the cursor fixed on screen.
    const Vec2 cursor{
        static_cast<float>(input_.state().mouseX),
        static_cast<float>(input_.state().mouseY)
    };
    const Vec2 worldUnderCursor = (cursor - cameraOffset_) / oldZoom;
    zoom_ = nextZoom;
    cameraOffset_ = cursor - worldUnderCursor * zoom_;
}

void Application::update(float deltaSeconds) {
    const float direction =
        static_cast<float>(input_.state().rightHeld)
        - static_cast<float>(input_.state().leftHeld);

    angleDegrees_ +=
        direction
        * settings_.rotationSpeedDegreesPerSecond
        * deltaSeconds;
}

void Application::render() {
    framebuffer_.clear(Colors::DarkNavy);

    const Transform2D objectTransform{
        {},
        pivot_,
        {1.0f, 1.0f},
        angleDegrees_
    };

    const Mat3 transform =
        makeCameraMatrix(cameraOffset_, zoom_)
        * makeTransformMatrix(objectTransform);

    const Polygon transformed = transformPolygon(shape_, transform);

    renderer_.drawPolygon(
        framebuffer_,
        transformed,
        Colors::Red,
        settings_
    );

    menu_.draw(framebuffer_, settings_);
    display_.present(framebuffer_);
}
