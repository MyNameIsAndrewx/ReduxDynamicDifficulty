#include <cassert>
#include <cmath>
#include <limits>
#include "PoliceDrivingStatistics.h"

int main() {
    using namespace rdd245;

    DrivingStatistics s;

    s.add(observe(0.f,100.f));
    s.add(observe(20.f,100.f));
    s.add(observe(40.f,100.f));
    s.add(observe(60.f,100.f));
    s.add(observe(80.f,100.f));
    s.add(observe(100.f,100.f));
    s.add(observe(-1.f,100.f));

    assert(s.samples == 6);
    assert(s.rejected == 1);
    assert(s.zeroSamples == 1);
    assert(s.positiveSamples == 5);

    assert(std::abs(s.meanRatio()-0.5)<0.00001);
    assert(std::abs(s.positiveMeanRatio()-0.6)<0.00001);

    for(auto count : s.distribution)
        assert(count == 1);

    assert(!observe(
        std::numeric_limits<float>::infinity(),
        100.f
    ).valid);

    s.reset();

    assert(s.samples == 0);
    assert(s.positiveSamples == 0);
    assert(s.zeroSamples == 0);

    return 0;
}
