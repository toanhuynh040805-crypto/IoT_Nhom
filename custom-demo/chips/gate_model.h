#ifndef GATE_MODEL_H
#define GATE_MODEL_H
#include <stdint.h>
#include <stdbool.h>
#include <string.h>
// Positions in normalized corridor coordinates, not physical centimetres.
// One pass 4 seconds. Sensors at x=-40,+40; active within 17 units.
typedef struct { int x, x2, a, b; bool visible, second, done; int pass_index, direction; } sample_t;
static int abs_i(int x){return x<0?-x:x;}
static int pass_x(uint32_t ms,bool out){int x=-100+(int)(ms*200/3600);if(x>100)x=100;return out?-x:x;}
static sample_t sample(const char* scenario,uint32_t ms){
 sample_t s={0}; s.x=-100; s.x2=100; s.a=100; s.b=100; s.visible=true; s.pass_index=-1; s.direction=0;
 if(!strcmp(scenario,"NORMAL_6")||!strcmp(scenario,"OVER_4")||!strcmp(scenario,"IN")||!strcmp(scenario,"OUT")){
   int n=!strcmp(scenario,"NORMAL_6")?6:!strcmp(scenario,"OVER_4")?4:1;
   uint32_t k=ms/4400, t=ms%4400;
   if(k>=(uint32_t)n){s.done=true;s.visible=false;return s;}
   bool out=!strcmp(scenario,"OUT")||(!strcmp(scenario,"NORMAL_6")&&k>=4);
   s.pass_index=(int)k; s.direction=out?-1:1;
   s.x=pass_x(t,out);
 }else if(!strcmp(scenario,"TURN")){
   if(ms<1300)s.x=-100+(int)(ms*60/1300);
   else if(ms<2600)s.x=-40-(int)((ms-1300)*60/1300);
   else s.visible=false;
   if(ms>=34000)s.done=true;
 }else if(!strcmp(scenario,"JAM")){
   s.x=ms<1300?-100+(int)(ms*60/1300):-40;
   if(ms>=33000)s.visible=false;
   if(ms>=35000)s.done=true;
 }else if(!strcmp(scenario,"BOTH")){
   s.visible=ms<1800;s.second=s.visible;s.x=-40;s.x2=40;
   if(ms>=2600)s.done=true;
 }else if(!strcmp(scenario,"NEAR")){
   s.visible=ms<4000;s.second=ms>=300&&ms<4300;
   s.x=pass_x(ms,false);s.x2=pass_x(ms>=300?ms-300:0,false);
   if(ms>=5000)s.done=true;
 }else{s.visible=false;s.done=true;}
 if((s.visible&&abs_i(s.x+40)<=17)||(s.second&&abs_i(s.x2+40)<=17))s.a=25;
 if((s.visible&&abs_i(s.x-40)<=17)||(s.second&&abs_i(s.x2-40)<=17))s.b=25;
 return s;
}
#endif
