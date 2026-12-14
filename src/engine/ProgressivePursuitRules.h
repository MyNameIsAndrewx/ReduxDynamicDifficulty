#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include "core/Difficulty.h"

namespace rdd237 {

inline unsigned targetPopulation(
    rdd::Mode mode,
    unsigned rank,
    unsigned heat,
    unsigned capacity
) noexcept {

    if(rank < 1 || rank > 15 ||
       heat < 1 || heat > 10 ||
       capacity < 1 || capacity > 256)
        return 0;

    constexpr std::array<unsigned,10> easy{
        1,2,2,3,3,4,4,5,5,6
    };

    constexpr std::array<unsigned,10> normal{
        2,2,3,3,4,5,5,6,7,7
    };

    constexpr std::array<unsigned,10> hard{
        2,3,4,4,5,6,7,7,8,8
    };

    constexpr std::array<unsigned,10> nightmare{
        3,4,5,5,6,7,8,8,8,8
    };

    constexpr std::array<unsigned,10> impossible{
        4,5,6,6,7,8,8,8,8,8
    };

    unsigned base=0;

    switch(mode) {

        case rdd::Mode::Easy:
            base=easy[heat-1];
            break;

        case rdd::Mode::Normal:
            base=normal[heat-1];
            break;

        case rdd::Mode::Hard:
            base=hard[heat-1];
            break;

        case rdd::Mode::Nightmare:
            base=nightmare[heat-1];
            break;

        case rdd::Mode::Impossible:
            base=impossible[heat-1];
            break;

        default:
            return 0;
    }

    const double progress=
        (15.0-static_cast<double>(rank))/14.0;

    const double factor=
        0.65+0.35*progress;

    const unsigned target=
        std::max(
            1u,
            static_cast<unsigned>(
                std::lround(base*factor)
            )
        );

    return std::min(
        target,
        std::min(capacity,8u)
    );
}

}
