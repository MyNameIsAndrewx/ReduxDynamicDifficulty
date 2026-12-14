#include "TimeTrialProportionalRules.h"

#include <cassert>
#include <cmath>
#include <iostream>
#include <limits>

int main() {

    unsigned checks = 0;

    for (int f = 65; f <= 150; ++f) {

        const double factor = f / 100.0;

        for (int initial = 5;
             initial <= 180;
             initial += 5) {

            for (int bonus = 0;
                 bonus <= 300;
                 bonus += 5) {

                const double effective =
                    rdd206::initialTime(initial, factor) +
                    rdd206::checkpointBonus(bonus, factor);

                const double expected =
                    (initial + bonus) * factor;

                assert(
                    std::abs(effective - expected) < 0.001
                );

                ++checks;
            }
        }
    }

    assert(rdd206::initialTime(40, 1.0) == 40);
    assert(rdd206::checkpointBonus(30, 1.0) == 30);
    assert(rdd206::checkpointBonus(0, 0.65) == 0);
    assert(rdd206::checkpointBonus(-5, 0.85) == -5);
    assert(rdd206::initialTime(40, 0.50) == 40);
    assert(rdd206::initialTime(40, 2.00) == 40);

    checks += 6;

    const float nan =
        std::numeric_limits<float>::quiet_NaN();

    assert(
        std::isnan(rdd206::checkpointBonus(nan, 0.85))
    );

    assert(
        rdd206::initialTime(40, nan) == 40
    );

    checks += 2;

    std::cout
        << "TOTAL CHECKS: " << checks << "\n"
        << "PASS: Proportional Time Trial Rules\n";

    return 0;
}
