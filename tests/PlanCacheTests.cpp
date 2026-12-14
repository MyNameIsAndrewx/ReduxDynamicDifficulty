
#include "core/Difficulty.h"
#include <iostream>
#include <cstdint>

int main(){

    using namespace rdd;

    const Mode modes[]={
        Mode::Original,
        Mode::Easy,
        Mode::Normal,
        Mode::Hard,
        Mode::Nightmare,
        Mode::Impossible,
        Mode::Custom
    };

    std::uint64_t checks=0;

    for(auto races:modes)
    for(auto police:modes)
    for(auto trials:modes)
    for(auto traffic:modes)
    for(bool enabled:{false,true})
    for(bool preview:{false,true})
    for(bool careerOnly:{false,true}){

        Settings s;

        s.enabled=enabled;
        s.preview=preview;
        s.careerOnly=careerOnly;

        s.races=races;
        s.police=police;
        s.trials=trials;
        s.traffic=traffic;

        s.custom.accel={
            100,120,140,160,180,200
        };

        s.custom.speed={
            100,110,120,130,140,150
        };

        s.custom.time={
            120,110,100,90,80,70
        };

        s.custom.police={
            60,80,100,120,140,160
        };

        s.custom.traffic={
            -1,0,0,1,2,3
        };

        PlanCache cache;
        cache.reset(s);

        for(int rank=0;rank<=16;++rank)
        for(bool career:{false,true})
        for(const std::string& profile:{
            std::string("ReduxTest"),
            std::string("OtherProfile"),
            std::string("")
        }){

            auto a=plan(s,rank,profile,career);
            auto b=cache.get(rank,profile,career);

            if(a.acceleration!=b.acceleration ||
               a.topSpeed!=b.topSpeed ||
               a.timeLimit!=b.timeLimit ||
               a.policeIndex!=b.policeIndex ||
               a.trafficOffset!=b.trafficOffset ||
               a.active!=b.active ||
               a.preview!=b.preview){

                std::cerr<<"CACHE MISMATCH "
                         <<"rank="<<rank<<"\n";

                return 1;
            }

            ++checks;
        }
    }

    std::cout<<"PASS: "<<checks
             <<" cache equivalence checks\n";
}
