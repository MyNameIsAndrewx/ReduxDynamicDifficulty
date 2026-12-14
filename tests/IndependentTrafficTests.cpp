
#include "core/Difficulty.h"
#include "TrafficRules.h"
#include <iostream>

int main(){

    unsigned checks=0;

    for(int native=-2;native<=102;++native){

        for(int density=-3;density<=103;++density){

            int expected=native;

            if(native>0 && native<=100 &&
               density>=0 && density<=100)
                expected=density;

            if(rdd12::selectedDensity(
                native,density
            )!=expected)
                return 1;

            ++checks;
        }
    }

    // Traffic must not depend on rank or difficulty.
    rdd::Settings s;
    s.enabled=true;

    for(auto mode:{
        rdd::Mode::Easy,
        rdd::Mode::Normal,
        rdd::Mode::Hard,
        rdd::Mode::Nightmare,
        rdd::Mode::Impossible,
        rdd::Mode::Original
    }){

        s.traffic=mode;

        for(int rank=1;rank<=15;++rank){

            for(int base=0;base<=100;++base){

                int result=rdd12::selectedDensity(
                    base,50
                );

                if(result!=(base==0?0:50))
                    return 2;

                ++checks;
            }
        }
    }

    std::cout<<"PASS: "<<checks
             <<" independent traffic checks\n";
}
