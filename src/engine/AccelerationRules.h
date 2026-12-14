#pragma once
#include <array>
#include <cmath>
namespace rdd06 {
using Curve=std::array<float,10>;
inline bool valid(const Curve& c,float limit){
 if(!std::isfinite(limit)||limit<10||limit>200)return false;
 for(float x:c)if(!std::isfinite(x)||x<0||x>100)return false;
 return c[0]>0 && c[9]<c[0];
}
inline Curve proposal(const Curve& c,float limit,unsigned kind,double factor,bool authorized){
 Curve result=c;
 if(!authorized||kind!=3||!valid(c,limit)||!std::isfinite(factor)||factor<.5||factor>1.5)return result;
 for(auto& x:result)x=static_cast<float>(x*factor);
 return result;
}
}
