#pragma once

#include <algorithm>
#include <cstdint>
#include <vector>

using Pixel = std::uint32_t;

class Framebuffer {
public:
    /** Creates a CPU-side color buffer with the given dimensions. */
    Framebuffer(int width, int height)
        : width_(width), height_(height), pixels_(width * height) {}

    int width() const { return width_; }
    int height() const { return height_; }

    /** Fills every pixel with one packed ARGB color. */
    void clear(Pixel color) {
        std::fill(pixels_.begin(), pixels_.end(), color);
    }

    /** Writes one pixel; coordinates outside the buffer are ignored. */
    void putPixel(int x, int y, Pixel color) {
        if (x < 0 || x >= width_ || y < 0 || y >= height_) {
            return;
        }

        pixels_[static_cast<std::size_t>(y) * width_ + x] = color;
    }

    /** Reads one pixel; coordinates must be inside the buffer. */
    Pixel getPixel(int x, int y) const {
        return pixels_[static_cast<std::size_t>(y) * width_ + x];
    }

    /** Fills an axis-aligned rectangle, clipping it to the framebuffer. */
    void fillRect(int x, int y, int width, int height, Pixel color) {
        const int left = std::max(0, x);
        const int top = std::max(0, y);
        const int right = std::min(width_, x + width);
        const int bottom = std::min(height_, y + height);

        for (int row = top; row < bottom; ++row) {
            for (int column = left; column < right; ++column) {
                pixels_[static_cast<std::size_t>(row) * width_ + column] = color;
            }
        }
    }

    const Pixel* data() const { return pixels_.data(); }
    Pixel* data() { return pixels_.data(); }
    int pitchBytes() const { return width_ * static_cast<int>(sizeof(Pixel)); }

private:
    int width_;
    int height_;
    std::vector<Pixel> pixels_;
};
