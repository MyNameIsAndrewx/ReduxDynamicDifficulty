#include "AdaptiveDriveRules.h"
#include <cassert>
#include <limits>
int main(){using rdd::Mode;using rdd159::assist;
 assert(assist(40,60,.6f,Mode::Original)==60);
 assert(assist(40,60,0,Mode::Impossible)==60);
 assert(std::abs(assist(40,60,.6f,Mode::Impossible)-43.f)<.001f);
 assert(std::abs(assist(40,60,-.6f,Mode::Nightmare)-51.f)<.001f);
 assert(assist(0,0,.6f,Mode::Impossible)==0);
 assert(assist(40,30,.6f,Mode::Impossible)==30);
 assert(assist(40,60,3,Mode::Impossible)==60);
 assert(assist(40,60,std::numeric_limits<float>::quiet_NaN(),Mode::Impossible)==60);
 for(int i=0;i<=200;++i){float h=i/100.f;auto v=assist(40,60,h,Mode::Impossible);assert(v>=40&&v<=60);}
 assert(assist(40,60,.15f,Mode::Nightmare,true)==60);
 assert(std::abs(assist(40,60,.6f,Mode::Nightmare,true)-51.f)<.001f);
 assert(std::abs(assist(40,60,.6f,Mode::Impossible,true)-43.f)<.001f);
 
 assert(assist(40,60,.6f,Mode::Original,true)==60);
 assert(std::abs(assist(40,60,.6f,Mode::Easy,true)-55.f)<.001f);
 assert(std::abs(assist(40,60,.6f,Mode::Normal,true)-52.f)<.001f);
 assert(std::abs(assist(40,60,.6f,Mode::Hard,true)-51.5f)<.001f);
 assert(std::abs(assist(40,60,.6f,Mode::Custom,true)-47.f)<.001f);

 using rdd162::velocityBalance;
 assert(velocityBalance(40,60,25,Mode::Original)==60);
 assert(std::abs(velocityBalance(40,60,25,Mode::Easy)-59.f)<.001f);
 assert(std::abs(velocityBalance(40,60,25,Mode::Normal)-58.4f)<.001f);
 assert(std::abs(velocityBalance(40,60,25,Mode::Hard)-58.4f)<.001f);
 assert(std::abs(velocityBalance(40,60,25,Mode::Nightmare)-58.4f)<.001f);
 assert(std::abs(velocityBalance(40,60,25,Mode::Impossible)-57.f)<.001f);
 assert(std::abs(velocityBalance(40,60,25,Mode::Custom)-57.6f)<.001f);

 for(auto m:{Mode::Easy,Mode::Normal,Mode::Hard,Mode::Nightmare,Mode::Impossible,Mode::Custom}){
    assert(velocityBalance(40,60,0,m)==60);
    assert(velocityBalance(40,30,25,m)==30);
    assert(velocityBalance(40,60,101,m)==60);
    assert(velocityBalance(40,60,std::numeric_limits<float>::quiet_NaN(),m)==60);
    for(int i=0;i<=100;++i){
        auto v=velocityBalance(40,60,float(i),m);
        assert(v>=40&&v<=60);
        assert(v==velocityBalance(40,60,-float(i),m));
    }
 }

 for(auto m:{Mode::Easy,Mode::Normal,Mode::Hard,Mode::Nightmare,Mode::Impossible,Mode::Custom}){
  float last=60;
  for(int i=0;i<=200;++i){float h=i/100.f;auto v=assist(40,60,h,m,true);assert(v>=40&&v<=60&&v<=last+.0001f);assert(v==assist(40,60,-h,m,true));last=v;}
 }
 assert(assist(40,60,std::numeric_limits<float>::quiet_NaN(),Mode::Nightmare,true)==60);
 assert(assist(40,30,.6f,Mode::Nightmare,true)==30);
}
