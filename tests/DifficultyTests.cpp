#include "Difficulty.h"
#include <iostream>
#include <fstream>
#include <cstdio>
using namespace rdd;
int count=0;
void check(bool b){++count;if(!b)throw std::runtime_error("Check failed: "+std::to_string(count));}
bool near(double a,double b){return std::abs(a-b)<1e-8;}
int main(int argc,char** argv){try{
    Settings s;check(!plan(s,15,"ReduxTest",true).active);s.enabled=true;
    check(!plan(s,15,"Andrew",true).active);check(!plan(s,15,"ReduxTest",false).active);check(!plan(s,0,"ReduxTest",true).active);check(!plan(s,16,"ReduxTest",true).active);
    for(int r=15;r>=1;--r){s.races=s.police=s.trials=s.traffic=Mode::Easy;auto e=plan(s,r,"ReduxTest",true);s.races=s.police=s.trials=s.traffic=Mode::Normal;auto n=plan(s,r,"ReduxTest",true);s.races=s.police=s.trials=s.traffic=Mode::Hard;auto h=plan(s,r,"ReduxTest",true);
        check(e.active&&n.active&&h.active&&e.preview);check(e.acceleration<=n.acceleration&&n.acceleration<=h.acceleration);check(e.topSpeed<=n.topSpeed&&n.topSpeed<=h.topSpeed);check(e.timeLimit>=n.timeLimit&&n.timeLimit>=h.timeLimit);check(e.policeIndex<=n.policeIndex&&n.policeIndex<=h.policeIndex);check(e.trafficOffset<=n.trafficOffset&&n.trafficOffset<=h.trafficOffset);
        s.races=s.police=s.trials=s.traffic=Mode::Original;auto o=plan(s,r,"ReduxTest",true);check(near(o.acceleration,1)&&near(o.topSpeed,1)&&near(o.timeLimit,1)&&near(o.policeIndex,1)&&o.trafficOffset==0);
    }
    for(auto m:{Mode::Easy,Mode::Normal,Mode::Hard}){auto p=preset(m,s);for(size_t i=0;i<ranks.size();++i){check(near(at(p.accel,ranks[i]),p.accel[i]));check(near(at(p.speed,ranks[i]),p.speed[i]));check(near(at(p.time,ranks[i]),p.time[i]));check(near(at(p.police,ranks[i]),p.police[i]));}}
    check(near(at(normal.accel,14),110+15.0/3));s.races=Mode::Custom;s.custom.accel[0]=110;s.police=Mode::Easy;auto p=plan(s,15,"ReduxTest",true);check(near(p.acceleration,1.1)&&near(p.policeIndex,.5));check(near(plan(s,15,"ReduxTest",true).acceleration,p.acceleration));
    
    for(auto m:{
        Mode::Easy,
        Mode::Normal,
        Mode::Hard,
        Mode::Nightmare,
        Mode::Impossible
    }){
        const auto& curve=preset(m,s);

        for(int r=15;r>1;--r){
            check(at(curve.accel,r)<=at(curve.accel,r-1));
            check(at(curve.speed,r)<=at(curve.speed,r-1));
        }
    }

    check(near(at(nightmare.accel,15),130));
    check(near(at(nightmare.accel,13),130+25.0*2/3));
    check(near(at(nightmare.accel,1),235));

    check(near(at(nightmare.speed,15),105));
    check(near(at(nightmare.speed,13),105+7.0*2/3));
    check(near(at(nightmare.speed,1),135));

    if(argc>1){
auto cfg=load(argv[1]);check(!cfg.enabled&&cfg.preview);check(cfg.races==Mode::Normal);}
    std::cout<<"PASS: "<<count<<" checks\n";return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
