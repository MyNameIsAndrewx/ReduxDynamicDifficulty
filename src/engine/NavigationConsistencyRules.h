#pragma once

#include <algorithm>
#include <cmath>
#include "core/Difficulty.h"

namespace rdd219 {

inline float factor(
    rdd::Mode mode,
    unsigned rank
) noexcept {

    if(rank < 1 || rank > 15)
        return 1.0f;

    const float progress =
        (15.0f - static_cast<float>(rank)) / 14.0f;

    switch(mode) {

        case rdd::Mode::Easy:
            return 1.0f + 0.02f * progress;

        case rdd::Mode::Normal:
            return 1.02f + 0.03f * progress;

        case rdd::Mode::Hard:
            return 1.03f + 0.07f * progress;

        case rdd::Mode::Nightmare:
            return 1.05f + 0.10f * progress;

        case rdd::Mode::Impossible:
            return 1.08f + 0.12f * progress;

        default:
            return 1.0f;
    }
}

inline float apply(
    float native,
    rdd::Mode mode,
    unsigned rank,
    bool authorized,
    bool preview
) noexcept {

    if(!authorized || preview)
        return native;

    if(!std::isfinite(native))
        return native;

    if(native < 30.0f || native > 80.0f)
        return native;

    return std::max(
        native,
        std::min(
            80.0f,
            native * factor(mode, rank)
        )
    );
}

}
