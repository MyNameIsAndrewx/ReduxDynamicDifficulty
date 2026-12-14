#include "TimeTrialRules.h"
#include <iostream>
#include <limits>
int main(){unsigned n=0;for(int v=1;v<=600;++v)for(int f=65;f<=150;++f){if(!rdd11::candidate(float(v),f/100.0)||std::abs(rdd11::proposed(float(v),f/100.0)-v*f/100.0)>0.001)return 1;++n;}for(float v:{-1.f,0.f,86401.f,std::numeric_limits<float>::infinity()}){if(rdd11::candidate(v,1))return 2;++n;}for(int l=1;l<=120;++l)for(int b=0;b<=120;++b)for(int f=65;f<=150;++f){if(!rdd11::budgetValid(float(l),float(b),f/100.)||std::abs(rdd11::budget(float(l),float(b),f/100.)-(l+b)*f/100.)>.001)return 3;++n;}if(rdd11::budgetValid(50,-1,1)||rdd11::budgetValid(50,std::numeric_limits<float>::infinity(),1))return 4;n+=2;
for(int l=1;l<=120;++l)for(int b=0;b<=120;++b)for(int f=65;f<=150;++f){float c=rdd11::compensated(float(l),float(b),f/100.);double expected=std::max(
        double(l)*.5,
        (l+b)*f/100.-b
    );
    if(std::abs(double(c)-expected)>.001)return 5;
    if(c<=0 || c<double(l)*.5)return 8;++n;}
for(unsigned a=0;a<10;++a)for(unsigned b=0;b<10;++b)for(int on=0;on<2;++on)for(int preview=0;preview<2;++preview){if(rdd11::authorized(on,preview,a,b)!=(on&&!preview&&a==4&&b==4))return 6;++n;}
if(rdd11::compensated(55,95,1)!=55||rdd11::compensated(55,-1,1.2)!=55)return 7;n+=2;
if(rdd11::compensated(10,300,.65)!=5)return 9;
    if(rdd11::compensated(55,95,1)!=55)return 10;
    if(rdd11::compensated(60,0,.75)!=45)return 11;

    n+=3;

    std::cout<<"PASS: " <<n<<" time rule checks\n";}
