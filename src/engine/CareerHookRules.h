#pragma once
#include <cmath>
#include <cstdint>
namespace rdd07 {
inline bool careerAllowed(uint32_t flow,uint32_t mode,uint32_t context,uint32_t params) noexcept {return flow==6&&mode==1&&context==2&&params>=0x10000&&params%4==0;}
inline float scale(float value,double factor,bool allowed) noexcept {
 if(!allowed||!std::isfinite(value)||value<=0||value>100||!std::isfinite(factor)||factor<0.5||factor>4.0)return value;
 return static_cast<float>(value*factor);
}
}
