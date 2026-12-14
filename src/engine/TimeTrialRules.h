#pragma once
#include <cmath>
#include <algorithm>
namespace rdd11 {
inline bool candidate(float v,double f){return std::isfinite(v)&&v>0&&v<=86400&&std::isfinite(f)&&f>=0.65&&f<=1.5;}
inline float proposed(float v,double f){return candidate(v,f)?static_cast<float>(v*f):v;}
inline bool budgetValid(float limit,float bonus,double factor){return candidate(limit,factor)&&std::isfinite(bonus)&&bonus>=0&&bonus<=86400&&limit+bonus<=86400;}
inline float budget(float limit,float bonus,double factor){return budgetValid(limit,bonus,factor)?static_cast<float>((double(limit)+bonus)*factor):limit+bonus;}
inline bool authorized(bool enabled,bool preview,unsigned a,unsigned b){return enabled&&!preview&&a==4&&b==4;}
inline float compensated(float limit,float bonus,double factor){
 if(!budgetValid(limit,bonus,factor)||factor==1.0)return limit;
 const double raw=(double(limit)+bonus)*factor-bonus;
 const double minimum=double(limit)*.5;
 return static_cast<float>(std::max(minimum,raw));
}
}
