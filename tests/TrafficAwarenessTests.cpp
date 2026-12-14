#include "TrafficAwarenessPolicy.h"
#include <cassert>
#include <cmath>
#include <iostream>
#include <limits>

int main() {
    using rdd::Mode;
    using namespace rdd214;

    Config active{true,false,true};
    Config observer{true,true,true};
    Config disabled{false,false,true};

    unsigned checks=0;

    for(int rank=1;rank<=15;++rank) {
        for(int radius=30;radius<=80;++radius) {

            float native=float(radius);

            float previous=native;

            for(auto mode:{
                Mode::Original,
                Mode::Easy,
                Mode::Normal,
                Mode::Hard,
                Mode::Nightmare,
                Mode::Impossible
            }) {
                auto d=evaluate(
                    native,mode,rank,
                    active,true,false
                );

                assert(d.applied>=native);
                assert(d.applied<=100.f);
                assert(d.applied>=previous);

                previous=d.applied;

                auto o=evaluate(
                    native,mode,rank,
                    observer,true,false
                );

                assert(o.applied==native);
                assert(!o.intervention);

                auto p=evaluate(
                    native,mode,rank,
                    active,true,true
                );

                assert(p.applied==native);

                auto u=evaluate(
                    native,mode,rank,
                    active,false,false
                );

                assert(u.applied==native);

                auto x=evaluate(
                    native,mode,rank,
                    disabled,true,false
                );

                assert(x.applied==native);

                checks+=8;
            }
        }
    }

    assert(evaluate(
        65.f,Mode::Original,11,
        active,true,false
    ).applied==65.f);

    assert(evaluate(
        65.f,Mode::Custom,11,
        active,true,false
    ).applied==65.f);

    auto hard=evaluate(
        65.f,Mode::Hard,11,
        active,true,false
    );

    assert(std::abs(hard.applied-75.2142857f)<.001f);

    std::cout<<"PASS: "<<checks+3
             <<" traffic awareness checks\n";
}
