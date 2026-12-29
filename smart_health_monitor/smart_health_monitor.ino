/*
 * Smart Health & Well-Being Monitoring System (Starter Integrated Build)
 * Educational Class 7 prototype — NOT a medical diagnostic device.
 *
 * Before compiling:
 * 1. Install libraries via Arduino Library Manager:
 *    - Blynk (Volodymyr Shymanskyy)
 *    - SparkFun MAX3010x Pulse and Proximity Sensor Library
 *    - Adafruit TMP117, Adafruit BusIO, Adafruit Unified Sensor
 *    - DHT sensor library (Adafruit)
 *    - U8g2 (olikraus)
 * 2. Copy spo2_algorithm.h and spo2_algorithm.cpp from:
 *    SparkFun MAX3010x -> Examples -> Example8_SPO2 into this sketch folder.
 */

#define BLYNK_TEMPLATE_ID   "TMPL35nDfziyM"
#define BLYNK_TEMPLATE_NAME "Smart Health Monitor"
#define BLYNK_AUTH_TOKEN    "NmHP1mLlI4TdLcfmR0ALfWHFsr5RW1mW"

#include <WiFi.h>
#include <BlynkSimpleEsp32.h>
#include <Wire.h>
#include <MAX30105.h>
#include "spo2_algorithm.h"
#include <Adafruit_TMP117.h>
#include <Adafruit_Sensor.h>
#include <DHT.h>
#include <U8g2lib.h>

// Set to 1 for single-side breadboard wiring (G12,14,13,27,26,25,32,35,34)
// Set to 0 for guide default wiring (21,22,4,34,32,33,25,26,27)
#define USE_SINGLE_SIDE_PINS 1

#if USE_SINGLE_SIDE_PINS
  #define I2C_SDA_PIN    26
  #define I2C_SCL_PIN    27
  #define DHT_PIN        25
  #define ECG_OUT_PIN    34
  #define ECG_LO_PLUS    35
  #define ECG_LO_MINUS   32
  #define BUZZER_PIN     13
  #define GREEN_LED_PIN  14
  #define RED_LED_PIN    12  // Only connect LED+470R to GND (must stay LOW at boot)
#else
  #define I2C_SDA_PIN    21
  #define I2C_SCL_PIN    22
  #define DHT_PIN         4
  #define ECG_OUT_PIN    34
  #define ECG_LO_PLUS    32
  #define ECG_LO_MINUS   33
  #define BUZZER_PIN     25
  #define RED_LED_PIN    26
  #define GREEN_LED_PIN  27
#endif

// Match your active buzzer module polarity (true = HIGH turns buzzer ON)
#define BUZZER_ACTIVE_HIGH true

// Simulation / fallback options:
// FORCE_DUMMY_MAX30102 = 1 -> ignore broken MAX30102 & send dummy+random HR/SpO2
// SIMULATE_MISSING_SENSORS = 1 -> auto-send dummy+random values for any sensor not responding
#define FORCE_DUMMY_MAX30102     1
#define SIMULATE_MISSING_SENSORS 0

// Wi-Fi credentials (2.4 GHz required for ESP32)
char ssid[] = "realme GT 6";
char pass[] = "12345678";

// Sensor objects
MAX30105 particleSensor;
Adafruit_TMP117 tmp117;
DHT dht(DHT_PIN, DHT22);
U8G2_SH1106_128X64_NONAME_F_HW_I2C u8g2(U8G2_R0, U8X8_PIN_NONE);
BlynkTimer timer;

// Availability flags (allow running even if some sensors are not attached yet)
bool hasMAX30102 = false;
bool hasTMP117   = false;
bool hasOLED     = true;

// MAX30102 SpO2 algorithm buffers (100 samples @ 25 Hz effective)
#define MAX_BUFFER_LEN 100
uint32_t irBuffer[MAX_BUFFER_LEN];
uint32_t redBuffer[MAX_BUFFER_LEN];
int32_t  spo2Value      = 0;
int8_t   validSPO2      = 0;
int32_t  heartRate      = 0;
int8_t   validHeartRate = 0;
uint8_t  maxIdx         = 0;

// Sensor readings
double surfaceTemp = 0.0;
double roomTemp    = 0.0;
double humidity    = 0.0;
int    ecgRaw      = 0;
bool   ecgLeadsOff = true;
int    dummyHR     = 76;
int    dummySpO2   = 98;
bool   dhtHasReal  = false;

// OLED mini-waveform buffer (64 pixels wide on bottom half)
#define WAVE_W 64
uint8_t ecgWave[WAVE_W];
uint8_t wavePos = 0;

// Timing trackers (non-blocking)
unsigned long lastTempMs = 0;
unsigned long lastDhtMs  = 0;
unsigned long lastEcgMs  = 0;
unsigned long lastOledMs = 0;
bool prevAlertState = false;

void setBuzzer(bool on) {
  digitalWrite(BUZZER_PIN, (on == BUZZER_ACTIVE_HIGH) ? HIGH : LOW);
}

void updateAlerts(bool alertActive) {
  if (alertActive == prevAlertState) return;
  prevAlertState = alertActive;
  digitalWrite(RED_LED_PIN,   alertActive ? HIGH : LOW);
  digitalWrite(GREEN_LED_PIN, alertActive ? LOW  : HIGH);
  setBuzzer(alertActive);
}

void serviceMAX30102() {
  if (FORCE_DUMMY_MAX30102 || !hasMAX30102) return;
  particleSensor.check();
  while (particleSensor.available()) {
    redBuffer[maxIdx] = particleSensor.getRed();
    irBuffer[maxIdx]  = particleSensor.getIR();
    particleSensor.nextSample();
    maxIdx++;

    if (maxIdx >= MAX_BUFFER_LEN) {
      maxim_heart_rate_and_oxygen_saturation(
        irBuffer, MAX_BUFFER_LEN, redBuffer,
        &spo2Value, &validSPO2, &heartRate, &validHeartRate
      );
      // Shift last 75 samples to front so next 25 samples trigger an update
      for (int i = 25; i < MAX_BUFFER_LEN; i++) {
        redBuffer[i - 25] = redBuffer[i];
        irBuffer[i - 25]  = irBuffer[i];
      }
      maxIdx = 75;
    }
  }
}

void getEffectiveVitals(int &hrOut, int &spo2Out) {
  if (!FORCE_DUMMY_MAX30102 && hasMAX30102 && validHeartRate && heartRate >= 35 && heartRate <= 200) {
    hrOut = (int)heartRate;
  } else if (FORCE_DUMMY_MAX30102 || SIMULATE_MISSING_SENSORS) {
    dummyHR = constrain(dummyHR + (int)random(-2, 3), 70, 86);
    hrOut = dummyHR;
  } else {
    hrOut = 0;
  }

  if (!FORCE_DUMMY_MAX30102 && hasMAX30102 && validSPO2 && spo2Value >= 70 && spo2Value <= 100) {
    spo2Out = (int)spo2Value;
  } else if (FORCE_DUMMY_MAX30102 || SIMULATE_MISSING_SENSORS) {
    dummySpO2 = constrain(dummySpO2 + (int)random(-1, 2), 96, 99);
    spo2Out = dummySpO2;
  } else {
    spo2Out = 0;
  }
}

void sendBlynkUpdates() {
  int hrOut = 0;
  int spo2Out = 0;
  getEffectiveVitals(hrOut, spo2Out);

  if (!hasTMP117 && SIMULATE_MISSING_SENSORS) {
    surfaceTemp = constrain(surfaceTemp + random(-2, 3) * 0.1, 36.1, 37.0);
  }
  if (!dhtHasReal && SIMULATE_MISSING_SENSORS) {
    roomTemp = constrain(roomTemp + random(-2, 3) * 0.1, 24.5, 26.5);
    humidity = constrain(humidity + random(-3, 4) * 0.2, 50.0, 56.0);
  }

  String ecgStatus = ecgLeadsOff ? "Leads Off" : "Signal Active";

  // Demonstration alert threshold (software demo only)
  bool alert = (hrOut > 120) || (spo2Out > 0 && spo2Out < 92) || (surfaceTemp > 38.5);
  updateAlerts(alert);

  String sysStatus = alert ? "ALERT (Demo)"
                   : ((FORCE_DUMMY_MAX30102 || !hasMAX30102) ? "Normal (Sim HR)" : "Normal");

  Blynk.virtualWrite(V0, surfaceTemp);
  Blynk.virtualWrite(V1, hrOut);
  Blynk.virtualWrite(V2, spo2Out);
  Blynk.virtualWrite(V3, roomTemp);
  Blynk.virtualWrite(V4, humidity);
  Blynk.virtualWrite(V5, ecgStatus);
  Blynk.virtualWrite(V6, sysStatus);
}

void updateOLED() {
  if (!hasOLED) return;
  u8g2.clearBuffer();
  u8g2.setFont(u8g2_font_6x10_tf);

  int displayHR = (!FORCE_DUMMY_MAX30102 && hasMAX30102 && validHeartRate) ? (int)heartRate : dummyHR;
  int displaySpO2 = (!FORCE_DUMMY_MAX30102 && hasMAX30102 && validSPO2) ? (int)spo2Value : dummySpO2;

  char line[28];
  snprintf(line, sizeof(line), "HR:%3d  SpO2:%3d%%", displayHR, displaySpO2);
  u8g2.drawStr(0, 10, line);

  snprintf(line, sizeof(line), "Surf:%.1fC Rm:%.1fC", surfaceTemp, roomTemp);
  u8g2.drawStr(0, 22, line);

  snprintf(line, sizeof(line), "Hum:%.0f%% %s", humidity, ecgLeadsOff ? "ECG:OFF" : "ECG:ON");
  u8g2.drawStr(0, 34, line);

  // Draw mini ECG waveform on bottom region (y=40..63, x=64..127)
  u8g2.drawStr(0, 54, prevAlertState ? "ALERT!" : "OK");
  for (int i = 1; i < WAVE_W; i++) {
    int idx0 = (wavePos + i - 1) % WAVE_W;
    int idx1 = (wavePos + i) % WAVE_W;
    u8g2.drawLine(63 + i - 1, ecgWave[idx0], 63 + i, ecgWave[idx1]);
  }
  u8g2.sendBuffer();
}

void setup() {
  Serial.begin(115200);

  pinMode(RED_LED_PIN,   OUTPUT);
  pinMode(GREEN_LED_PIN, OUTPUT);
  pinMode(BUZZER_PIN,    OUTPUT);
  pinMode(ECG_LO_PLUS,   INPUT);
  pinMode(ECG_LO_MINUS,  INPUT);

  digitalWrite(RED_LED_PIN, LOW);
  digitalWrite(GREEN_LED_PIN, HIGH);
  setBuzzer(false);

  randomSeed(analogRead(ECG_OUT_PIN) + micros());

  Wire.begin(I2C_SDA_PIN, I2C_SCL_PIN);

  u8g2.begin();
  u8g2.clearBuffer();
  u8g2.setFont(u8g2_font_6x10_tf);
  u8g2.drawStr(8, 28, "Smart Health Init...");
  u8g2.sendBuffer();

  hasTMP117 = tmp117.begin();
  Serial.println(hasTMP117 ? "TMP117 OK" : "TMP117 not found");

  dht.begin();

#if !FORCE_DUMMY_MAX30102
  if (particleSensor.begin(Wire, I2C_SPEED_FAST)) {
    particleSensor.setup(60, 4, 2, 100, 411, 4096);
    hasMAX30102 = true;
    Serial.println("MAX30102 OK");
  } else {
    Serial.println("MAX30102 not found (using dummy HR/SpO2)");
  }
#else
  Serial.println("MAX30102 bypassed (FORCE_DUMMY_MAX30102 = 1)");
#endif

  for (int i = 0; i < WAVE_W; i++) ecgWave[i] = 52;

  Blynk.begin(BLYNK_AUTH_TOKEN, ssid, pass);
  timer.setInterval(2000L, sendBlynkUpdates);
}

void loop() {
  Blynk.run();
  timer.run();
  serviceMAX30102();

  unsigned long now = millis();

  // Sample AD8232 at ~250 Hz (every 4 ms)
  if (now - lastEcgMs >= 4) {
    lastEcgMs = now;
    ecgLeadsOff = (digitalRead(ECG_LO_PLUS) == HIGH || digitalRead(ECG_LO_MINUS) == HIGH);
    ecgRaw = ecgLeadsOff ? 2048 : analogRead(ECG_OUT_PIN);
    uint8_t y = (uint8_t)map(constrain(ecgRaw, 0, 4095), 0, 4095, 63, 40);
    ecgWave[wavePos] = y;
    wavePos = (wavePos + 1) % WAVE_W;
  }

  // Read TMP117 every 1000 ms
  if (hasTMP117 && (now - lastTempMs >= 1000)) {
    lastTempMs = now;
    sensors_event_t evt;
    tmp117.getEvent(&evt);
    surfaceTemp = evt.temperature;
  }

  // Read DHT22 every 2000 ms
  if (now - lastDhtMs >= 2000) {
    lastDhtMs = now;
    float t = dht.readTemperature();
    float h = dht.readHumidity();
    if (!isnan(t) && !isnan(h)) {
      roomTemp = t;
      humidity = h;
      dhtHasReal = true;
    } else {
      dhtHasReal = false;
    }
  }

  // Refresh OLED every 250 ms
  if (now - lastOledMs >= 250) {
    lastOledMs = now;
    updateOLED();
  }
}
