#include "PoliceRules.h"
#include "core/Difficulty.h"
#include <cassert>
#include <iostream>
int main(){

    using rdd::Mode;

    rdd::Settings config;

    const Mode modes[] = {
        Mode::Easy,
        Mode::Normal,
        Mode::Hard,
        Mode::Nightmare,
        Mode::Impossible
    };

    unsigned progressionChecks=0;

    for(auto mode:modes){
        const auto& curve=
            rdd::preset(mode,config).police;

        for(int rank=15;rank>=1;--rank){

            double index=
                rdd::at(curve,rank)/100.0;

            assert(index>=.5 && index<=2.5);
            ++progressionChecks;

            if(rank>1){
                assert(
                    rdd::at(curve,rank)
                    <=rdd::at(curve,rank-1)
                );
                ++progressionChecks;
            }

            for(unsigned cap=1;cap<=32;++cap){
                auto proposed=
                    rdd10::boundedPopulation(
                        cap,index
                    );

                assert(proposed>=1);
                assert(proposed<=cap);
                progressionChecks+=2;
            }
        }
    }

    for(int rank=15;rank>=1;--rank){
        double previous=0;

        for(auto mode:modes){
            double index=rdd::at(
                rdd::preset(mode,config).police,
                rank
            );

            assert(index>=previous);
            previous=index;
            ++progressionChecks;
        }
    }

    assert(rdd::at(rdd::nightmare.police,15)==75);
    assert(rdd::at(rdd::nightmare.police,12)==100);
    assert(rdd::at(rdd::nightmare.police,1)==225);

    assert(rdd10::boundedPopulation(8,.75)==6);
    assert(rdd10::boundedPopulation(8,2.25)==8);

    progressionChecks+=5;

    std::cout<<"PASS: "
             <<progressionChecks
             <<" police progression checks\\n";

unsigned n=0;for(int i=50;i<=250;++i){double f=i/100.;for(unsigned c=1;c<=256;++c){assert(rdd10::population(c,f)>=1);assert(rdd10::boundedPopulation(c,f)>=1);assert(rdd10::boundedPopulation(c,f)<=c);assert(rdd10::boundedPopulation(c,f)==std::min(c,rdd10::population(c,f)));n+=4;}for(bool speed:{false,true}){auto k=rdd10::factor(f,speed);assert(k>=0.8&&k<=1.6);assert(rdd10::scale(50,k,speed,false)==50);assert(std::abs(rdd10::scale(50,k,speed,true)-50*k)<0.001);n+=3;}}assert(rdd10::population(8,.65)==5);assert(rdd10::population(0,.65)==0);assert(rdd10::factor(1,false)==1);assert(rdd10::boundedPopulation(8,.75)==6);assert(rdd10::boundedPopulation(8,1.8)==8);n+=2;std::cout<<"PASS: "<<n+3<<" police rule checks\n";}
