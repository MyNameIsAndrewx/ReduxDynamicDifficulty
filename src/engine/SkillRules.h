#pragma once
#include "core/Difficulty.h"
namespace rdd155 {
inline double floorFraction(rdd::Mode mode,int rank){
 using namespace rdd;
 switch(mode){
 case Mode::Easy:return at({20,25,30,35,40,45},rank)/100;
 case Mode::Normal:return at({35,48,56,64,72,80},rank)/100;
 case Mode::Hard:return at({51.5,68.5,74,79,84.5,89.5},rank)/100;
 case Mode::Nightmare:return at({68,89,92,94,97,99},rank)/100;
 case Mode::Impossible:return at({70,90,92,95,98,100},rank)/100;
 default:return 0;
 }
}
inline float proposed(float original,double fraction,float lo,float hi) noexcept {
 if(lo!=0.f||hi!=1.f||!std::isfinite(original)||original<lo||original>hi||!std::isfinite(fraction)||fraction<=0||fraction>1)return original;
 return std::max(original,float(fraction));
}
}
