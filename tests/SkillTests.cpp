#include "SkillRules.h"
#include <cassert>
#include <limits>
int main(){using namespace rdd155;using rdd::Mode;
 
    assert(std::abs(
        floorFraction(Mode::Impossible,13)-
        (70.0+20.0*2.0/3.0)/100.0
    )<1e-9);

    
    assert(floorFraction(Mode::Impossible,15)==.7);

    assert(std::abs(
        floorFraction(Mode::Hard,11)-((48.0+8.0/3+90.0)/200.0)
    )<1e-9);

    for(int r=1;r<=15;++r){
        assert(floorFraction(Mode::Normal,r)
            <=floorFraction(Mode::Hard,r));

        assert(floorFraction(Mode::Hard,r)
            <=floorFraction(Mode::Nightmare,r));

        assert(floorFraction(Mode::Hard,r)<=1);
    }

    assert(floorFraction(Mode::Impossible,12)==.9);
    assert(floorFraction(Mode::Impossible,1)==1);

    for(auto m:{
        Mode::Easy,
        Mode::Normal,
        Mode::Hard,
        Mode::Nightmare,
        Mode::Impossible
    }){
        for(int r=15;r>=1;--r){
            double value=floorFraction(m,r);

            assert(value>=0 && value<=1);

            if(r>1){
                assert(
                    value<=floorFraction(m,r-1)
                );
            }
        }
    }

 assert(floorFraction(Mode::Original,13)==0 && floorFraction(Mode::Custom,13)==0);
 assert(proposed(.3f,1,0,1)==1);
 assert(proposed(.9f,.5,0,1)==.9f);
 assert(proposed(.3f,.5,0,1)==.5f);
 assert(proposed(.3f,1,0,2)==.3f);
 assert(proposed(-.3f,1,0,1)==-.3f);
 assert(proposed(.3f,0,0,1)==.3f);
 assert(proposed(.3f,2,0,1)==.3f);
 assert(std::isnan(proposed(std::numeric_limits<float>::quiet_NaN(),1,0,1)));
}
