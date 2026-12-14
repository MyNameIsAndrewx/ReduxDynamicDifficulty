#include <cassert>
#include <iostream>
#include <array>
#include "ProgressivePursuitRules.h"

int main() {

    using rdd::Mode;
    using rdd237::targetPopulation;

    const std::array<Mode,5> modes{
        Mode::Easy,
        Mode::Normal,
        Mode::Hard,
        Mode::Nightmare,
        Mode::Impossible
    };

    unsigned checks=0;

    for(auto mode:modes) {

        for(unsigned rank=1;rank<=15;++rank) {

            for(unsigned heat=1;heat<=10;++heat) {

                for(unsigned cap=1;cap<=32;++cap) {

                    const auto value=
                        targetPopulation(
                            mode,rank,heat,cap
                        );

                    assert(value>=1);
                    assert(value<=cap);
                    assert(value<=8);

                    if(heat<10) {

                        assert(value<=targetPopulation(
                            mode,rank,heat+1,cap
                        ));
                    }

                    if(rank>1) {

                        assert(value<=targetPopulation(
                            mode,rank-1,heat,cap
                        ));
                    }

                    ++checks;
                }
            }
        }
    }

    for(unsigned rank=1;rank<=15;++rank) {

        for(unsigned heat=1;heat<=10;++heat) {

            for(unsigned i=1;i<modes.size();++i) {

                assert(
                    targetPopulation(
                        modes[i-1],rank,heat,8
                    )
                    <=
                    targetPopulation(
                        modes[i],rank,heat,8
                    )
                );
            }
        }
    }

    assert(targetPopulation(Mode::Hard,0,2,8)==0);
    assert(targetPopulation(Mode::Hard,16,2,8)==0);
    assert(targetPopulation(Mode::Hard,11,0,8)==0);
    assert(targetPopulation(Mode::Hard,11,11,8)==0);
    assert(targetPopulation(Mode::Hard,11,2,0)==0);
    assert(targetPopulation(Mode::Hard,11,2,257)==0);
    assert(targetPopulation(Mode::Original,11,2,8)==0);
    assert(targetPopulation(Mode::Custom,11,2,8)==0);

    std::cout
        << "PASS: ProgressivePursuitTests "
        << checks
        << " population combinations"
        << std::endl;

    return 0;
}
