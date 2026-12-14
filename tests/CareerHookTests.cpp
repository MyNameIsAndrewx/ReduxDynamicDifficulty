#include "CareerHookRules.h"
#include <cassert>
#include <limits>
#include <iostream>
int main(){unsigned n=0;for(int i=1;i<=100;++i)for(int j=50;j<=400;++j){double f=j/100.;float v=i/2.f;assert(rdd07::scale(v,f,true)==float(v*f));++n;assert(rdd07::scale(v,f,false)==v);++n;}for(float v:{-1.f,0.f,101.f,std::numeric_limits<float>::infinity()}){assert(rdd07::scale(v,.5,true)==v);++n;}assert(std::isnan(rdd07::scale(std::numeric_limits<float>::quiet_NaN(),.5,true)));++n;for(double f:{.49,4.01,std::numeric_limits<double>::infinity(),std::numeric_limits<double>::quiet_NaN()}){assert(rdd07::scale(10,f,true)==10);++n;}for(unsigned flow=0;flow<10;++flow)for(unsigned mode=0;mode<4;++mode)for(unsigned ctx=0;ctx<5;++ctx)for(uint32_t ptr:{0u,1u,0x10000u,0x10001u,0x20000u}){assert(rdd07::careerAllowed(flow,mode,ctx,ptr)==(flow==6&&mode==1&&ctx==2&&(ptr==0x10000u||ptr==0x20000u)));++n;}std::cout<<"PASS: "<<n<<" hook rule checks\n";}
