#include "ShortcutChanceRules.h"
#include <cassert>
#include <limits>
int main(){using namespace rdd157;using rdd::Mode;
 assert(factor(Mode::Original)==0&&factor(Mode::Easy)==0&&factor(Mode::Custom)==0);
 assert(factor(Mode::Normal)==.15&&factor(Mode::Hard)==.275&&factor(Mode::Nightmare)==.4&&factor(Mode::Impossible)==.7);
 assert(std::abs(proposed(.2f,.6f,.7)-.88f)<1e-6);
 assert(std::abs(proposed(20,60,.7)-88.f)<1e-4);
 assert(proposed(0,0,1)==0&&proposed(0,60,1)==100&&proposed(0,.6f,1)==1);
 assert(proposed(.8f,.6f,1)==.6f&&proposed(0,101,1)==101);
 assert(proposed(0,.6f,0)==.6f&&proposed(0,100,1)==100);
 assert(proposed(-1,60,1)==60&&proposed(std::numeric_limits<float>::quiet_NaN(),60,1)==60);
}
