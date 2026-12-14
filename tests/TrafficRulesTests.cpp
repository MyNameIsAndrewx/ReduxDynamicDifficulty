#include "TrafficRules.h"
#include <iostream>
#include <limits>
int main(){unsigned n=0;for(int v=-100;v<=200;++v){if(rdd12::known(v)!=(v>=0&&v<=100))return 1;++n;for(int o=-3;o<=3;++o){int expected=v;if(v>=1&&v<=100&&o>=-1&&o<=3){expected=v+20*o;if(expected<1)expected=1;if(expected>100)expected=100;}if(rdd12::adjust(v,o)!=expected)return 2;++n;}}for(int v:{std::numeric_limits<int>::min(),std::numeric_limits<int>::max()})for(int o:{-1,0,1}){if(rdd12::adjust(v,o)!=v||rdd12::known(v))return 3;++n;}for(int o:{std::numeric_limits<int>::min(),std::numeric_limits<int>::max()}){if(rdd12::adjust(80,o)!=80)return 4;++n;}std::cout<<"PASS: "<<n<<" traffic rule checks\n";}
