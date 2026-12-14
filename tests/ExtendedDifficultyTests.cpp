#include "core/Difficulty.h"
#include "CareerHookRules.h"
#include "TopSpeedHookRules.h"
#include "PoliceRules.h"
#include "TimeTrialRules.h"
#include "TrafficRules.h"
#include <cassert>
#include <iostream>
int main(){using namespace rdd; Settings s;s.enabled=true;unsigned n=0;for(int r=1;r<=15;++r){Plan prev;bool first=true;for(auto m:{Mode::Easy,Mode::Normal,Mode::Hard,Mode::Nightmare,Mode::Impossible}){s.races=s.police=s.trials=s.traffic=m;auto p=plan(s,r,"ReduxTest",true);assert(p.active);assert(rdd07::scale(10,p.acceleration,true)==float(10*p.acceleration));assert(rdd09::validSpeed(100,p.topSpeed));assert(rdd11::budgetValid(55,140,p.timeLimit));assert(rdd10::boundedPopulation(8,p.policeIndex)<=8);assert(rdd12::adjust(0,p.trafficOffset)==0);n+=6;if(!first){assert(prev.acceleration<=p.acceleration&&prev.topSpeed<=p.topSpeed&&prev.policeIndex<=p.policeIndex&&prev.timeLimit>=p.timeLimit&&prev.trafficOffset<=p.trafficOffset);++n;}prev=p;first=false;}}assert(mode("Nightmare")==Mode::Nightmare&&mode("Impossible")==Mode::Impossible);std::cout<<"PASS: "<<n+1<<" extended checks\n";}
