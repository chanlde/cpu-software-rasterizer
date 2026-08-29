#pragma once

#include <cstddef>
#include <cstdint>

/** Supported square multisample grids: 1x1, 2x2 and 4x4. */
enum class SampleCount : std::uint8_t {
    One = 1,
    Four = 4,
    Sixteen = 16
};

constexpr bool isValidSampleCount(SampleCount sampleCount) {
    return sampleCount == SampleCount::One
        || sampleCount == SampleCount::Four
        || sampleCount == SampleCount::Sixteen;
}

constexpr std::size_t sampleCountValue(SampleCount sampleCount) {
    return static_cast<std::size_t>(sampleCount);
}

constexpr int sampleGridWidth(SampleCount sampleCount) {
    switch (sampleCount) {
    case SampleCount::One:
        return 1;
    case SampleCount::Four:
        return 2;
    case SampleCount::Sixteen:
        return 4;
    }
    return 0;
}
