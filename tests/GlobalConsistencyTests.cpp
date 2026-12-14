
#include "core/Difficulty.h"
#include "DriveSpeedRules.h"
#include "SkillRules.h"
#include "PoliceRules.h"
#include "TimeTrialRules.h"
#include "TrafficRules.h"

#include <iostream>
#include <cmath>
#include <cstdlib>
#include <cstdint>

int main(){

    using namespace rdd;

    std::uint64_t checks=0;
    std::uint64_t scenarios=0;

    auto check=[&](bool result,int code){

        ++checks;

        if(!result){
            std::cerr<<"FAIL code="<<code
                     <<" check="<<checks<<"\n";
            std::exit(code);
        }
    };

    const Mode modes[]={
        Mode::Original,
        Mode::Easy,
        Mode::Normal,
        Mode::Hard,
        Mode::Nightmare,
        Mode::Impossible,
        Mode::Custom
    };

    Settings s;
    s.enabled=true;
    s.preview=false;
    s.careerOnly=true;
    s.profile="ReduxTest";

    // Representative custom curves.
    s.custom.accel={100,120,140,160,180,200};
    s.custom.speed={100,110,120,130,140,150};
    s.custom.police={60,80,100,120,140,160};
    s.custom.time={110,105,100,95,90,85};
    s.custom.traffic={-1,0,0,1,2,3};

    for(int rank=15;rank>=1;--rank){

        for(auto races:modes){

            for(auto police:modes){

                for(auto trials:modes){

                    s.races=races;
                    s.police=police;
                    s.trials=trials;
                    s.traffic=Mode::Original;

                    auto p=plan(
                        s,rank,"ReduxTest",true
                    );

                    check(p.active,1);
                    check(!p.preview,2);

                    // Each module must depend on its own mode.
                    check(
                        p.acceleration==
                        at(preset(races,s).accel,rank)/100,
                        3
                    );

                    check(
                        p.topSpeed==
                        at(preset(races,s).speed,rank)/100,
                        4
                    );

                    check(
                        p.policeIndex==
                        at(preset(police,s).police,rank)/100,
                        5
                    );

                    check(
                        p.timeLimit==
                        at(preset(trials,s).time,rank)/100,
                        6
                    );

                    check(
                        std::isfinite(p.acceleration)&&
                        p.acceleration>=.5&&
                        p.acceleration<=4,
                        7
                    );

                    check(
                        std::isfinite(p.topSpeed)&&
                        p.topSpeed>=.7&&
                        p.topSpeed<=2.6,
                        8
                    );

                    check(
                        p.policeIndex>=.5&&
                        p.policeIndex<=2.5,
                        9
                    );

                    check(
                        p.timeLimit>=.65&&
                        p.timeLimit<=1.5,
                        10
                    );

                    // Police rules remain bounded.
                    check(
                        rdd10::boundedPopulation(
                            8,p.policeIndex
                        )<=8,
                        11
                    );

                    // Protected time compensation.
                    for(float bonus:{
                        0.f,95.f,140.f,300.f
                    }){

                        float value=rdd11::compensated(
                            55.f,bonus,p.timeLimit
                        );

                        check(
                            std::isfinite(value)&&
                            value>=27.5f,
                            12
                        );

                        if(trials==Mode::Original)
                            check(value==55.f,13);
                    }

                    // All independent traffic settings.
                    for(int density=-1;
                        density<=100;
                        ++density){

                        ++scenarios;

                        for(int base:{
                            0,10,15,30,50,100
                        }){

                            int result=
                                rdd12::selectedDensity(
                                    base,density
                                );

                            int expected=
                                base==0||density==-1
                                ?base:density;

                            check(result==expected,14);
                        }
                    }

                    // Legacy traffic difficulty must not
                    // modify race, police or time plans.
                    for(auto legacy:modes){

                        s.traffic=legacy;

                        auto other=plan(
                            s,rank,"ReduxTest",true
                        );

                        check(
                            other.acceleration==p.acceleration&&
                            other.topSpeed==p.topSpeed&&
                            other.policeIndex==p.policeIndex&&
                            other.timeLimit==p.timeLimit,
                            15
                        );
                    }
                }
            }
        }
    }

    // Original rules must remain neutral.
    s.races=s.police=s.trials=s.traffic=
        Mode::Original;

    for(int rank=1;rank<=15;++rank){

        auto p=plan(
            s,rank,"ReduxTest",true
        );

        check(p.acceleration==1,16);
        check(p.topSpeed==1,17);
        check(p.policeIndex==1,18);
        check(p.timeLimit==1,19);
        check(rdd153::factor(Mode::Original,rank)==1,20);
        check(rdd155::floorFraction(Mode::Original,rank)==0,21);
        check(rdd10::factor(1,false)==1,22);
        check(rdd10::factor(1,true)==1,23);
    }

    // Profile and context isolation.
    check(!plan(s,13,"OtherProfile",true).active,24);
    check(!plan(s,13,"ReduxTest",false).active,25);
    check(!plan(s,0,"ReduxTest",true).active,26);
    check(!plan(s,16,"ReduxTest",true).active,27);

    s.preview=true;

    check(
        plan(s,13,"ReduxTest",true).preview,
        28
    );

    s.enabled=false;

    check(
        !plan(s,13,"ReduxTest",true).active,
        29
    );

    std::cout<<"PASS: "<<checks
             <<" global consistency checks\n";

    std::cout<<"COMBINED SCENARIOS: "
             <<scenarios<<"\n";

    return 0;
}
