#include "ui/menu.h"

#include "colors.h"
#include "ui/bitmap_font.h"

#include <string_view>

namespace {

struct Button {
    int x;
    int width;
};

constexpr Button kSampleCountButton{8, 100};
constexpr Button kBoundsButton{116, 100};
constexpr Button kWireframeButton{224, 116};

bool contains(const Button& button, const InputState& input) {
    return input.mouseX >= button.x
        && input.mouseX < button.x + button.width
        && input.mouseY >= 0
        && input.mouseY < MenuBar::height;
}

void drawButton(
    Framebuffer& framebuffer,
    const Button& button,
    std::string_view label,
    bool active
) {
    const Pixel background = active ? Colors::Amber : Colors::Black;
    const Pixel foreground = active ? Colors::Black : Colors::White;

    framebuffer.fillRect(
        button.x,
        4,
        button.width,
        MenuBar::height - 8,
        background
    );

    drawText(framebuffer, button.x + 8, 12, label, foreground);
}

} // namespace

void MenuBar::handleInput(
    const InputState& input,
    RenderSettings& settings
) {
    if (!input.mouseLeftPressed || input.mouseY >= height) {
        return;
    }

    if (contains(kSampleCountButton, input)) {
        if (settings.sampleCount == SampleCount::One) {
            settings.sampleCount = SampleCount::Four;
        } else if (settings.sampleCount == SampleCount::Four) {
            settings.sampleCount = SampleCount::Sixteen;
        } else {
            settings.sampleCount = SampleCount::One;
        }
    } else if (contains(kBoundsButton, input)) {
        settings.showBoundingBox = !settings.showBoundingBox;
    } else if (contains(kWireframeButton, input)) {
        settings.showWireframe = !settings.showWireframe;
    }
}

void MenuBar::draw(
    Framebuffer& framebuffer,
    const RenderSettings& settings
) const {
    framebuffer.fillRect(0, 0, framebuffer.width(), height, Colors::DarkNavy);

    const std::string_view sampleLabel =
        settings.sampleCount == SampleCount::One
            ? "S:1"
            : settings.sampleCount == SampleCount::Four
                ? "S:4"
                : "S:16";

    drawButton(
        framebuffer,
        kSampleCountButton,
        sampleLabel,
        settings.sampleCount != SampleCount::One
    );

    drawButton(
        framebuffer,
        kBoundsButton,
        settings.showBoundingBox ? "BOX:ON" : "BOX:OFF",
        settings.showBoundingBox
    );

    drawButton(
        framebuffer,
        kWireframeButton,
        settings.showWireframe ? "WIRE:ON" : "WIRE:OFF",
        settings.showWireframe
    );
}
