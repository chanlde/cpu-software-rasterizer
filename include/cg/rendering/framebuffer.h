#pragma once

#include "cg/rendering/pixel.h"
#include "cg/rendering/sample_count.h"

#include <algorithm>
#include <cassert>
#include <vector>

class Framebuffer {
public:
    /** Creates a CPU-side color buffer with the given dimensions. */
    Framebuffer(int width, int height)
        : width_(validDimension(width)),
          height_(validDimension(height)),
          pixels_(pixelCount(width_, height_)) {}

    int width() const { return width_; }
    int height() const { return height_; }
    SampleCount sampleCount() const { return sampleCount_; }

    /** Selects per-pixel sample storage while preserving the current image. */
    void setSampleCount(SampleCount sampleCount) {
        assert(isValidSampleCount(sampleCount));
        if (!isValidSampleCount(sampleCount) || sampleCount_ == sampleCount) {
            return;
        }

        sampleCount_ = sampleCount;
        const std::size_t count = sampleCountValue(sampleCount_);
        if (sampleCount_ == SampleCount::One) {
            samplePixels_.clear();
            return;
        }

        samplePixels_.resize(pixels_.size() * count);
        for (std::size_t pixelIndex = 0;
             pixelIndex < pixels_.size();
             ++pixelIndex) {
            const std::size_t firstSample = pixelIndex * count;
            for (std::size_t sample = 0; sample < count; ++sample) {
                samplePixels_[firstSample + sample] = pixels_[pixelIndex];
            }
        }
    }

    /** Reallocates the buffer when the application viewport changes size. */
    void resize(int width, int height) {
        width_ = validDimension(width);
        height_ = validDimension(height);
        pixels_.resize(pixelCount(width_, height_));
        if (sampleCount_ != SampleCount::One) {
            samplePixels_.resize(
                pixels_.size() * sampleCountValue(sampleCount_)
            );
        }
    }

    /** Fills every pixel with one packed ARGB color. */
    void clear(Pixel color) {
        std::fill(pixels_.begin(), pixels_.end(), color);
        std::fill(samplePixels_.begin(), samplePixels_.end(), color);
    }

    /** Writes one pixel; coordinates outside the buffer are ignored. */
    void putPixel(int x, int y, Pixel color) {
        if (x < 0 || x >= width_ || y < 0 || y >= height_) {
            return;
        }

        const std::size_t index = pixelIndex(x, y);
        pixels_[index] = color;
        if (sampleCount_ != SampleCount::One) {
            const std::size_t count = sampleCountValue(sampleCount_);
            const std::size_t firstSample = index * count;
            for (std::size_t sample = 0; sample < count; ++sample) {
                samplePixels_[firstSample + sample] = color;
            }
        }
    }

    Pixel getSample(int x, int y, int sample) const {
        assert(contains(x, y));
        assert(sample >= 0);
        assert(
            static_cast<std::size_t>(sample)
            < sampleCountValue(sampleCount_)
        );
        const std::size_t index = pixelIndex(x, y);
        return sampleCount_ == SampleCount::One
            ? pixels_[index]
            : samplePixels_[sampleIndex(index, sample)];
    }

    void putSample(int x, int y, int sample, Pixel color) {
        assert(contains(x, y));
        assert(sample >= 0);
        assert(
            static_cast<std::size_t>(sample)
            < sampleCountValue(sampleCount_)
        );
        const std::size_t index = pixelIndex(x, y);
        if (sampleCount_ == SampleCount::One) {
            pixels_[index] = color;
            return;
        }
        samplePixels_[sampleIndex(index, sample)] = color;
    }

    /** Averages all color samples into the displayable one-pixel buffer. */
    void resolveSamples() {
        if (sampleCount_ == SampleCount::One) {
            return;
        }

        const std::size_t count = sampleCountValue(sampleCount_);

        for (std::size_t pixelIndex = 0;
             pixelIndex < pixels_.size();
             ++pixelIndex) {
            std::uint32_t alpha = 0;
            std::uint32_t red = 0;
            std::uint32_t green = 0;
            std::uint32_t blue = 0;
            const std::size_t firstSample = pixelIndex * count;
            for (std::size_t sample = 0; sample < count; ++sample) {
                const Pixel color = samplePixels_[firstSample + sample];
                alpha += (color >> 24) & 0xFFu;
                red += (color >> 16) & 0xFFu;
                green += (color >> 8) & 0xFFu;
                blue += color & 0xFFu;
            }

            const auto average = [count](std::uint32_t sum) {
                const auto divisor = static_cast<std::uint32_t>(count);
                return (sum + divisor / 2) / divisor;
            };
            pixels_[pixelIndex] =
                (average(alpha) << 24)
                | (average(red) << 16)
                | (average(green) << 8)
                | average(blue);
        }
    }

    /** Reads one pixel; coordinates must be inside the buffer. */
    Pixel getPixel(int x, int y) const {
        assert(contains(x, y));
        return pixels_[pixelIndex(x, y)];
    }

    /** Fills an axis-aligned rectangle, clipping it to the framebuffer. */
    void fillRect(int x, int y, int width, int height, Pixel color) {
        const int left = std::max(0, x);
        const int top = std::max(0, y);
        const int right = std::min(width_, x + width);
        const int bottom = std::min(height_, y + height);

        for (int row = top; row < bottom; ++row) {
            for (int column = left; column < right; ++column) {
                putPixel(column, row, color);
            }
        }
    }

    const Pixel* data() const { return pixels_.data(); }
    Pixel* data() { return pixels_.data(); }
    int pitchBytes() const { return width_ * static_cast<int>(sizeof(Pixel)); }

private:
    static int validDimension(int value) {
        assert(value > 0);
        return std::max(1, value);
    }

    static std::size_t pixelCount(int width, int height) {
        return static_cast<std::size_t>(width)
            * static_cast<std::size_t>(height);
    }

    std::size_t pixelIndex(int x, int y) const {
        return static_cast<std::size_t>(y)
            * static_cast<std::size_t>(width_)
            + static_cast<std::size_t>(x);
    }

    bool contains(int x, int y) const {
        return x >= 0 && x < width_ && y >= 0 && y < height_;
    }

    std::size_t sampleIndex(std::size_t pixel, int sample) const {
        return pixel * sampleCountValue(sampleCount_)
            + static_cast<std::size_t>(sample);
    }

    int width_;
    int height_;
    SampleCount sampleCount_ = SampleCount::One;
    std::vector<Pixel> pixels_;
    std::vector<Pixel> samplePixels_;
};
