#include <assert.h>
#include <stdio.h>
#include "../chips/gate_model.h"
// Reference observer only: distinct A/B zones and rising-edge sequence.
static void check(const char*name,int ei,int eo){
 int state=0,in=0,out=0;bool pa=false,pb=false,done=false;unsigned start=0;
 for(unsigned t=0;t<120000;t+=100){sample_t s=sample(name,t);bool a=s.a<50,b=s.b<50,ea=a&&!pa,eb=b&&!pb;pa=a;pb=b;
 if(state==0){if(ea&&!eb){state=1;start=t;}else if(eb&&!ea){state=2;start=t;}}
 else if(state==1){if(b){in++;state=0;}else if(t-start>30000)state=0;}
 else if(state==2){if(a){out++;state=0;}else if(t-start>30000)state=0;}
 if(s.done){done=true;break;}}
 printf("%s: IN=%d OUT=%d\n",name,in,out);assert(done&&in==ei&&out==eo);
}
int main(void){
 for (int i=0;i<4;i++){sample_t a=sample("OVER_4",(uint32_t)i*4400);assert(a.pass_index==i&&a.direction==1);}
 assert(sample("NORMAL_6",4*4400).direction==-1);
 assert(sample("OUT",0).direction==-1);
 assert(sample("TURN",0).pass_index==-1);
 assert(sample("NEAR",0).direction==0);
check("IN",1,0);check("OUT",0,1);check("NORMAL_6",4,2);check("OVER_4",4,0);check("TURN",0,0);check("JAM",0,0);check("BOTH",0,0);puts("7 model checks passed (not ESP32 end-to-end)");}
