#pragma once
#include <cstdint>
namespace rdd04 {
constexpr bool header(std::uint32_t count,std::uint32_t capacity,std::uint32_t data) {return count<=capacity && capacity<=65536 && (!count || (data>=0x10000 && data%4==0));}
constexpr int classify(std::uint32_t vt,std::uint32_t fn,std::uint32_t kind) {return vt==0x8AA828 && fn==0x6880B0 && kind<=6 ? static_cast<int>(kind) : -1;}
}

