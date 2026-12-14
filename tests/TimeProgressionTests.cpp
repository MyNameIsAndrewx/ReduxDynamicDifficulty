
#include "core/Difficulty.h"
#include "TimeTrialRules.h"
#include <iostream>
#include <cmath>

int main(){

    using namespace rdd;

    Settings s;
    s.enabled=true;
    s.preview=false;

    unsigned checks=0;

    for(auto m:{
        Mode::Easy,
        Mode::Normal,
        Mode::Hard,
        Mode::Nightmare,
        Mode::Impossible,
        Mode::Original
    }){

        s.trials=m;
        double previous=2;

        for(int rank=15;rank>=1;--rank){

            auto p=plan(s,rank,"ReduxTest",true);

            if(!p.active ||
               p.timeLimit>previous ||
               p.timeLimit<.65 ||
               p.timeLimit>1.5)
                return 1;

            previous=p.timeLimit;
            ++checks;

            for(int l=5;l<=180;l+=5){

                for(int b=0;b<=300;b+=5){

                    float c=rdd11::compensated(
                        float(l),float(b),p.timeLimit
                    );

                    if(!std::isfinite(c) ||
                       c<float(l)*.5f)
                        return 2;

                    if(m==Mode::Original &&
                       c!=float(l))
                        return 3;

                    if(p.timeLimit<=1 &&
                       c>float(l)+.001f)
                        return 4;

                    if(p.timeLimit>=1 &&
                       c<float(l)-.001f)
                        return 5;

                    ++checks;
                }
            }
        }
    }

    for(int rank=15;rank>=1;--rank){

        double previous=2;

        for(auto m:{
            Mode::Easy,
            Mode::Normal,
            Mode::Hard,
            Mode::Nightmare,
            Mode::Impossible
        }){

            s.trials=m;

            auto p=plan(
                s,rank,"ReduxTest",true
            );

            if(p.timeLimit>previous)
                return 6;

            previous=p.timeLimit;
            ++checks;
        }
    }

    std::cout<<"PASS: "<<checks
             <<" time progression checks\n";
}
