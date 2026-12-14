#include "DriveSpeedRules.h"
#include <cassert>
int main(){using namespace rdd153;using rdd::Mode;
 assert(std::abs(factor(Mode::Nightmare,13)-(104.0+4.0*2/3)/100)<1e-9);
 assert(std::abs(rdd::at(rdd::nightmare.accel,13)/100-(130.0+25.0*2/3)/100)<1e-9);
 assert(std::abs(rdd::at(rdd::nightmare.speed,13)/100-(105.0+7.0*2/3)/100)<1e-9);
 for(int r=1;r<=15;++r){
  assert(factor(Mode::Hard,r)<factor(Mode::Nightmare,r)&&factor(Mode::Nightmare,r)<factor(Mode::Impossible,r));
  assert(rdd::at(rdd::hard.accel,r)<rdd::at(rdd::nightmare.accel,r)&&rdd::at(rdd::nightmare.accel,r)<rdd::at(rdd::impossible.accel,r));
  assert(rdd::at(rdd::hard.speed,r)<rdd::at(rdd::nightmare.speed,r)&&rdd::at(rdd::nightmare.speed,r)<rdd::at(rdd::impossible.speed,r));
  if(r>1){assert(factor(Mode::Nightmare,r)<factor(Mode::Nightmare,r-1));assert(rdd::at(rdd::nightmare.accel,r)<rdd::at(rdd::nightmare.accel,r-1));assert(rdd::at(rdd::nightmare.speed,r)<rdd::at(rdd::nightmare.speed,r-1));}
 }
 assert(std::abs(factor(Mode::Impossible,13)-(108.0+8.0*2.0/3.0)/100.0)<1e-9);
 assert(factor(Mode::Original,1)==1 && factor(Mode::Custom,1)==1);
 assert(proposed(0,1.37,100)==0 && proposed(-5,1.37,100)==-5);
 assert(std::abs(proposed(60,1.37,100)-82.2f)<.001f);
 assert(proposed(90,1.37,100)==100 && proposed(110,1.37,100)==110);
 assert(proposed(60,1,100)==60 && proposed(60,1.37,0)==60);
 assert(proposed(100,.95,120)==95);
 assert(factor(Mode::Impossible,1)==1.40);
 assert(proposed(60,1.6,200)==96);
 assert(proposed(100,2.2,150)==150);
 assert(proposed(60,2.21,200)==60);
}
