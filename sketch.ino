
/*
  CDE2243 Internet of Things - Assignment (CLO2)
  Virtual IoT Architecture-Technology Verification Challenge
  Smart-Building Environmental Monitoring and Energy Awareness System - room node

  The same sketch runs on the ESP32 and on the Arduino Uno in Wokwi.
  The board is detected automatically; pins follow the lab master pin map.

  HOW TO USE
  1. Enter YOUR parameters in section 1 (from Table 1 of the assignment brief).
  2. Choose a test mode in section 2, start the simulation and record the results.
  3. Complete the three TODO blocks (A, B, C). Do not change the other code:
     the timing and printing code is fixed so that everyone's results are comparable.
*/

#include <DHT.h>

// ===================== 1. YOUR PARAMETERS =====================
const char* STUDENT_ID4 = "2062";
const float T_TH = 28.0;
const float HYST = 0.5;
const unsigned long T_INTERVAL_S = 10;

// ===================== 2. TEST MODE =====================
#define MODE_ADC      1
#define MODE_PERIODIC 2
#define MODE_EVENT    3

#ifndef MODE
#define MODE MODE_ADC
#endif

// ===================== 3. BOARD SETTINGS (do not change) =====================
#if defined(ESP32)
const char* BOARD = "ESP32";
const int PIN_POT = 35, PIN_DHT = 4, PIN_RED = 25, PIN_GREEN = 26;
const float VREF = 3.3;
const int ADC_MAX = 4095;
#else
const char* BOARD = "UNO";
const int PIN_POT = A1, PIN_DHT = 2, PIN_RED = 9, PIN_GREEN = 8;
const float VREF = 5.0;
const int ADC_MAX = 1023;
#endif

// Analogue sensor model used in this assignment: V = 0.5 + 0.01 * T
const float SENSOR_V0 = 0.5;
const float SENSOR_SLOPE = 0.01;

DHT dht(PIN_DHT, DHT22);

// ===================== TODO A: ADC conversion (Test A) =====================

float codeToVolts(int code) {
  // TODO A1: Convert ADC code to voltage
  return (code * VREF) / ADC_MAX;
}

float voltsToTemp(float v) {
  // TODO A2: Convert voltage to temperature
  return (v - SENSOR_V0) / SENSOR_SLOPE;
}

// ===================== TODO B: alarm with hysteresis (Test B2) =====================

bool updateAlarm(bool alarmOn, float t) {
  // TODO B1: Implement hysteresis alarm rule
  if (!alarmOn && t >= T_TH) {
    return true;
  }

  if (alarmOn && t < (T_TH - HYST)) {
    return false;
  }

  return alarmOn;
}

// ===================== TODO C: JSON payload (Test C) =====================

void buildPayload(char* out, size_t n, float t, float h) {
  char tbuf[10], hbuf[10];

  dtostrf(t, 1, 1, tbuf);
  dtostrf(h, 1, 1, hbuf);

  // TODO C1: Build JSON payload
  snprintf(out, n,
           "{\"id\":\"s%s\",\"t\":%s,\"h\":%s,\"p\":%lu}",
           STUDENT_ID4, tbuf, hbuf, T_INTERVAL_S);
}

// ===================== fixed code below (do not change) =====================

void printTime() {
  unsigned long ms = millis();
  Serial.print('[');
  Serial.print(ms / 1000);
  Serial.print('.');
  unsigned long frac = ms % 1000;
  if (frac < 100) Serial.print('0');
  if (frac < 10) Serial.print('0');
  Serial.print(frac);
  Serial.print(" s] ");
}

void setup() {
  Serial.begin(115200);
  pinMode(PIN_RED, OUTPUT);
  pinMode(PIN_GREEN, OUTPUT);
  dht.begin();

  Serial.print("CDE2243 | s");
  Serial.print(STUDENT_ID4);
  Serial.print(" | ");
  Serial.print(BOARD);
  Serial.print(" | T_th=");
  Serial.print(T_TH, 1);
  Serial.print(" h=");
  Serial.print(HYST, 1);
  Serial.print(" T=");
  Serial.print(T_INTERVAL_S);
  Serial.print("s | MODE=");
  Serial.println(MODE == MODE_ADC ? "ADC" : (MODE == MODE_PERIODIC ? "PERIODIC" : "EVENT"));
}

unsigned long nextSendMs = 0;
unsigned long nextReadMs = 0;
unsigned long msgCount = 0;
bool alarmOn = false;

void loop() {
  unsigned long now = millis();

#if MODE == MODE_ADC

  if (now >= nextReadMs) {
    nextReadMs = now + 250;

    int code = analogRead(PIN_POT);
    float v = codeToVolts(code);
    float t = voltsToTemp(v);
    bool alarm = (t >= T_TH);

    digitalWrite(PIN_RED, alarm ? HIGH : LOW);

    printTime();
    Serial.print("code=");
    Serial.print(code);
    Serial.print(" V=");
    Serial.print(v, 3);
    Serial.print(" T=");
    Serial.print(t, 2);
    Serial.println(alarm ? " ALARM" : "");
  }

#elif MODE == MODE_PERIODIC

  if (now >= nextSendMs) {
    nextSendMs += T_INTERVAL_S * 1000UL;

    float t = dht.readTemperature();
    float h = dht.readHumidity();

    if (isnan(t) || isnan(h)) {
      t = -99.9;
      h = -99.9;
    }

    char payload[96];
    buildPayload(payload, sizeof(payload), t, h);

    msgCount++;

    digitalWrite(PIN_GREEN, HIGH);

    printTime();
    Serial.print("msg#");
    Serial.print(msgCount);
    Serial.print(' ');
    Serial.print(payload);
    Serial.print(" len=");
    Serial.println(strlen(payload));

    delay(50);
    digitalWrite(PIN_GREEN, LOW);
  }

#elif MODE == MODE_EVENT

  if (now >= nextReadMs) {
    nextReadMs = now + 2000;

    float t = dht.readTemperature();

    if (!isnan(t)) {
      bool newState = updateAlarm(alarmOn, t);

      if (newState != alarmOn) {
        alarmOn = newState;
        msgCount++;

        digitalWrite(PIN_RED, alarmOn ? HIGH : LOW);

        printTime();
        Serial.print("EVENT#");
        Serial.print(msgCount);
        Serial.print(alarmOn ? " ALARM ON  t=" : " ALARM OFF t=");
        Serial.println(t, 1);
      }
    }
  }

#endif
}
