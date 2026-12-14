#pragma once
#include <cmath>
#include <algorithm>
namespace rdd10 {
inline double factor(double index,bool speed){if(!std::isfinite(index)||index<0.5||index>2.5)return 1; return std::clamp(1+(index-1)*(speed?0.25:0.4),0.8,1.6);}
inline bool valid(float v,double f,bool speed){return std::isfinite(v)&&v>0&&v<=(speed?250:100)&&std::isfinite(f)&&f>=0.8&&f<=1.6;}
inline float scale(float v,double f,bool speed,bool allowed){return allowed&&valid(v,f,speed)?static_cast<float>(v*f):v;}
inline unsigned population(unsigned cap,double index){if(!cap||cap>256||!std::isfinite(index)||index<0.5||index>2.5)return cap;return std::max(1u,static_cast<unsigned>(std::lround(cap*index)));}
inline unsigned boundedPopulation(unsigned cap,double index){return std::min(cap,population(cap,index));}
}
