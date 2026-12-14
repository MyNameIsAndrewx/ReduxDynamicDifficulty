#include "TopSpeedHookRules.h"
#include <cassert>
#include <limits>
#include <iostream>
int main(){unsigned n=0;
 for(int v=1;v<=250;++v)for(int i=70;i<=260;++i){double f=i/100.;assert(rdd09::scaleSpeed(float(v),f,true)==float(v*f));++n;assert(rdd09::scaleSpeed(float(v),f,false)==v);++n;}
 for(float v:{-1.f,0.f,251.f,std::numeric_limits<float>::infinity()}){assert(rdd09::scaleSpeed(v,.95,true)==v);++n;}
 assert(std::isnan(rdd09::scaleSpeed(std::numeric_limits<float>::quiet_NaN(),.95,true)));++n;
 for(double f:{.69,2.61,std::numeric_limits<double>::infinity(),std::numeric_limits<double>::quiet_NaN()}){assert(rdd09::scaleSpeed(104.249f,f,true)==104.249f);++n;}
 std::cout<<"PASS: "<<n<<" speed rule checks\n";
}
