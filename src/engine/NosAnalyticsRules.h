#pragma once
#include <cstdint>
namespace rdd160 {
struct Counts {
 unsigned samples=0, requested=0, activations=0, deactivations=0;
 bool observe(uint8_t before,uint8_t after) noexcept {
  if(before>1||after>1)return false;
  ++samples; requested+=after; activations+=(!before&&after); deactivations+=(before&&!after); return true;
 }
};
struct SampleCounts {
 Counts counts; uint32_t actor=0,input=0,event=0; uint8_t last=0; bool valid=false;
 void reset() noexcept {valid=false;}
 bool observe(uint32_t a,uint32_t i,uint32_t e,uint8_t state) noexcept {
  if(state>1){reset();return false;}
  bool same=valid&&actor==a&&input==i&&event==e;
  counts.observe(same?last:state,state);actor=a;input=i;event=e;last=state;valid=true;return true;
 }
};
}
