#pragma once
#include "CareerHookRules.h"
namespace rdd09 {
inline bool validSpeed(float v,double f) noexcept {
 return std::isfinite(v)&&v>0&&v<=250&&std::isfinite(f)&&f>=0.7&&f<=2.6;
}
inline float scaleSpeed(float v,double f,bool allowed) noexcept {
 return allowed&&validSpeed(v,f)?static_cast<float>(v*f):v;
}
}
