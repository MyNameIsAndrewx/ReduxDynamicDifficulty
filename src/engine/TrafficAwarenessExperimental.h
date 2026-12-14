#pragma once
#include "TrafficAwarenessPolicy.h"

namespace rdd215 {

inline float experimentalLimit(rdd::Mode mode) noexcept {

    switch(mode) {

        case rdd::Mode::Easy:
            return 1.05f;

        case rdd::Mode::Normal:
            return 1.15f;

        case rdd::Mode::Hard:
            return 1.20f;

        case rdd::Mode::Nightmare:
            return 1.25f;

        case rdd::Mode::Impossible:
            return 1.30f;

        default:
            return 1.00f;
    }
}


inline rdd214::Decision evaluate(
    float native,
    rdd::Mode mode,
    int rank,
    const rdd214::Config& config,
    bool authorized,
    bool preview
) noexcept {

    auto d = rdd214::evaluate(
        native, mode, rank,
        config, authorized, preview
    );

    if(d.intervention) {
        d.applied = std::min(
            d.applied,
            std::min(80.f, native * experimentalLimit(mode))
        );

        d.applied = std::max(
            native, d.applied
        );

        d.intervention = d.applied > native;
    }

    return d;
}

}
