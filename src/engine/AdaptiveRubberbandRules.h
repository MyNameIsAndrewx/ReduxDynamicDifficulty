#pragma once

#include <algorithm>
#include <cmath>
#include "core/Difficulty.h"

namespace rdd226 {

inline float maximumBonus(
    rdd::Mode mode,
    unsigned rank
) noexcept {

    if(rank<1 || rank>15)
        return 0.f;

    float maximum=0.f;

    switch(mode) {

        case rdd::Mode::Easy:
            maximum=.01f;
            break;

        case rdd::Mode::Normal:
            maximum=.03f;
            break;

        case rdd::Mode::Hard:
            maximum=.06f;
            break;

        case rdd::Mode::Nightmare:
            maximum=.09f;
            break;

        case rdd::Mode::Impossible:
            maximum=.12f;
            break;

        default:
            return 0.f;
    }

    const float progress=
        (15.f-static_cast<float>(rank))/14.f;

    return maximum*(.5f+.5f*progress);
}

inline float bonus(
    rdd::Mode mode,
    unsigned rank,
    float gapSeconds,
    bool authorized,
    bool preview,
    bool recovering
) noexcept {

    if(!authorized ||
       preview ||
       recovering ||
       !std::isfinite(gapSeconds))
        return 0.f;

    if(gapSeconds<=1.5f)
        return 0.f;

    const float maximum=maximumBonus(mode,rank);

    const float t=std::clamp(
        (gapSeconds-1.5f)/8.5f,
        0.f,
        1.f
    );

    return maximum*t*t*(3.f-2.f*t);
}

inline float multiplier(
    rdd::Mode mode,
    unsigned rank,
    float gapSeconds,
    bool authorized,
    bool preview,
    bool recovering
) noexcept {

    return 1.f+bonus(
        mode,
        rank,
        gapSeconds,
        authorized,
        preview,
        recovering
    );
}

}
