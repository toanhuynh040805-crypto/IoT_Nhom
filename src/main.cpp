#include <Arduino.h>
#include <WiFi.h>
#include <PubSubClient.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <math.h>
#include "gate.h"
#define ROOT "nhom17/webots/"
LiquidCrystal_I2C lcd(0x27,16,2);
WiFiClient net;
PubSubClient mqtt(net);
Gate gate;
bool useWebots=true, fresh=false;
float a=100,b=100;
uint32_t lastFrame=0,lastTick=0,lastPub=0,lastConnect=0,lastWifi=0,seq=0;
unsigned long session=0;
String boot;
String lastCommandId="", lastCommandAction="", lastCommandResult="";
const int TRIG_A=5,ECHO_A=18,TRIG_B=19,ECHO_B=23,GREEN=25,RED=26,BUZZER=27;
void line(int row,String s){while(s.length()<16)s+=" ";lcd.setCursor(0,row);lcd.print(s.substring(0,16));}
float distance(int t,int e){digitalWrite(t,LOW);delayMicroseconds(2);digitalWrite(t,HIGH);delayMicroseconds(10);digitalWrite(t,LOW);unsigned long us=pulseIn(e,HIGH,30000);return us?us*0.017f:999;}
void outputs(){
  bool over=gate.current()>gate.maximum;
  digitalWrite(GREEN,!over);digitalWrite(RED,over);
  static bool sounding=false;
  if(over!=sounding){if(over)tone(BUZZER,1000);else noTone(BUZZER);sounding=over;}
  line(0,"IN:"+String(gate.in)+" OUT:"+String(gate.out));
  line(1,"CUR:"+String(gate.current())+"/"+String(gate.maximum)+(over?" OVER":gate.current()==gate.maximum?" MAX":useWebots&&!fresh?" WAIT":" OK"));
}
void report(const char* event=nullptr){
 if(!mqtt.connected())return;
 char buf[448];
 snprintf(buf,sizeof(buf),"{\"in\":%d,\"out\":%d,\"current\":%d,\"max\":%d,\"a\":%.1f,\"b\":%.1f,\"source\":\"%s\",\"fresh\":%s,\"fsm\":\"%s\",\"status\":\"%s\",\"boot_id\":\"%s\",\"cmd_id\":\"%s\",\"cmd_action\":\"%s\",\"cmd_result\":\"%s\"}",gate.in,gate.out,gate.current(),gate.maximum,a,b,useWebots?"WEBOTS":"HC_SR04",fresh?"true":"false",gate.name(),gate.current()>gate.maximum?"OVER_LIMIT":gate.current()==gate.maximum?"MAX":"AVAILABLE",boot.c_str(),lastCommandId.c_str(),lastCommandAction.c_str(),lastCommandResult.c_str());
 mqtt.publish(ROOT "status",buf,false);
 if(event){char ev[128];snprintf(ev,sizeof(ev),"{\"event\":\"%s\",\"in\":%d,\"out\":%d,\"current\":%d,\"boot_id\":\"%s\"}",event,gate.in,gate.out,gate.current(),boot.c_str());mqtt.publish(ROOT "event",ev,false);}
}
void sample(float x,float y){
 a=x;b=y;int change=gate.step(a<50,b<50,millis(),useWebots?4000:30000);
 if(change){outputs();report(change>0?"IN":"OUT");}
}
void callback(char* topic,byte* payload,unsigned len){
 if(len>120)return;char s[121];memcpy(s,payload,len);s[len]=0;
 if(!strcmp(topic,ROOT "distance")){
   if(!useWebots)return;
   unsigned long id,n;float x,y;char extra;
   if(sscanf(s,"%lu %lu %f %f %c",&id,&n,&x,&y,&extra)!=4||!id||!n||!isfinite(x)||!isfinite(y)||x<0||x>999||y<0||y>999)return;
   if(id!=session){session=id;seq=0;gate.armAgain();}
   if(n<=seq)return;
   if(!fresh||millis()-lastFrame>1200)gate.armAgain();
   seq=n;lastFrame=millis();fresh=true;sample(x,y);return;
 }
 String action;
 if(!strcmp(topic,ROOT "cmd/reset"))action="reset";
 else if(!strcmp(topic,ROOT "cmd/max"))action="max";
 else if(!strcmp(topic,ROOT "cmd/mode"))action="mode";
 else return;
 String value=s, id="";
 int sep=value.indexOf('|');
 if(sep>=0){
   id=value.substring(0,sep);value=value.substring(sep+1);
   if(id.length()<1||id.length()>40)return;
   for(unsigned i=0;i<id.length();i++){char c=id[i];if(!((c>='0'&&c<='9')||(c>='a'&&c<='z')||(c>='A'&&c<='Z')||c=='-'))return;}
   if(id==lastCommandId){report();return;}
 }
 bool ok=false;
 const char* event=nullptr;
 if(action=="reset"&&value=="RESET"){gate.reset();ok=true;event="RESET";}
 else if(action=="max"){
   char* tail;long n=strtol(value.c_str(),&tail,10);
   if(value.length()&&!*tail&&n>=1&&n<=999){gate.maximum=n;ok=true;event="SET_MAX";}
 }else if(action=="mode"&&(value=="WEBOTS"||value=="MANUAL")){
   useWebots=value=="WEBOTS";fresh=false;gate.armAgain();session=0;seq=0;a=b=100;ok=true;event="MODE";
 }
 if(id.length()){lastCommandId=id;lastCommandAction=action;lastCommandResult=ok?"OK":"REJECTED";}
 if(ok)outputs();
 Serial.printf("[CMD] %s %s id=%s %s\n",action.c_str(),value.c_str(),id.c_str(),ok?"OK":"REJECTED");
 report(event);
}
void setup(){
 Serial.begin(115200);boot=String(esp_random(),HEX);
 pinMode(TRIG_A,OUTPUT);pinMode(ECHO_A,INPUT);pinMode(TRIG_B,OUTPUT);pinMode(ECHO_B,INPUT);
 pinMode(GREEN,OUTPUT);pinMode(RED,OUTPUT);pinMode(BUZZER,OUTPUT);
 Wire.begin(21,22);lcd.init();lcd.backlight();outputs();
 WiFi.mode(WIFI_STA);WiFi.begin("Wokwi-GUEST","",6);
 mqtt.setServer("host.wokwi.internal",1883);mqtt.setCallback(callback);mqtt.setBufferSize(512);mqtt.setSocketTimeout(1);
}
void loop(){
 uint32_t now=millis();
 if(WiFi.status()!=WL_CONNECTED){if(now-lastWifi>10000){lastWifi=now;WiFi.reconnect();}}
 else if(!mqtt.connected()&&(lastConnect==0||now-lastConnect>3000)){
   lastConnect=now;String id="pg-webots-"+boot;
   if(mqtt.connect(id.c_str())){
     bool sub=mqtt.subscribe(ROOT "distance",0);
     sub=mqtt.subscribe(ROOT "cmd/reset",1)&&sub;
     sub=mqtt.subscribe(ROOT "cmd/max",1)&&sub;
     sub=mqtt.subscribe(ROOT "cmd/mode",1)&&sub;
     Serial.printf("[MQTT] %s\n",sub?"subscriptions sent":"subscribe failed");
     if(!sub){mqtt.disconnect();}else{gate.armAgain();fresh=false;report();}
   }
 }
 if(mqtt.connected())mqtt.loop();
 if(useWebots){if(fresh&&(!mqtt.connected()||millis()-lastFrame>1200)){fresh=false;gate.armAgain();a=b=100;}}
 else if(now-lastTick>=100){lastTick=now;float x=distance(TRIG_A,ECHO_A);delay(40);float y=distance(TRIG_B,ECHO_B);fresh=true;sample(x,y);}
 if(now-lastPub>=400){lastPub=now;outputs();report();Serial.printf("[%s] A=%.1f B=%.1f IN=%d OUT=%d CUR=%d %s\n",useWebots?"WEBOTS":"HC_SR04",a,b,gate.in,gate.out,gate.current(),gate.name());}
 delay(5);
}
