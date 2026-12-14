#pragma once
#include <algorithm>
#include <array>
#include "core/Difficulty.h"

namespace rdd242 {

inline double performance(
    rdd::Mode mode,
    unsigned rank,
    bool speed
) noexcept {

    if(rank < 1 || rank > 15)
        return 1.0;

    constexpr std::array<unsigned,6> ranks{
        15,12,9,6,3,1
    };

    std::array<double,6> curve{};

    switch(mode) {

        case rdd::Mode::Easy:
            curve = {
                0.80,0.832142857,0.864285714,
                0.896428571,0.928571429,0.95
            };
            break;

        case rdd::Mode::Normal:
            curve = {
                0.90,0.921428571,0.942857143,
                0.964285714,0.985714286,1.00
            };
            break;

        case rdd::Mode::Hard:
            curve = {
                1.00,1.05,1.10,1.15,1.20,1.25
            };
            break;

        case rdd::Mode::Nightmare:
            curve = {
                1.10,1.18,1.26,1.34,1.42,1.50
            };
            break;

        case rdd::Mode::Impossible:
            curve = {
                1.20,1.30,1.40,1.50,1.56,1.60
            };
            break;

        default:
            return 1.0;
    }

    double factor = curve.back();

    for(unsigned i=0; i+1<ranks.size(); ++i) {

        if(rank <= ranks[i] &&
           rank >= ranks[i+1]) {

            double progress =
                double(ranks[i]-rank) /
                double(ranks[i]-ranks[i+1]);

            factor = curve[i] +
                (curve[i+1]-curve[i])*progress;

            break;
        }
    }

    if(speed)
        factor = 1.0 + (factor-1.0)*0.5;

    return std::clamp(factor,0.80,1.60);
}

}
