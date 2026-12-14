#pragma once
#include "core/Difficulty.h"
namespace rdd157 {
inline double factor(rdd::Mode mode) noexcept {
 switch(mode){case rdd::Mode::Normal:return .15;case rdd::Mode::Hard:return .275;case rdd::Mode::Nightmare:return .4;case rdd::Mode::Impossible:return .7;default:return 0.;}
}
inline float normalize(float v) noexcept {return v>1.f?v*.01f:v;}
inline float proposed(float rawMin,float rawMax,double d) noexcept {
 if(!std::isfinite(rawMin)||!std::isfinite(rawMax)||!std::isfinite(d)||rawMin<0||rawMax<=0||rawMin>100||rawMax>100||d<=0||d>1)return rawMax;
 float lo=normalize(rawMin),hi=normalize(rawMax);
 if(lo>hi||hi>=1.f)return rawMax;
 float p=static_cast<float>(hi+(1.-hi)*d);
 return rawMax>1.f?p*100.f:p;
}
}
