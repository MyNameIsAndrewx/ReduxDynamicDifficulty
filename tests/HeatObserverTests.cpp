#include "HeatObserverRules.h"
#include <cassert>
#include <limits>
#include <iostream>

int main() {

    using namespace rdd241;

    assert(validHeat(1.0f));
    assert(validHeat(2.35f));
    assert(validHeat(10.0f));

    assert(!validHeat(0.0f));
    assert(!validHeat(-1.0f));
    assert(!validHeat(11.0f));

    assert(!validHeat(
        std::numeric_limits<float>::quiet_NaN()
    ));

    assert(!validHeat(
        std::numeric_limits<float>::infinity()
    ));

    auto a = observe(true, 2.35f);

    assert(a.playerValid);
    assert(a.candidateValid);
    assert(!a.confirmed);
    assert(a.heatLevel == 0);

    auto b = observe(false, 2.35f);

    assert(!b.candidateValid);

    auto c = observe(true, 11.0f);

    assert(!c.candidateValid);

    std::cout
        << "PASS: HeatObserverTests"
        << std::endl;

    return 0;
}
