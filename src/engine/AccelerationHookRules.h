#pragma once
#include <cmath>
namespace rdd07 {
inline float scale(float value,double factor,bool allowed) noexcept {
 if(!allowed||!std::isfinite(value)||value<=0||value>100||!std::isfinite(factor)||factor<0.5||factor>1.5)return value;
 return static_cast<float>(value*factor);
}
}
