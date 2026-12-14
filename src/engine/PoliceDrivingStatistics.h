#pragma once
#include <algorithm>
#include <array>
#include <cstdint>
#include "PoliceDrivingAnalytics.h"

namespace rdd245 {

struct DrivingStatistics {
    uint64_t samples = 0;
    uint64_t rejected = 0;

    uint64_t zeroSamples = 0;
    uint64_t positiveSamples = 0;

    double ratioSum = 0.0;
    double positiveRatioSum = 0.0;

    float minRatio = 0.f;
    float maxRatio = 0.f;

    std::array<uint64_t,5> distribution{};

    void add(const DrivingSample& sample) noexcept {

        if (!sample.valid) {
            ++rejected;
            return;
        }

        if (samples == 0) {
            minRatio = sample.ratio;
            maxRatio = sample.ratio;
        } else {
            minRatio = std::min(minRatio,sample.ratio);
            maxRatio = std::max(maxRatio,sample.ratio);
        }

        ++samples;
        ratioSum += sample.ratio;

        if (sample.requested == 0.f) {
            ++zeroSamples;
            return;
        }

        ++positiveSamples;
        positiveRatioSum += sample.ratio;

        unsigned bucket = 4;

        if (sample.ratio < 0.25f) bucket = 0;
        else if (sample.ratio < 0.50f) bucket = 1;
        else if (sample.ratio < 0.75f) bucket = 2;
        else if (sample.ratio < 1.00f) bucket = 3;

        ++distribution[bucket];
    }

    double meanRatio() const noexcept {
        return samples
            ? ratioSum / static_cast<double>(samples)
            : 0.0;
    }

    double positiveMeanRatio() const noexcept {
        return positiveSamples
            ? positiveRatioSum /
              static_cast<double>(positiveSamples)
            : 0.0;
    }

    void reset() noexcept {
        *this = DrivingStatistics{};
    }
};

}
