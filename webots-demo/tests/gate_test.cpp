#include "../src/gate.h"
#include <cassert>
int main(){
 Gate g; unsigned t=0; auto s=[&](bool a,bool b){t+=100;return g.step(a,b,t,4000);};
 s(0,0);s(1,0);s(0,0);s(0,1);assert(s(0,0)==1);
 s(0,1);s(0,0);s(1,0);assert(s(0,0)==-1);
 s(1,1);assert(s(0,0)==0);
 s(1,0);t+=5000;assert(s(0,0)==0);
 s(1,0);s(1,1);s(1,0);assert(s(0,0)==0);
 s(0,1);s(1,0);assert(s(0,0)==0);
 s(1,0);s(0,0);s(1,0);s(0,1);assert(s(0,0)==0);
 s(1,0);g.armAgain();s(0,1);assert(s(0,0)==0);
 for(int i=0;i<4;i++){s(1,0);s(0,1);assert(s(0,0)==1);}
 assert(g.current()==4&&g.current()>g.maximum);g.reset();assert(g.current()==0);
}
