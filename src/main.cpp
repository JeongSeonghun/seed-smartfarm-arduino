#include <Arduino.h>
#include <SoftwareSerial.h>
#include "DHT.h"

// ── 핀 정의 ──────────────────────────────────────────────────────
#define DHTPIN    7
#define DHTTYPE   DHT11

#define BT_RXD    8     // HC-06 TXD → Arduino 8
#define BT_TXD    9     // HC-06 RXD → Arduino 9

#define LED_R     2
#define LED_G     3
#define LED_B     4
#define PUMP_PIN  5     // 릴레이 IN 핀 (수도펌프)
#define FAN_PIN   6     // 릴레이 IN 핀 (팬)

// ── 객체 ─────────────────────────────────────────────────────────
DHT dht(DHTPIN, DHTTYPE);
SoftwareSerial hc06(BT_RXD, BT_TXD);

// DHT11 최소 읽기 간격 2초
unsigned long lastSensorMs = 0;
const unsigned long SENSOR_COOLDOWN_MS = 2000;

// ── setup ────────────────────────────────────────────────────────
void setup() {
  Serial.begin(9600);
  hc06.begin(9600);
  dht.begin();

  int outputs[] = { LED_R, LED_G, LED_B, PUMP_PIN, FAN_PIN };
  for (int pin : outputs) {
    pinMode(pin, OUTPUT);
    digitalWrite(pin, LOW);
  }

  Serial.println(F("[BOOT] SmartFarm ready"));
}

// ── 센서 읽기 & BT 전송 ───────────────────────────────────────────
void readAndSendSensor() {
  unsigned long now = millis();
  if (now - lastSensorMs < SENSOR_COOLDOWN_MS) {
    hc06.println(F("ERR:SENSOR_COOLDOWN"));
    return;
  }
  lastSensorMs = now;

  float h = dht.readHumidity();
  float t = dht.readTemperature();

  if (isnan(h) || isnan(t)) {
    Serial.println(F("[ERR] DHT read failed"));
    hc06.println(F("ERR:DHT_FAIL"));
    return;
  }

  int lux = analogRead(A1);

  Serial.print(F("[SENSOR] H:")); Serial.print(h);
  Serial.print(F(" T:"));         Serial.print(t);
  Serial.print(F(" L:"));         Serial.println(lux);

  // Pi5 파싱 형식: SENSOR:습도:온도:조도
  hc06.print(F("SENSOR:"));
  hc06.print(h);   hc06.print(':');
  hc06.print(t);   hc06.print(':');
  hc06.println(lux);
}

// ── 명령 처리 ────────────────────────────────────────────────────
void handleCommand(const String& cmd) {
  if      (cmd == "LED_ON")    { digitalWrite(LED_R, HIGH); digitalWrite(LED_B, HIGH); }
  else if (cmd == "LED_OFF")   { digitalWrite(LED_R, LOW);  digitalWrite(LED_B, LOW); }
  else if (cmd == "PUMP_ON")   { digitalWrite(PUMP_PIN, HIGH); }
  else if (cmd == "PUMP_OFF")  { digitalWrite(PUMP_PIN, LOW); }
  else if (cmd == "FAN_ON")    { digitalWrite(FAN_PIN,  HIGH); }
  else if (cmd == "FAN_OFF")   { digitalWrite(FAN_PIN,  LOW); }
  else if (cmd == "READ_SENSOR") { readAndSendSensor(); }
  else {
    Serial.print(F("[WARN] Unknown cmd: ")); Serial.println(cmd);
  }
}

// ── loop ─────────────────────────────────────────────────────────
void loop() {
  if (hc06.available()) {
    String cmd = hc06.readStringUntil('\n');
    cmd.trim();
    if (cmd.length() > 0) {
      Serial.print(F("[CMD] ")); Serial.println(cmd);
      handleCommand(cmd);
    }
  }
}
