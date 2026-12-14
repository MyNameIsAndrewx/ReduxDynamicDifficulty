
#include "core/Difficulty.h"
#include "PoliceRules.h"

#include <cassert>
#include <cstdlib>
#include <cmath>
#include <iostream>
#include <limits>

int main(){

    using namespace rdd;

    Settings s;
    s.enabled=true;
    s.preview=false;

    unsigned checks=0;

    auto check=[&](bool value){
        ++checks;
        if(!value){
            std::cerr<<"FAIL: "<<checks<<"\n";
            std::exit(1);
        }
    };

    const Mode modes[]={
        Mode::Easy,
        Mode::Normal,
        Mode::Hard,
        Mode::Nightmare,
        Mode::Impossible
    };

    for(auto mode:modes){

        s.police=mode;

        double previousIndex=0;
        double previousAccel=0;
        double previousSpeed=0;

        for(int rank=15;rank>=1;--rank){

            auto p=plan(s,rank,"ReduxTest",true);

            double index=p.policeIndex;
            double accel=rdd10::factor(index,false);
            double speed=rdd10::factor(index,true);

            check(p.active);
            check(index>=.5 && index<=2.5);

            check(accel>=.8 && accel<=1.6);
            check(speed>=.8 && speed<=1.6);

            check(index>=previousIndex);
            check(accel>=previousAccel);
            check(speed>=previousSpeed);

            previousIndex=index;
            previousAccel=accel;
            previousSpeed=speed;

            for(unsigned cap=1;cap<=256;++cap){

                unsigned target=
                    rdd10::boundedPopulation(
                        cap,index
                    );

                check(target>=1);
                check(target<=cap);

                if(index>=1)
                    check(target==cap);

                if(rank>1){

                    auto next=plan(
                        s,rank-1,"ReduxTest",true
                    );

                    check(
                        target<=
                        rdd10::boundedPopulation(
                            cap,next.policeIndex
                        )
                    );
                }
            }
        }
    }

    // Difficulty ordering for each rank.
    for(int rank=15;rank>=1;--rank){

        double previous=0;

        for(auto mode:modes){

            s.police=mode;

            auto p=plan(
                s,rank,"ReduxTest",true
            );

            check(p.policeIndex>=previous);
            previous=p.policeIndex;
        }
    }

    // Original must remain neutral.
    s.police=Mode::Original;

    for(int rank=15;rank>=1;--rank){

        auto p=plan(
            s,rank,"ReduxTest",true
        );

        check(p.policeIndex==1);
        check(rdd10::factor(
            p.policeIndex,false
        )==1);

        check(rdd10::factor(
            p.policeIndex,true
        )==1);

        for(unsigned cap=1;cap<=256;++cap)
            check(
                rdd10::boundedPopulation(
                    cap,p.policeIndex
                )==cap
            );
    }

    // Invalid input must preserve native values.
    const double invalid[]={
        -1,0,.49,2.51,
        std::numeric_limits<double>::infinity(),
        std::numeric_limits<double>::quiet_NaN()
    };

    for(double value:invalid){

        check(rdd10::factor(value,false)==1);
        check(rdd10::factor(value,true)==1);
        check(rdd10::boundedPopulation(8,value)==8);
    }

    check(rdd10::boundedPopulation(0,1)==0);
    check(rdd10::boundedPopulation(257,.5)==257);

    // Current Nightmare baseline.
    s.police=Mode::Nightmare;

    auto p=plan(s,13,"ReduxTest",true);

    check(std::abs(
        p.policeIndex-11.0/12.0
    )<1e-9);

    check(rdd10::boundedPopulation(
        8,p.policeIndex
    )==7);

    // Unauthorized contexts.
    check(!plan(s,13,"OtherProfile",true).active);
    check(!plan(s,13,"ReduxTest",false).active);
    check(!plan(s,0,"ReduxTest",true).active);
    check(!plan(s,16,"ReduxTest",true).active);

    std::cout<<"PASS: "<<checks
             <<" police validation checks\n";

    return 0;
}
