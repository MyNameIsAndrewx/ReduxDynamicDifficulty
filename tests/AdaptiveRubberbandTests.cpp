#include "AdaptiveRubberbandRules.h"
#include <cassert>
#include <iostream>
#include <limits>

int main() {

    unsigned checks=0;

    auto verify=[&](bool condition) {
        assert(condition);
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

            const float cap=
                rdd226::maximumBonus(mode,rank);

            float previous=0.f;

            for(int step=-20;step<=80;++step) {

                const float gap=step*.25f;

                const float value=rdd226::bonus(
                    mode,rank,gap,true,false,false
                );

                verify(std::isfinite(value));
                verify(value>=0.f);
                verify(value<=cap+.000001f);
                verify(value>=previous-.000001f);

                previous=value;

                if(gap<=1.5f)
                    verify(value==0.f);

                verify(rdd226::bonus(
                    mode,rank,gap,false,false,false
                )==0.f);

                verify(rdd226::bonus(
                    mode,rank,gap,true,true,false
                )==0.f);

                verify(rdd226::bonus(
                    mode,rank,gap,true,false,true
                )==0.f);
            }

            if(rank>1)
                verify(
                    rdd226::maximumBonus(mode,rank-1)
                    >=cap
                );
        }
    }

    using rdd::Mode;

    verify(rdd226::maximumBonus(Mode::Original,11)==0);
    verify(rdd226::maximumBonus(Mode::Custom,11)==0);
    verify(rdd226::maximumBonus(Mode::Hard,0)==0);
    verify(rdd226::maximumBonus(Mode::Hard,16)==0);

    verify(rdd226::bonus(
        Mode::Hard,11,
        std::numeric_limits<float>::quiet_NaN(),
        true,false,false
    )==0.f);

    verify(rdd226::bonus(
        Mode::Hard,11,
        std::numeric_limits<float>::infinity(),
        true,false,false
    )==0.f);

    verify(std::abs(
        rdd226::maximumBonus(Mode::Hard,11)
        -.038571429f
    )<.000001f);

    std::cout<<"PASS: "<<checks
             <<" adaptive rubberband checks\n";

    return 0;
}
