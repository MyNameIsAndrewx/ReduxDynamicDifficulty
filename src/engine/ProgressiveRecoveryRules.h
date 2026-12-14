#pragma once

#include "core/Difficulty.h"

namespace rdd222 {

struct RecoveryPolicy {
    float threshold;
    float duration;
    float cooldown;
    bool enabled;
};

inline RecoveryPolicy policy(
    rdd::Mode mode,
    unsigned rank
) noexcept {

    if(rank<1 || rank>15)
        return {0,0,0,false};

    RecoveryPolicy p{0,0,0,false};

    switch(mode) {

        case rdd::Mode::Easy:
            p={6.f,.8f,20.f,true};
            break;

        case rdd::Mode::Normal:
            p={4.5f,1.f,15.f,true};
            break;

        case rdd::Mode::Hard:
            p={3.f,1.2f,12.f,true};
            break;

        case rdd::Mode::Nightmare:
            p={2.f,1.4f,10.f,true};
            break;

        case rdd::Mode::Impossible:
            p={1.5f,1.6f,8.f,true};
            break;

        default:
            return p;
    }

    const float progress=
        (15.f-static_cast<float>(rank))/14.f;

    p.duration *= .75f+.25f*progress;
    p.cooldown *= 1.5f-.5f*progress;

    return p;
}

}
