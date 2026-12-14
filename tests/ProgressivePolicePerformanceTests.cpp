#include "ProgressivePolicePerformance.h"
#include <cassert>
#include <cmath>
#include <array>
#include <iostream>

int main() {

    using rdd::Mode;
    using rdd242::performance;

    constexpr std::array<Mode,5> modes{
        Mode::Easy,
        Mode::Normal,
        Mode::Hard,
        Mode::Nightmare,
        Mode::Impossible
    };

    unsigned checks = 0;

    for(auto mode : modes) {
        for(unsigned rank=1; rank<=15; ++rank) {

            double a = performance(mode,rank,false);
            double s = performance(mode,rank,true);

            assert(a >= 0.80 && a <= 1.60);
            assert(s >= 0.90 && s <= 1.30);

            assert(std::abs(
                s - (1.0+(a-1.0)*0.5)
            ) < 0.000001);

            if(rank > 1) {
                assert(a <= performance(mode,rank-1,false));
            }

            ++checks;
        }
    }

    for(unsigned rank=1; rank<=15; ++rank) {
        assert(performance(Mode::Original,rank,false)==1.0);
        assert(performance(Mode::Original,rank,true)==1.0);

        for(unsigned i=1; i<modes.size(); ++i) {
            assert(
                performance(modes[i-1],rank,false)
                <= performance(modes[i],rank,false)
            );
        }
    }

    assert(std::abs(
    performance(Mode::Nightmare,9,false)-1.26
)<0.000001);

assert(std::abs(
    performance(Mode::Nightmare,9,true)-1.13
)<0.000001);

assert(std::abs(
    performance(Mode::Impossible,1,false)-1.60
)<0.000001);

assert(performance(Mode::Hard,0,false)==1.0);
    assert(performance(Mode::Hard,16,false)==1.0);

    std::cout << "PASS: ProgressivePolicePerformanceTests "
              << checks << " combinations"
              << std::endl;

    return 0;
}

