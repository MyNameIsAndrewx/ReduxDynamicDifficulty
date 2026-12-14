#pragma once
#include <array>
#include <algorithm>
#include <cmath>
#include <fstream>
#include <map>
#include <stdexcept>
#include <string>
namespace rdd {
using Curve=std::array<double,6>;
inline constexpr std::array<int,6> ranks{15,12,9,6,3,1};
enum class Mode { Easy, Normal, Hard, Custom, Original, Nightmare, Impossible };
inline double at(const Curve& c,int rank) {
    if(rank<1 || rank>15) throw std::invalid_argument("Invalid Blacklist rank");
    for(size_t i=0;i+1<ranks.size();++i) if(rank<=ranks[i] && rank>=ranks[i+1]) {
        double t=double(ranks[i]-rank)/(ranks[i]-ranks[i+1]);
        return c[i]+t*(c[i+1]-c[i]);
    }
    throw std::logic_error("Invalid curve");
}
struct Preset { Curve accel, speed, time, police, traffic; };
inline constexpr Preset easy{{95,100,105,110,115,120},{95,98,100,102,104,106},{125,120,115,110,108,105},{50,60,70,80,90,100},{-1,-1,-1,0,0,0}};
inline constexpr Preset normal{{110,125,140,155,170,185},{102,105,109,113,117,120},{110,108,105,103,101,100},{55,70,85,105,125,140},{-1,0,0,0,1,1}};
inline constexpr Preset hard{{120,140,157.5,175,192.5,210},{103.5,108.5,113.5,118.5,123.5,127.5},{98,95,92,89.5,87,85},{65,85,110,135,160,180},{0,0,1,1,1,1}};
inline constexpr Preset nightmare{{130,155,175,195,215,235},{105,112,118,124,130,135},{92.5,88,85,82.25,79.5,77},{75,100,130,160,195,225},{1,1,1,2,2,2}};
inline constexpr Preset impossible{{155,185,210,235,260,285},{115,125,135,145,155,165},{87,81,78,75,72,69},{95,125,160,190,225,250},{2,2,2,3,3,3}};
inline constexpr Preset original{{100,100,100,100,100,100},{100,100,100,100,100,100},{100,100,100,100,100,100},{100,100,100,100,100,100},{0,0,0,0,0,0}};
struct Settings { bool enabled=false, preview=true, careerOnly=true; std::string profile="ReduxTest"; Mode races=Mode::Normal, police=Mode::Normal, trials=Mode::Normal, traffic=Mode::Normal; Preset custom=normal; };
inline const Preset& preset(Mode m,const Settings& s) { switch(m){case Mode::Easy:return easy;case Mode::Normal:return normal;case Mode::Hard:return hard;case Mode::Nightmare:return nightmare;case Mode::Impossible:return impossible;case Mode::Custom:return s.custom;case Mode::Original:return original;} throw std::invalid_argument("Unknown mode"); }
struct Plan { double acceleration=1, topSpeed=1, timeLimit=1, policeIndex=1; int trafficOffset=0; bool active=false, preview=true; };
inline Plan plan(const Settings& s,int rank,const std::string& profile,bool career) {
    Plan p; p.preview=s.preview;
    if(!s.enabled || (s.careerOnly&&!career) || s.profile.empty() || profile!=s.profile || rank<1 || rank>15) return p;
    p.active=true;
    p.acceleration=at(preset(s.races,s).accel,rank)/100;
    p.topSpeed=at(preset(s.races,s).speed,rank)/100;
    p.timeLimit=at(preset(s.trials,s).time,rank)/100;
    p.policeIndex=at(preset(s.police,s).police,rank)/100;
    p.trafficOffset=int(std::lround(at(preset(s.traffic,s).traffic,rank)));
    return p;
}

class PlanCache {
    Settings config{};
    std::array<Plan,16> plans{};

public:

    void reset(const Settings& s) {

        config=s;

        for(int rank=1;rank<=15;++rank)
            plans[rank]=plan(
                config,rank,config.profile,true
            );
    }

    Plan get(
        int rank,
        const std::string& profile,
        bool career
    ) const {

        Plan fallback;
        fallback.preview=config.preview;

        if(!config.enabled ||
           (config.careerOnly&&!career) ||
           config.profile.empty() ||
           profile!=config.profile ||
           rank<1 || rank>15)
            return fallback;

        return plans[rank];
    }
};

inline std::string trim(std::string s){auto a=s.find_first_not_of(" \t\r\n");if(a==std::string::npos)return {};return s.substr(a,s.find_last_not_of(" \t\r\n")-a+1);}
inline Mode mode(const std::string& s){if(s=="Easy")return Mode::Easy;if(s=="Normal")return Mode::Normal;if(s=="Hard")return Mode::Hard;if(s=="Nightmare")return Mode::Nightmare;if(s=="Impossible")return Mode::Impossible;if(s=="Custom")return Mode::Custom;if(s=="Original")return Mode::Original;throw std::runtime_error("Invalid mode: "+s);}
inline Settings load(const std::string& path){
    std::ifstream f(path); if(!f)throw std::runtime_error("Cannot open INI");
    std::map<std::string,std::string> kv; std::string line,section;
    while(std::getline(f,line)){line=trim(line);if(line.empty()||line[0]==';'||line[0]=='#')continue;
        if(line.front()=='['&&line.back()==']'){section=line.substr(1,line.size()-2);continue;}
        auto pos=line.find('=');if(pos==std::string::npos||section.empty())throw std::runtime_error("Malformed INI");
        auto key=section+"."+trim(line.substr(0,pos));if(!kv.emplace(key,trim(line.substr(pos+1))).second)throw std::runtime_error("Duplicate: "+key);
    }
    auto get=[&](const std::string& k,const std::string& d){auto i=kv.find(k);return i==kv.end()?d:i->second;};
    auto flag=[&](const std::string& k,const std::string& d){auto v=get(k,d);if(v!="0"&&v!="1")throw std::runtime_error("Invalid flag: "+k);return v=="1";};
    Settings s; s.enabled=flag("General.Enabled","0");s.preview=flag("General.PreviewOnly","1");s.careerOnly=flag("General.CareerOnly","1");s.profile=get("General.AllowedProfile","ReduxTest");
    s.races=mode(get("Races.Mode","Normal"));s.police=mode(get("Police.Mode","Normal"));s.trials=mode(get("TimeTrials.Mode","Normal"));s.traffic=mode(get("Traffic.Mode","Normal"));
    auto curve=[&](const std::string& name,Curve& c,double lo,double hi){for(size_t i=0;i<ranks.size();++i){auto k="Custom."+name+"."+std::to_string(ranks[i]);auto v=get(k,std::to_string(c[i]));size_t n=0;double x=std::stod(v,&n);if(n!=v.size()||!std::isfinite(x)||x<lo||x>hi)throw std::runtime_error("Invalid value: "+k);c[i]=x;}};
    curve("Acceleration",s.custom.accel,50,400);curve("TopSpeed",s.custom.speed,70,260);curve("TimeLimit",s.custom.time,65,150);curve("PoliceIndex",s.custom.police,50,250);curve("TrafficOffset",s.custom.traffic,-1,3);
    return s;
}
}
