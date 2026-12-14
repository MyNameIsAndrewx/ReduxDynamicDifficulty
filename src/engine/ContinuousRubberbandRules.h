#pragma once

#include <algorithm>
#include <cmath>

namespace rdd235 {

inline float smoothBonus(
    float previous,
    float target,
    float maximum,
    float dt
) noexcept {

    if(!std::isfinite(previous) ||
       !std::isfinite(target) ||
       !std::isfinite(maximum) ||
       !std::isfinite(dt) ||
       maximum<=0.f ||
       dt<0.f)
        return 0.f;

    previous=std::clamp(previous,0.f,maximum);
    target=std::clamp(target,0.f,maximum);

    dt=std::min(dt,0.5f);

    const float riseTime=2.5f;
    const float fallTime=1.5f;

    const float tau=
        target>previous?riseTime:fallTime;

    const float alpha=
        1.f-std::exp(-dt/tau);

    const float result=
        previous+(target-previous)*alpha;

    return std::clamp(result,0.f,maximum);
}

}
