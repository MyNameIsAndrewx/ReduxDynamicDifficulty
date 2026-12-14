#pragma once
#include "core/Difficulty.h"
#include <cmath>
namespace rdd {
// Only scale an original return value, never previously scaled storage.
inline float racerValue(float original, const Plan& p, bool speed, bool careerRace, bool racer) noexcept {
    if (!p.active || p.preview || !careerRace || !racer || !std::isfinite(original) || original <= 0) return original;
    const double factor = speed ? p.topSpeed : p.acceleration;
    if (!std::isfinite(factor) || factor < .5 || factor > 1.5) return original;
    const double result = original * factor;
    if (!std::isfinite(result) || result > 3.402823466e38) return original;
    return static_cast<float>(result);
}
}
