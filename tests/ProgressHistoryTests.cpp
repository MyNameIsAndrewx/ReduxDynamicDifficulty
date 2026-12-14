#include "ProgressHistory.h"

#include <cmath>
#include <iostream>

int main() {

    rdd233::ProgressHistory history;

    unsigned checks=0;
    unsigned failures=0;

    auto check=[&](bool ok) {
        ++checks;
        if(!ok)++failures;
    };

    float gap=0.f;

    for(int i=0;i<=40;++i) {

        check(history.update(
            i*0.25,
            static_cast<float>(i)*0.25f
        ));
    }

    check(history.gap(10,10,5,gap));
    check(std::abs(gap-5.f)<0.01f);

    check(history.gap(10,10,7.375f,gap));
    check(std::abs(gap-2.625f)<0.01f);

    // Rival ahead.
    check(!history.gap(10,10,11,gap));

    // Equal progress.
    check(!history.gap(10,10,10,gap));

    // Stale history.
    check(!history.gap(12,10,5,gap));

    // New race.
    check(history.update(10.25,0.f));
    check(!history.gap(10.25,0,5,gap));

    // Long interruption.
    check(history.update(20,10.f));
    check(!history.gap(20,10,5,gap));

    // Invalid progress.
    check(!history.update(21,101.f));

    // Bounded history.
    history.reset();

    for(int i=0;i<400;++i) {
        check(history.update(
            i*0.25,
            static_cast<float>(i)*0.1f
        ));
    }

    check(history.gap(
        99.75,39.9f,1.f,gap
    ));

    check(gap>=59.9f && gap<=60.f);

    check(history.gap(
        99.75,39.9f,37.9f,gap
    ));

    check(std::abs(gap-5.f)<0.02f);


    // History eviction and conservative lower bound.
    history.reset();

    for(int i=0;i<800;++i) {

        check(history.update(
            i*0.25,
            static_cast<float>(i)*0.1f
        ));
    }

    check(history.gap(
        199.75,79.9f,1.f,gap
    ));

    check(gap>=59.9f && gap<=60.f);

    std::cout
        <<"ProgressHistory checks="<<checks
        <<" failures="<<failures
        <<"\n";

    return failures?1:0;
}
