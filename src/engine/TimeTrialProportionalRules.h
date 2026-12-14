#pragma once

#include <cmath>

namespace rdd206 {

inline bool validFactor(double factor) {
    return std::isfinite(factor)
        && factor >= 0.65
        && factor <= 1.50;
}

inline bool validAmount(float amount) {
    return std::isfinite(amount)
        && amount >= 0.0f
        && amount <= 86400.0f;
}

inline float scaleAmount(
    float amount,
    double factor
) {
    if (!validAmount(amount) ||
        !validFactor(factor) ||
        factor == 1.0)
        return amount;

    return static_cast<float>(
        double(amount) * factor
    );
}

inline float initialTime(
    float original,
    double factor
) {
    return scaleAmount(original, factor);
}

inline float checkpointBonus(
    float original,
    double factor
) {
    return scaleAmount(original, factor);
}

}
