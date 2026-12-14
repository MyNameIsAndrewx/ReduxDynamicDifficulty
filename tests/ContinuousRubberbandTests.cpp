#include "ContinuousRubberbandRules.h"

#include <iostream>
#include <limits>

int main() {

    unsigned checks=0;
    unsigned failures=0;

    auto check=[&](bool ok) {
        ++checks;
        if(!ok)++failures;
    };

    const float maximum=.038571429f;

    float bonus=0.f;

    // Gradual increase.
    for(int i=0;i<100;++i) {

        float next=rdd235::smoothBonus(
            bonus,maximum,maximum,.25f
        );

        check(next>=bonus);
        check(next<=maximum);

        bonus=next;
    }

    check(bonus>maximum*.99f);

    // Gradual reduction.
    for(int i=0;i<100;++i) {

        float next=rdd235::smoothBonus(
            bonus,0.f,maximum,.25f
        );

        check(next<=bonus);
        check(next>=0.f);

        bonus=next;
    }

    check(bonus<maximum*.01f);

    // Invalid input.
    check(rdd235::smoothBonus(
        0.f,
        std::numeric_limits<float>::quiet_NaN(),
        maximum,.25f
    )==0.f);

    check(rdd235::smoothBonus(
        0.f,maximum,maximum,-1.f
    )==0.f);

    // Strict maximum.
    check(rdd235::smoothBonus(
        maximum,1.f,maximum,.25f
    )<=maximum);

    std::cout
        <<"ContinuousRubberband checks="<<checks
        <<" failures="<<failures<<"\n";

    return failures?1:0;
}
