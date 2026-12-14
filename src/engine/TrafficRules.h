#pragma once
#include <algorithm>
namespace rdd12 {
inline bool known(int v){return v>=0&&v<=100;}
inline int adjust(int v,int offset){if(!known(v)||v==0||offset<-1||offset>3)return v;return std::clamp(v+20*offset,1,100);}
}

namespace rdd12 {

inline bool validDensity(int density) noexcept {
    return density>=-1 && density<=100;
}

inline int selectedDensity(
    int native,
    int density
) noexcept {

    if(!known(native) ||
       !validDensity(density) ||
       native==0 ||
       density==-1)
        return native;

    return density;
}

}
