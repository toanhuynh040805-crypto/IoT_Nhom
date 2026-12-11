#include <Arduino.h>
#include <WiFi.h>
#include <PubSubClient.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include "../chips/gate_model.h"

// =====================================================
// DE TAI 52 - NHOM 17
// DEM KHACH VAO/RA & GIOI HAN SO NGUOI
// 2x HC-SR04 + ESP32 + LCD + LED + Buzzer + MQTT
// =====================================================

#define TRIG_A 5
#define ECHO_A 18
#define TRIG_B 19
#define ECHO_B 23
#define LED_GREEN 25
#define LED_RED 26
#define BUZZER 27
#define SDA_PIN 21
#define SCL_PIN 22

LiquidCrystal_I2C lcd(0x27, 16, 2);

const float DISTANCE_LIMIT_CM = 50.0;
// Cho 30 giay de thao tac slider Wokwi khi demo
const unsigned long PASS_TIMEOUT_MS = 30000;

int totalIn = 0;
int totalOut = 0;
int currentPeople = 0;
int maxPeople = 3;

enum State { IDLE, A_FIRST, B_FIRST };
State state = IDLE;
unsigned long stateStartTime = 0;
bool previousA = false;
bool previousB = false;

const char* WIFI_SSID = "Wokwi-GUEST";
const char* WIFI_PASSWORD = "";
const char* MQTT_HOST = "host.wokwi.internal";
const int MQTT_PORT = 1883;

const char* TOPIC_STATUS = "nhom17/people/status";
const char* TOPIC_EVENT = "nhom17/people/event";
const char* TOPIC_CMD_RESET = "nhom17/people/cmd/reset";
const char* TOPIC_CMD_MAX = "nhom17/people/cmd/max";

WiFiClient wifiClient;
PubSubClient mqtt(wifiClient);
unsigned long lastMqttReconnectAttempt = 0;
unsigned long lastSensorLog = 0;
unsigned long lastStatusPublish = 0;
const unsigned long STATUS_PUBLISH_INTERVAL_MS = 5000;

float readDistance(int trigPin, int echoPin) {
  digitalWrite(trigPin, LOW);
  delayMicroseconds(2);
  digitalWrite(trigPin, HIGH);
  delayMicroseconds(10);
  digitalWrite(trigPin, LOW);

  long duration = pulseIn(echoPin, HIGH, 30000);
  if (duration == 0) return 999.0;
  return duration * 0.034 / 2.0;
}

void printPaddedLine(uint8_t row, const String& text) {
  lcd.setCursor(0, row);
  String line = text;
  if (line.length() > 16) line = line.substring(0, 16);
  while (line.length() < 16) line += ' ';
  lcd.print(line);
}

void showIdleScreen() {
  printPaddedLine(0, "IN:" + String(totalIn) + " OUT:" + String(totalOut));

  String line2 = "CUR:" + String(currentPeople) + "/" + String(maxPeople);
  if (currentPeople > maxPeople) line2 += " OVER";
  else if (currentPeople == maxPeople) line2 += " MAX";
  else line2 += " OK";
  printPaddedLine(1, line2);
}

void showWaitForB() {
  printPaddedLine(0, "SENSOR A: ON");
  printPaddedLine(1, "CHO SENSOR B");
}

void showWaitForA() {
  printPaddedLine(0, "SENSOR B: ON");
  printPaddedLine(1, "CHO SENSOR A");
}

void updateOutputs() {
  currentPeople = totalIn - totalOut;
  if (currentPeople < 0) currentPeople = 0;

  // Chi canh bao khi SO NGUOI VUOT QUA gioi han.
  // Vi du maxPeople = 3: 0..3 van LED xanh, tu 4 tro len LED do + buzzer.
  bool overLimit = currentPeople > maxPeople;

  digitalWrite(LED_GREEN, overLimit ? LOW : HIGH);
  digitalWrite(LED_RED, overLimit ? HIGH : LOW);

  if (overLimit) tone(BUZZER, 1000);
  else noTone(BUZZER);

  showIdleScreen();
}

bool activeRun();

void publishStatus() {
  if (!mqtt.connected()) return;

  String status;
  if (currentPeople > maxPeople) status = "OVER_LIMIT";
  else if (currentPeople == maxPeople) status = "MAX";
  else status = "AVAILABLE";

  String payload = "{\"in\":" + String(totalIn) +
                   ",\"out\":" + String(totalOut) +
                   ",\"current\":" + String(currentPeople) +
                   ",\"max\":" + String(maxPeople) +
                   ",\"status\":\"" + status + "\",\"source\":\""+String(activeRun()?"AUTO_TEST":"HC_SR04")+"\"}";

  mqtt.publish(TOPIC_STATUS, payload.c_str(), true);
}

void publishEvent(const char* eventName) {
  if (!mqtt.connected()) return;

  String payload = "{\"event\":\"" + String(eventName) +
                   "\",\"in\":" + String(totalIn) +
                   ",\"out\":" + String(totalOut) +
                   ",\"current\":" + String(currentPeople) + ",\"source\":\""+String(activeRun()?"AUTO_TEST":"HC_SR04")+"\"}";

  mqtt.publish(TOPIC_EVENT, payload.c_str());
}


 // V2 lab: software test samples only; original circuit and hardware inputs unchanged.
 const char* TOPIC_RUN_CMD="nhom17/people/lab/cmd";
 const char* TOPIC_RUN_STATUS="nhom17/people/lab/run";
 const char* TOPIC_TELEMETRY="nhom17/people/lab/telemetry";
 const char* TOPIC_ACK="nhom17/people/lab/ack";
 unsigned long lastTelemetry=0;
 String runId="", scenario="", runState="IDLE";
 sample_t demoSample = {};
 int samplePass=-1, sampleBeforeIn=0;
 String bootId="";
 int beforeIn=0,beforeOut=0,beforeCurrent=0,beforeMax=3;
 int expectedIn=0,expectedOut=0;
 bool scored=false;
 bool manualArmed=true;
 int endIn=0,endOut=0,endCurrent=0,endMax=3;
 unsigned long runChanged=0, lastRunPublish=0;
 bool activeRun(){return runState=="RUNNING";}
 void publishRun(){
   if(!mqtt.connected())return;
   const bool finished=runState=="COMPLETED"||runState=="ABORTED"||runState=="FAULT";
   const int reportIn=finished?endIn:totalIn, reportOut=finished?endOut:totalOut;
   const int reportCurrent=finished?endCurrent:currentPeople, reportMax=finished?endMax:maxPeople;
   String verdict="NOT_EVALUATED";
   if(runState=="COMPLETED"&&scored){
      verdict=(reportIn-beforeIn==expectedIn&&reportOut-beforeOut==expectedOut&&
        reportCurrent==beforeCurrent+expectedIn-expectedOut)?"PASS":"FAIL";
   }
   String p="{\"run_id\":\""+runId+"\",\"boot_id\":\""+bootId+"\",\"scenario\":\""+scenario+
     "\",\"state\":\""+runState+"\",\"before_in\":"+String(beforeIn)+",\"before_out\":"+String(beforeOut)+
     ",\"before_current\":"+String(beforeCurrent)+",\"before_max\":"+String(beforeMax)+
     ",\"in\":"+String(reportIn)+",\"out\":"+String(reportOut)+",\"current\":"+String(reportCurrent)+
     ",\"max\":"+String(reportMax)+",\"source\":\""+String(activeRun()?"AUTO_TEST":"HC_SR04")+
     "\",\"a\":"+String(activeRun()?demoSample.a:100)+",\"b\":"+String(activeRun()?demoSample.b:100)+
     ",\"x\":"+String(demoSample.x)+",\"x2\":"+String(demoSample.x2)+
     ",\"visible\":"+String(activeRun()&&demoSample.visible?"true":"false")+
     ",\"second\":"+String(activeRun()&&demoSample.second?"true":"false")+
     ",\"pass_index\":"+String(activeRun()?demoSample.pass_index:-1)+
     ",\"direction\":"+String(activeRun()?demoSample.direction:0)+
     ",\"entry_no\":"+String(activeRun()&&demoSample.direction==1&&demoSample.pass_index>=0?sampleBeforeIn+1:0)+
     ",\"entry_confirmed\":"+String(activeRun()&&demoSample.direction==1&&demoSample.pass_index>=0&&totalIn>sampleBeforeIn?"true":"false")+
     ",\"expected_in\":"+String(expectedIn)+
     ",\"expected_out\":"+String(expectedOut)+",\"verdict\":\""+verdict+"\"}";
   mqtt.publish(TOPIC_RUN_STATUS,p.c_str(),true);
 }
 void finishRun(const char* finalState){
   // Freeze the result before manual counting resumes.
   endIn=totalIn;endOut=totalOut;endCurrent=currentPeople;endMax=maxPeople;
   runState=finalState;state=IDLE;previousA=false;previousB=false;
   manualArmed=false; // Require both original sensors clear before accepting a new edge.
   updateOutputs();publishRun();publishStatus();
   Serial.println("[SOURCE] HC-SR04 - CHO HAI CAM BIEN TRONG");
 }
 bool validRunId(const String& id){
   if(id.length()<1||id.length()>32)return false;
   for(unsigned i=0;i<id.length();i++){char c=id[i];if(!((c>='0'&&c<='9')||(c>='a'&&c<='z')||(c>='A'&&c<='Z')||c=='-'))return false;}
   return true;
 }
 void ack(const String& id,bool ok,const char* reason){
   if(!mqtt.connected())return;
   String p="{\"id\":\""+id+"\",\"ok\":"+String(ok?"true":"false")+",\"reason\":\""+String(reason)+"\"}";
   mqtt.publish(TOPIC_ACK,p.c_str(),false);
 }
 void publishTelemetry(float a,float b,bool automatic){
   if(!mqtt.connected()||millis()-lastTelemetry<500)return;
   lastTelemetry=millis();
   const char* fsm=state==IDLE?"IDLE":state==A_FIRST?"A_FIRST":"B_FIRST";
   String p="{\"boot_id\":\""+bootId+"\",\"source\":\""+String(automatic?"AUTO_TEST":"HC_SR04")+
     "\",\"a\":"+String(a,1)+",\"b\":"+String(b,1)+",\"fsm\":\""+String(fsm)+
     "\",\"ready\":"+String(!activeRun()&&manualArmed&&!previousA&&!previousB&&state==IDLE?"true":"false")+
     ",\"in\":"+String(totalIn)+",\"out\":"+String(totalOut)+",\"current\":"+String(currentPeople)+
     ",\"max\":"+String(maxPeople)+",\"status\":\""+String(currentPeople>maxPeople?"OVER_LIMIT":currentPeople==maxPeople?"MAX":"AVAILABLE")+"\"}";
   mqtt.publish(TOPIC_TELEMETRY,p.c_str(),false);
 }
 void runCommand(String message){
   if(message=="STOP"){
     if(activeRun())finishRun("ABORTED");
     return;
   }
   int sep=message.indexOf('|');if(sep<1)return;
   String id=message.substring(0,sep),name=message.substring(sep+1);
   if(!validRunId(id))return;
   if(name=="STOP"){if(activeRun()){finishRun("ABORTED");ack(id,true,"STOPPED");}else ack(id,false,"NO_ACTIVE_RUN");return;}
   if(activeRun()){ack(id,false,"BUSY");return;}
   if(name=="RESET"){
     totalIn=totalOut=currentPeople=0;state=IDLE;manualArmed=false;
     updateOutputs();publishStatus();publishEvent("RESET");ack(id,true,"RESET");return;
   }
   if(name.startsWith("MAX:")){
     String v=name.substring(4);bool valid=v.length()>0&&v.length()<=3;
     for(unsigned i=0;i<v.length();i++)if(v[i]<'0'||v[i]>'9')valid=false;
     int n=v.toInt();if(!valid||n<1||n>999){ack(id,false,"INVALID_MAX");return;}
     maxPeople=n;updateOutputs();publishStatus();publishEvent("SET_MAX");ack(id,true,"MAX_UPDATED");return;
   }
   if(id==runId){ack(id,false,"DUPLICATE");return;}
   if(state!=IDLE||previousA||previousB||!manualArmed){ack(id,false,"SENSORS_NOT_CLEAR");return;}
   int ei=0,eo=0;bool score=true;
   if(name=="IN")ei=1;
   else if(name=="OUT")eo=currentPeople>0?1:0;
   else if(name=="NORMAL_6"){ei=4;eo=2;}
   else if(name=="OVER_4")ei=4;
   else if(name=="TURN"||name=="BOTH"||name=="JAM"){}
   else if(name=="NEAR")score=false;
   else {ack(id,false,"UNKNOWN_SCENARIO");return;}
   runId=id;scenario=name;beforeIn=totalIn;beforeOut=totalOut;beforeCurrent=currentPeople;beforeMax=maxPeople;
   expectedIn=ei;expectedOut=eo;scored=score;runState="RUNNING";runChanged=millis();
   demoSample=sample(scenario.c_str(),0);
   samplePass=demoSample.pass_index; sampleBeforeIn=totalIn;
   Serial.println("[SOURCE] SOFTWARE TEST - NO EXTRA HARDWARE");
   publishRun();ack(id,true,"STARTED");
 }
 void pollRun(bool sampledAutomatic){
   if(sampledAutomatic&&activeRun()&&demoSample.done)finishRun("COMPLETED");
   if(activeRun()&&millis()-runChanged>120000UL)finishRun("FAULT");
   unsigned long interval=activeRun()?500UL:2000UL;
   if(millis()-lastRunPublish>=interval){lastRunPublish=millis();publishRun();}
 }

void mqttCallback(char* topic, byte* payload, unsigned int length) {
  String message;
  for (unsigned int i = 0; i < length; i++) {
    message += (char)payload[i];
  }

  if(String(topic)==TOPIC_RUN_CMD){runCommand(message);return;}
  if(activeRun())return; // Freeze reset/MAX for a reproducible scenario.
  Serial.print("[MQTT] ");
  Serial.print(topic);
  Serial.print(" -> ");
  Serial.println(message);

  if (String(topic) == TOPIC_CMD_RESET &&
      (message == "RESET" || message == "reset" || message == "1")) {
    totalIn = 0;
    totalOut = 0;
    currentPeople = 0;
    state = IDLE;
    manualArmed=false;

    updateOutputs();
    publishStatus();
    publishEvent("RESET");
    Serial.println("DA RESET BO DEM");
  }

  if (String(topic) == TOPIC_CMD_MAX) {
    int newMax = message.toInt();
    if (newMax > 0 && newMax <= 999) {
      maxPeople = newMax;
      updateOutputs();
      publishStatus();
      publishEvent("SET_MAX");
      Serial.print("MAX MOI = ");
      Serial.println(maxPeople);
    }
  }
}

void connectWiFi() {
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD, 6);

  Serial.print("Dang ket noi WiFi");
  unsigned long start = millis();

  while (WiFi.status() != WL_CONNECTED && millis() - start < 10000) {
    delay(250);
    Serial.print('.');
  }

  if (WiFi.status() == WL_CONNECTED) {
    Serial.println(" OK");
    Serial.print("IP: ");
    Serial.println(WiFi.localIP());
  } else {
    Serial.println(" TIMEOUT - VAN CHAY CAM BIEN");
  }
}

bool connectMqtt() {
  if (WiFi.status() != WL_CONNECTED) return false;

  String clientId = "nhom17-esp32-" + String((uint32_t)ESP.getEfuseMac(), HEX);

  Serial.print("Dang ket noi MQTT... ");
  if (!mqtt.connect(clientId.c_str())) {
    Serial.print("FAILED rc=");
    Serial.println(mqtt.state());
    return false;
  }

  mqtt.subscribe(TOPIC_CMD_RESET);
  mqtt.subscribe(TOPIC_CMD_MAX);
  mqtt.subscribe(TOPIC_RUN_CMD,1);
  publishRun();
  publishStatus();

  Serial.println("OK");
  return true;
}

void confirmIn() {
  totalIn++;
  state = IDLE;
  updateOutputs();
  publishEvent("IN");
  publishStatus();
  Serial.println(">>> KHACH VAO: A -> B");
}

void confirmOut() {
  currentPeople = totalIn - totalOut;

  if (currentPeople > 0) {
    totalOut++;
    updateOutputs(); // V2 only: publish a consistent OUT event.
    Serial.println("<<< KHACH RA: B -> A");
    publishEvent("OUT");
  } else {
    Serial.println("KHONG THE OUT VI CURRENT = 0");
  }

  state = IDLE;
  updateOutputs();
  publishStatus();
}

void setup() {
  Serial.begin(115200);
  bootId=String(esp_random(),HEX);
  delay(100);
  Serial.println();
  Serial.println("=== DE TAI 52 - NHOM 17 ===");

  pinMode(TRIG_A, OUTPUT);
  pinMode(ECHO_A, INPUT);
  pinMode(TRIG_B, OUTPUT);
  pinMode(ECHO_B, INPUT);
  pinMode(LED_GREEN, OUTPUT);
  pinMode(LED_RED, OUTPUT);
  pinMode(BUZZER, OUTPUT);
  noTone(BUZZER);

  Wire.begin(SDA_PIN, SCL_PIN);
  lcd.init();
  lcd.backlight();
  lcd.clear();
  printPaddedLine(0, "DE TAI 52");
  printPaddedLine(1, "NHOM 17");
  delay(800);

  updateOutputs();
  connectWiFi();

  mqtt.setServer(MQTT_HOST, MQTT_PORT);
  mqtt.setBufferSize(768);
  mqtt.setCallback(mqttCallback);
  mqtt.setSocketTimeout(1);
  connectMqtt();

  Serial.println("HE THONG SAN SANG");
  Serial.println("< 50cm = PHAT HIEN, >= 50cm = KHONG PHAT HIEN");
}

void loop() {
  // Automatic lab exercises inject distance samples, never GPIO or counter values.
  // Manual mode always reads the two original HC-SR04 components.
  const bool automatic = activeRun();
  float distanceA, distanceB;
  if (automatic) {
    demoSample = sample(scenario.c_str(), (uint32_t)(millis()-runChanged));
    if(demoSample.pass_index!=samplePass){samplePass=demoSample.pass_index;sampleBeforeIn=totalIn;}
    distanceA = demoSample.a; distanceB = demoSample.b;
    delay(60);
  } else {
    distanceA = readDistance(TRIG_A, ECHO_A);
    delay(60);
    distanceB = readDistance(TRIG_B, ECHO_B);
  }

  bool detectedA = distanceA < DISTANCE_LIMIT_CM;
  bool detectedB = distanceB < DISTANCE_LIMIT_CM;

  bool eventA = detectedA && !previousA;
  bool eventB = detectedB && !previousB;
  if (!automatic && !manualArmed) {
    eventA = eventB = false;
    if (!detectedA && !detectedB) manualArmed = true;
  }

  previousA = detectedA;
  previousB = detectedB;

  // Log de test slider Wokwi
  if (millis() - lastSensorLog >= 500) {
    lastSensorLog = millis();
    Serial.print(automatic ? "[AUTO_TEST] A=" : "[HC-SR04] A=");
    Serial.print(distanceA, 1);
    Serial.print("cm ");
    Serial.print(detectedA ? "ON" : "OFF");
    Serial.print(" | B=");
    Serial.print(distanceB, 1);
    Serial.print("cm ");
    Serial.print(detectedB ? "ON" : "OFF");
    Serial.print(" | STATE=");
    if (state == IDLE) Serial.println("IDLE");
    else if (state == A_FIRST) Serial.println("A_FIRST");
    else Serial.println("B_FIRST");
  }

  // 2) State machine: A->B = IN, B->A = OUT
  switch (state) {
    case IDLE:
      if (eventA && !eventB) {
        state = A_FIRST;
        stateStartTime = millis();
        showWaitForB();
        Serial.println("A PHAT HIEN TRUOC -> CHO B");
      } else if (eventB && !eventA) {
        state = B_FIRST;
        stateStartTime = millis();
        showWaitForA();
        Serial.println("B PHAT HIEN TRUOC -> CHO A");
      } else if (eventA && eventB) {
        Serial.println("A VA B CUNG PHAT HIEN -> HUY LUOT");
        printPaddedLine(0, "A+B CUNG LUC");
        printPaddedLine(1, "HUY LUOT");
        delay(400);
        updateOutputs();
      }
      break;

    case A_FIRST:
      if (detectedB) {
        confirmIn();
      } else if (millis() - stateStartTime > PASS_TIMEOUT_MS) {
        Serial.println("TIMEOUT A -> HUY LUOT");
        state = IDLE;
        updateOutputs();
      }
      break;

    case B_FIRST:
      if (detectedA) {
        confirmOut();
      } else if (millis() - stateStartTime > PASS_TIMEOUT_MS) {
        Serial.println("TIMEOUT B -> HUY LUOT");
        state = IDLE;
        updateOutputs();
      }
      break;
  }

  publishTelemetry(distanceA,distanceB,automatic);
  // 3) MQTT xu ly sau cung, khong lam anh huong viec dem
  if (mqtt.connected()) {
    mqtt.loop();

    // Heartbeat: gui lai ket qua hien tai moi 5 giay.
    // Chi publish ket qua, KHONG thay doi IN/OUT/CURRENT.
    if (millis() - lastStatusPublish >= STATUS_PUBLISH_INTERVAL_MS) {
      lastStatusPublish = millis();
      publishStatus();
    }
  } else if (WiFi.status() == WL_CONNECTED) {
    unsigned long now = millis();
    if (now - lastMqttReconnectAttempt > 10000) {
      lastMqttReconnectAttempt = now;
      connectMqtt();
    }
  }

  pollRun(automatic);
  delay(80);
}
