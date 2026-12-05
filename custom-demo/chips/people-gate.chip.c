#include "wokwi-api.h"
#include <stdint.h>
#include <stdbool.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include "gate_model.h"
#define W 520
#define H 220
typedef struct gate gate_t;
typedef struct {gate_t* gate; pin_t trig,echo; timer_t timer; uint8_t phase; int cm;} channel_t;
struct gate{channel_t ch[2]; timer_t tick; uart_dev_t uart; buffer_t fb; uint32_t w,h; uint32_t pixels[W*H]; char line[96],id[33],scenario[24],reply[80]; unsigned len; bool overflow,active; uint64_t start; sample_t s;};
static void rect(gate_t*g,int x,int y,int w,int h,uint32_t c){
 for(int j=y;j<y+h;j++)for(int i=x;i<x+w;i++)if(i>=0&&i<W&&j>=0&&j<H)g->pixels[j*W+i]=c;
}
#define RGB(r,g,b) (0xff000000u|((uint32_t)(b)<<16)|((uint32_t)(g)<<8)|(r))
static void person(gate_t*g,int x,uint32_t color){
 int p=260+x*2;rect(g,p-8,110,16,17,RGB(222,173,126));rect(g,p-13,127,26,29,color);
 rect(g,p-12,156,9,24,RGB(32,53,74));rect(g,p+3,156,9,24,RGB(32,53,74));
 rect(g,p-19,130,6,23,RGB(222,173,126));rect(g,p+13,130,6,23,RGB(222,173,126));
}
// Small 5x7 uppercase labels. Only required glyphs.
static const char* glyph(char c){
 switch(c){
 case 'A':return "01110100011000111111100011000110001";
 case 'B':return "11110100011000111110100011000111110";
 case 'I':return "11111001000010000100001000010011111";
 case 'N':return "10001110011010110011100011000110001";
 case 'O':return "01110100011000110001100011000101110";
 case 'U':return "10001100011000110001100011000101110";
 case 'T':return "11111001000010000100001000010000100";
 case 'F':return "11111100001000011110100001000010000";
 case 'E':return "11111100001000011110100001000011111";
 case 'D':return "11110100011000110001100011000111110";
 case 'R':return "11110100011000111110101001001010001";
 case 'Y':return "10001100010101000100001000010000100";
 case 'L':return "10000100001000010000100001000011111";
 case 'S':return "01111100001000001110000010000111110";
 case 'M':return "10001110111010110101100011000110001";
 case 'C':return "01111100001000010000100001000001111";
 case 'P':return "11110100011000111110100001000010000";
 case 'G':return "01111100001000010111100011000101111";
 default:return "00000000000000000000000000000000000";
 }}
static void label(gate_t*g,int x,int y,const char*s,int z,uint32_t c){
 for(;*s;s++,x+=6*z){const char*p=glyph(*s);for(int k=0;k<35;k++)if(p[k]=='1')rect(g,x+(k%5)*z,y+(k/5)*z,z,z,c);}
}
static void draw(gate_t*g){
 uint32_t navy=RGB(23,48,72),cyan=RGB(54,170,200),pale=RGB(224,241,248),white=RGB(255,255,255);
 rect(g,0,0,W,H,RGB(233,241,248));rect(g,0,0,W,32,navy);
 label(g,12,9,"PEOPLE GATE",2,white);
 label(g,365,9,g->active?"RUNNING":"IDLE",2,white);
 rect(g,30,70,460,119,white);rect(g,30,70,460,9,RGB(90,112,136));rect(g,30,180,460,9,RGB(90,112,136));
 for(int i=0;i<2;i++){int x=i?340:180;bool on=(i?g->s.b:g->s.a)<50;
   rect(g,x-34,79,68,101,on?RGB(113,209,234):pale);
   rect(g,x-20,56,40,23,navy);rect(g,x-15,61,12,12,RGB(196,212,224));rect(g,x+3,61,12,12,RGB(196,212,224));
   label(g,x-5,39,i?"B":"A",2,navy);label(g,x-17,194,on?"ON":"OFF",2,on?RGB(9,121,82):navy);
 }
 label(g,42,194,"OUT",2,navy);label(g,445,194,"IN",2,navy);
 if(g->s.visible)person(g,g->s.x,RGB(35,106,162));
 if(g->s.second)person(g,g->s.x2,RGB(28,150,114));
 rect(g,244,89,32,3,cyan);rect(g,271,84,5,13,cyan);
 buffer_write(g->fb,0,g->pixels,sizeof(g->pixels));
}
static void echo_timer(void* data){
 channel_t*c=data;
 if(c->phase==1){pin_write(c->echo,HIGH);c->phase=2;timer_start(c->timer,(uint32_t)c->cm*58,false);}
 else{pin_write(c->echo,LOW);c->phase=0;}
}
static void trigger(void*data,pin_t pin,uint32_t value){
 channel_t*c=data;(void)pin;(void)value;
 if(c->phase)return;
 c->cm=(c==&c->gate->ch[0])?c->gate->s.a:c->gate->s.b;
 c->phase=1;timer_start(c->timer,200,false);
}
static void reply(gate_t*g,const char* verb){
 int n=snprintf(g->reply,sizeof(g->reply),"%s %s\n",verb,g->id);
 if(n>0&&n<(int)sizeof(g->reply))uart_write(g->uart,(uint8_t*)g->reply,(uint32_t)n);
}
static void tick(void*data){
 gate_t*g=data;
 if(g->active){g->s=sample(g->scenario,(uint32_t)((get_sim_nanos()-g->start)/1000000));
   if(g->s.done){g->active=false;g->s.visible=false;g->s.second=false;g->s.a=g->s.b=100;reply(g,"DONE");}}
 draw(g);
}
static void rx(void*data,uint8_t byte){
 gate_t*g=data;if(byte=='\r')return;
 if(byte!='\n'){if(g->len<sizeof(g->line)-1)g->line[g->len++]=(char)byte;else g->overflow=true;return;}
 g->line[g->len]=0;g->len=0;if(g->overflow){g->overflow=false;return;}
 char id[33],scenario[24],extra;
 if(sscanf(g->line,"S %32s %23s %c",id,scenario,&extra)==2&&!g->active){
   strcpy(g->id,id);strcpy(g->scenario,scenario);g->start=get_sim_nanos();g->active=true;g->s=sample(scenario,0);reply(g,"START");
 }else if(sscanf(g->line,"X %32s %c",id,&extra)==1&&!strcmp(id,g->id)){
   g->active=false;g->s=(sample_t){.a=100,.b=100};reply(g,"STOP");
 }
}
void chip_init(void){
 gate_t*g=calloc(1,sizeof(gate_t));g->s=(sample_t){.a=100,.b=100};
 g->fb=framebuffer_init(&g->w,&g->h);
 const char*trigs[]={"TRIG_A","TRIG_B"},*echoes[]={"ECHO_A","ECHO_B"};
 for(int i=0;i<2;i++){channel_t*c=&g->ch[i];c->gate=g;c->trig=pin_init(trigs[i],INPUT);c->echo=pin_init(echoes[i],OUTPUT);pin_write(c->echo,LOW);
   const timer_config_t tc={.callback=echo_timer,.user_data=c};c->timer=timer_init(&tc);
   const pin_watch_config_t wc={.edge=FALLING,.pin_change=trigger,.user_data=c};pin_watch(c->trig,&wc);}
 const uart_config_t uc={.rx=pin_init("RX",INPUT),.tx=pin_init("TX",INPUT_PULLUP),.baud_rate=115200,.rx_data=rx,.user_data=g};
 g->uart=uart_init(&uc);
 const timer_config_t tc={.callback=tick,.user_data=g};g->tick=timer_init(&tc);timer_start(g->tick,50000,true);
 draw(g);
}
