#pragma once

#include "cg/rendering/sample_count.h"

#include <algorithm>
#include <cassert>
#include <utility>
#include <vector>

/** CPU-side per-pixel depth buffer using the NDC depth range [0, 1]. */
class DepthBuffer {
public:
    DepthBuffer(int width, int height)
        : width_(validDimension(width)),
          height_(validDimension(height)),
          depths_(pixelCount(width_, height_), 1.0f) {}

    int width() const { return width_; }
    int height() const { return height_; }
    SampleCount sampleCount() const { return sampleCount_; }

    /** Selects per-pixel sample storage while preserving current depths. */
    void setSampleCount(SampleCount sampleCount) {
        assert(isValidSampleCount(sampleCount));
        if (!isValidSampleCount(sampleCount) || sampleCount_ == sampleCount) {
            return;
        }

        const std::size_t requestedCount = sampleCountValue(sampleCount);
        std::vector<float> replacement(
            pixelCount(width_, height_) * requestedCount
        );
        for (int y = 0; y < height_; ++y) {
            for (int x = 0; x < width_; ++x) {
                const float depth = get(x, y);
                const std::size_t firstSample =
                    pixelIndex(x, y) * requestedCount;
                for (std::size_t sample = 0;
                     sample < requestedCount;
                     ++sample) {
                    replacement[firstSample + sample] = depth;
                }
            }
        }
        sampleCount_ = sampleCount;
        depths_ = std::move(replacement);
    }

    void resize(int width, int height) {
        width_ = validDimension(width);
        height_ = validDimension(height);
        depths_.resize(
            pixelCount(width_, height_) * sampleCountValue(sampleCount_)
        );
    }

    void clear(float depth = 1.0f) {
        std::fill(depths_.begin(), depths_.end(), depth);
    }

    float get(int x, int y) const {
        assert(contains(x, y));
        const std::size_t count = sampleCountValue(sampleCount_);
        const std::size_t firstSample =
            pixelIndex(x, y) * count;
        float closest = depths_[firstSample];
        for (std::size_t sample = 1; sample < count; ++sample) {
            closest = std::min(closest, depths_[firstSample + sample]);
        }
        return closest;
    }

    void set(int x, int y, float depth) {
        assert(contains(x, y));
        const std::size_t count = sampleCountValue(sampleCount_);
        const std::size_t firstSample =
            pixelIndex(x, y) * count;
        for (std::size_t sample = 0; sample < count; ++sample) {
            depths_[firstSample + sample] = depth;
        }
    }

    float getSample(int x, int y, int sample) const {
        assert(contains(x, y));
        assert(sample >= 0);
        assert(
            static_cast<std::size_t>(sample)
            < sampleCountValue(sampleCount_)
        );
        return depths_[sampleIndex(x, y, sample)];
    }

    void setSample(int x, int y, int sample, float depth) {
        assert(contains(x, y));
        assert(sample >= 0);
        assert(
            static_cast<std::size_t>(sample)
            < sampleCountValue(sampleCount_)
        );
        depths_[sampleIndex(x, y, sample)] = depth;
    }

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

    std::size_t sampleIndex(int x, int y, int sample) const {
        return pixelIndex(x, y) * sampleCountValue(sampleCount_)
            + static_cast<std::size_t>(sample);
    }

    int width_;
    int height_;
    SampleCount sampleCount_ = SampleCount::One;
    std::vector<float> depths_;
};
