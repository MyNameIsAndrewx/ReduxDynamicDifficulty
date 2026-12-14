#include "ProgressiveRecoveryRules.h"
#include <cassert>
#include <cmath>
#include <iostream>

int main() {

    unsigned checks=0;

    auto verify=[&](bool valid) {
        assert(valid);
        ++checks;
    };

    const rdd::Mode modes[]={
        rdd::Mode::Easy,
        rdd::Mode::Normal,
        rdd::Mode::Hard,
        rdd::Mode::Nightmare,
        rdd::Mode::Impossible
    };

    for(auto mode:modes) {

        for(unsigned rank=1;rank<=15;++rank) {

            auto p=rdd222::policy(mode,rank);

            verify(p.enabled);
            verify(std::isfinite(p.duration));
            verify(std::isfinite(p.cooldown));
            verify(p.threshold>=1.5f);
            verify(p.duration>=.6f);
            verify(p.duration<=1.6f);
            verify(p.cooldown>=8.f);
            verify(p.cooldown<=30.f);

            if(rank>1) {

                auto next=rdd222::policy(mode,rank-1);

                verify(next.duration>=p.duration);
                verify(next.cooldown<=p.cooldown);
            }
        }
    }

    verify(!rdd222::policy(
        rdd::Mode::Original,11
    ).enabled);

    verify(!rdd222::policy(
        rdd::Mode::Custom,11
    ).enabled);

    verify(!rdd222::policy(
        rdd::Mode::Hard,0
    ).enabled);

    verify(!rdd222::policy(
        rdd::Mode::Hard,16
    ).enabled);

    const auto hard=rdd222::policy(
        rdd::Mode::Hard,11
    );

    verify(std::abs(hard.threshold-3.f)<.001f);
    verify(std::abs(hard.duration-.985714f)<.001f);
    verify(std::abs(hard.cooldown-16.285714f)<.001f);

    std::cout
        <<"PASS: "<<checks
        <<" progressive recovery checks\n";

    return 0;
}
