#pragma once
#include "core/Difficulty.h"
#include <algorithm>
#include <cmath>

namespace rdd159 {

inline float strength(rdd::Mode mode) noexcept {
    using rdd::Mode;

    switch(mode) {
        case Mode::Easy:       return .25f;
        case Mode::Normal:     return .40f;
        case Mode::Hard:       return .425f;
        case Mode::Nightmare:  return .45f;
        case Mode::Impossible: return .85f;
        case Mode::Custom:     return .65f;
        default:               return 0.f;
    }
}

inline float assist(
    float native,
    float boosted,
    float heading,
    rdd::Mode mode,
    bool stability=false
) noexcept {

    const float intensity = strength(mode);

    if(intensity <= 0.f)
        return boosted;

    if(!std::isfinite(native) ||
       !std::isfinite(boosted) ||
       !std::isfinite(heading) ||
       native <= 0.f ||
       boosted <= native ||
       std::abs(heading) > 2.f)
        return boosted;

    const float t = std::clamp(
        (std::abs(heading)-.15f)/.45f,
        0.f, 1.f
    );

    const float correction = stability
        ? t*t*(3.f-2.f*t)
        : t;

    return std::clamp(
        boosted -
        (boosted-native)*correction*intensity,
        native,
        boosted
    );
}

}

namespace rdd162 {

inline float strength(rdd::Mode mode) noexcept {
    using rdd::Mode;

    switch(mode) {
        case Mode::Easy:       return .05f;
        case Mode::Normal:     return .08f;
        case Mode::Hard:       return .08f;
        case Mode::Nightmare:  return .08f;
        case Mode::Impossible: return .15f;
        case Mode::Custom:     return .12f;
        default:               return 0.f;
    }
}

inline float velocityBalance(
    float native,
    float boosted,
    float error,
    rdd::Mode mode
) noexcept {

    const float intensity = strength(mode);

    if(intensity <= 0.f)
        return boosted;

    if(!std::isfinite(native) ||
       !std::isfinite(boosted) ||
       !std::isfinite(error) ||
       native <= 0.f ||
       boosted <= native ||
       std::abs(error) > 100.f)
        return boosted;

    const float t = std::clamp(
        (std::abs(error)-5.f)/20.f,
        0.f, 1.f
    );

    const float smooth = t*t*(3.f-2.f*t);

    return std::clamp(
        boosted -
        (boosted-native)*smooth*intensity,
        native,
        boosted
    );
}

}
