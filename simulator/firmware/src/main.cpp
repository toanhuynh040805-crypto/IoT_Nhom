// Additive demo adapter. The original ESP32 algorithm is compiled unchanged.
#include <Arduino.h>
#include <WiFi.h>
#include <PubSubClient.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <cstdio>
#include <cstring>
static bool virtualInput = false;
static int simA = 100, simB = 100;
static unsigned long lastFrame = 0;
static unsigned long inputPulse(uint8_t pin, uint8_t level, unsigned long timeout) {
  if (virtualInput && (pin == 18 || pin == 23)) {
    const int cm = pin == 18 ? simA : simB;
    return (unsigned long)(cm * 2.0 / 0.034 + 0.5);
  }
  return ::pulseIn(pin, level, timeout);
}
// The loop macro also rewrites mqtt.loop() inside the included source.
 // Adapt that call without modifying the original firmware.
class DemoMqttClient : public PubSubClient {
public:
  using PubSubClient::PubSubClient;
  bool originalLoop() { return PubSubClient::loop(); }
};
#define PubSubClient DemoMqttClient
#define pulseIn inputPulse
#define loop originalLoop
#include "../../../src/main.cpp"
#undef loop
#undef pulseIn
#undef PubSubClient

static char lineBuffer[96];
static unsigned int lineLength = 0;
static bool overflowed = false;
static char ackId[33] = {};
static bool readFrame() {
  while (Serial.available()) {
    char ch = (char)Serial.read();
    if (ch == '\r') continue;
    if (ch != '\n') {
      if (lineLength < sizeof(lineBuffer) - 1) lineBuffer[lineLength++] = ch;
      else overflowed = true;
      continue;
    }
    lineBuffer[lineLength] = '\0';
    lineLength = 0;
    if (overflowed) { overflowed = false; continue; }
    int a, b; char id[33], extra;
    if (sscanf(lineBuffer, "SIM %32s %d %d %c", id, &a, &b, &extra) == 3 &&
        a >= 2 && a <= 400 && b >= 2 && b <= 400) {
      virtualInput = true; simA = a; simB = b; lastFrame = millis();
      strcpy(ackId, id); return true;
    }
    if (sscanf(lineBuffer, "REAL %32s %c", id, &extra) == 1) {
      virtualInput = false; strcpy(ackId, id); return true;
    }
    Serial.println("SIM_BAD_FRAME");
  }
  return false;
}
void loop() {
  bool received = readFrame();
  if (virtualInput && millis() - lastFrame > 15000) { simA = simB = 100; }
  originalLoop();
  if (received) { Serial.print("SIM_ACK "); Serial.println(ackId); }
}
