#pragma once

#include <cmath>

namespace rdd245 {

struct DrivingSample {
    bool valid = false;
    float requested = 0.f;
    float nominalLimit = 0.f;
    float ratio = 0.f;
};

inline DrivingSample observe(
    float requested,
    float nominalLimit
) noexcept {

    DrivingSample result{};

    if (!std::isfinite(requested) ||
        !std::isfinite(nominalLimit) ||
        requested < 0.f ||
        nominalLimit <= 0.f) {
        return result;
    }

    const float ratio = requested / nominalLimit;

    if (!std::isfinite(ratio))
        return result;

    result.valid = true;
    result.requested = requested;
    result.nominalLimit = nominalLimit;
    result.ratio = ratio;

    return result;
}

}
