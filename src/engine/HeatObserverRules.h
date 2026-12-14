#pragma once
#include <cmath>

namespace rdd241 {

struct HeatObservation {
    bool playerValid = false;
    bool candidateValid = false;
    bool confirmed = false;
    float rawHeat = 0.0f;
    unsigned heatLevel = 0;
};

inline bool validHeat(float value) noexcept {
    return std::isfinite(value)
        && value >= 1.0f
        && value <= 10.0f;
}

inline HeatObservation observe(
    bool playerValid,
    float value
) noexcept {

    HeatObservation result{};
    result.playerValid = playerValid;

    if (!playerValid || !validHeat(value))
        return result;

    result.rawHeat = value;
    result.candidateValid = true;

    return result;
}

inline bool matchesDisplayedHeat(
    const HeatObservation& observation,
    unsigned displayedHeat
) noexcept {

    if (!observation.candidateValid ||
        displayedHeat < 1 ||
        displayedHeat > 10)
        return false;

    return std::abs(
        observation.rawHeat -
        static_cast<float>(displayedHeat)
    ) < 0.01f;
}

}
