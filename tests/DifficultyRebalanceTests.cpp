#include "core/Difficulty.h"
#include "DriveSpeedRules.h"
#include "SkillRules.h"
#include "ShortcutChanceRules.h"
#include "AdaptiveDriveRules.h"
#include "TimeTrialProportionalRules.h"

#include <cassert>
#include <cmath>
#include <iostream>

int main() {

    using namespace rdd;

    const Curve oldHardAccel{
        130,155,175,195,215,235
    };

    const Curve oldNightmareAccel{
        155,185,210,235,260,285
    };

    const Curve oldHardSpeed{
        105,112,118,124,130,135
    };

    const Curve oldNightmareSpeed{
        115,125,135,145,155,165
    };

    const Curve oldHardDrive{
        104,108,112,116,120,124
    };

    const Curve oldNightmareDrive{
        108,116,122,128,134,140
    };

    const Curve oldHardSkill{
        68,89,92,94,97,99
    };

    const Curve oldNightmareSkill{
        70,90,92,95,98,100
    };

    const Curve oldNightmareTime{
        88,82,79,76,73,70
    };

    const Curve oldImpossibleTime{
        82,75,72,69,67,65
    };

    auto near=[](double a,double b){
        return std::abs(a-b)<1e-8;
    };

    for(int rank=1;rank<=15;++rank){

        // Race difficulty remapping.

        assert(near(
            at(nightmare.accel,rank),
            at(oldHardAccel,rank)
        ));

        assert(near(
            at(impossible.accel,rank),
            at(oldNightmareAccel,rank)
        ));

        assert(near(
            at(hard.accel,rank),
            (at(normal.accel,rank)+
             at(oldHardAccel,rank))*.5
        ));

        assert(near(
            at(nightmare.speed,rank),
            at(oldHardSpeed,rank)
        ));

        assert(near(
            at(impossible.speed,rank),
            at(oldNightmareSpeed,rank)
        ));

        assert(near(
            at(hard.speed,rank),
            (at(normal.speed,rank)+
             at(oldHardSpeed,rank))*.5
        ));

        assert(near(
            rdd153::factor(Mode::Nightmare,rank),
            at(oldHardDrive,rank)/100
        ));

        assert(near(
            rdd153::factor(Mode::Impossible,rank),
            at(oldNightmareDrive,rank)/100
        ));

        assert(near(
            rdd153::factor(Mode::Hard,rank),
            (rdd153::factor(Mode::Normal,rank)+
             at(oldHardDrive,rank)/100)*.5
        ));

        assert(near(
            rdd155::floorFraction(Mode::Nightmare,rank),
            at(oldHardSkill,rank)/100
        ));

        assert(near(
            rdd155::floorFraction(Mode::Impossible,rank),
            at(oldNightmareSkill,rank)/100
        ));

        assert(near(
            rdd155::floorFraction(Mode::Hard,rank),
            (rdd155::floorFraction(Mode::Normal,rank)+
             at(oldHardSkill,rank)/100)*.5
        ));

        // Independent Tollbooth remapping - V240.

        assert(near(
            at(hard.time,rank),
            at(Curve{98,95,92,89.5,87,85},rank)
        ));

        assert(near(
            at(nightmare.time,rank),
            at(Curve{92.5,88,85,82.25,79.5,77},rank)
        ));

        assert(near(
            at(impossible.time,rank),
            at(Curve{87,81,78,75,72,69},rank)
        ));

        assert(at(normal.time,rank)>
               at(hard.time,rank));

        assert(at(hard.time,rank)>
               at(nightmare.time,rank));

        assert(at(nightmare.time,rank)>
               at(impossible.time,rank));

        for(auto m:{
            Mode::Easy,
            Mode::Normal,
            Mode::Hard,
            Mode::Nightmare,
            Mode::Impossible
        }){
            Settings cfg;
            double factor=at(preset(m,cfg).time,rank)/100;

            assert(rdd206::validFactor(factor));

            assert(std::abs(
                rdd206::initialTime(60.f,factor)+
                rdd206::checkpointBonus(240.f,factor)-
                300.0*factor
            )<.001);
        }
    }

    assert(rdd157::factor(Mode::Hard)==.275);
    assert(rdd157::factor(Mode::Nightmare)==.4);
    assert(rdd157::factor(Mode::Impossible)==.7);

    std::cout
        <<"PASS: V240 difficulty rebalancing"
        <<" verified across all 15 Blacklist ranks\n";

    return 0;
}
