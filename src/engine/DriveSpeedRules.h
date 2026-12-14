#pragma once
#include "core/Difficulty.h"
namespace rdd153 {
inline double factor(rdd::Mode mode,int rank){
 using namespace rdd;
 switch(mode){
 case Mode::Easy:return at({95,98,99,100,100,100},rank)/100;
 case Mode::Normal:return at({100,104,106,108,110,112},rank)/100;
 case Mode::Hard:return at({102,106,109,112,115,118},rank)/100;
 case Mode::Nightmare:return at({104,108,112,116,120,124},rank)/100;
 case Mode::Impossible:return at({108,116,122,128,134,140},rank)/100;
 default:return 1;
 }
}
inline float proposed(float value,double f,float limit) noexcept {
 if(!std::isfinite(value)||value<=0||value>250||!std::isfinite(f)||f<.95||f>2.20||!std::isfinite(limit)||limit<=0||limit>650||f==1)return value;
 // Preserve stops and never lower an existing request when increasing difficulty.
 return f>1?std::max(value,std::min(float(value*f),limit)):float(value*f);
}
}
