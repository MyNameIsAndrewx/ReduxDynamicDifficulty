#pragma once
#include "core/Difficulty.h"
#include <algorithm>
#include <cmath>

namespace rdd213 {

inline double factor(rdd::Mode mode, int rank) noexcept {

    if(rank < 1 || rank > 15)
        return 1.0;

    const double progress = (15.0-rank)/14.0;

    double first = 1.0;
    double last = 1.0;

    switch(mode) {

        case rdd::Mode::Easy:
            first=1.00;
            last=1.05;
            break;

        case rdd::Mode::Normal:
            first=1.05;
            last=1.15;
            break;

        case rdd::Mode::Hard:
            first=1.10;
            last=1.30;
            break;

        case rdd::Mode::Nightmare:
            first=1.20;
            last=1.45;
            break;

        case rdd::Mode::Impossible:
            first=1.30;
            last=1.60;
            break;

        default:
            return 1.0;
    }

    return first+(last-first)*progress;
}

inline float proposed(
    float native,
    rdd::Mode mode,
    int rank
) noexcept {

    if(!std::isfinite(native) ||
       native<30.f ||
       native>80.f)
        return native;

    const double f=factor(mode,rank);

    if(f<=1.0)
        return native;

    return std::min(
        100.f,
        static_cast<float>(native*f)
    );
}

}
