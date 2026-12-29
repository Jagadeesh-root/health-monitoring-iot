# Smart Health & Well-Being Monitoring System (ESP32S + Blynk)

Educational Class 7 Science Exhibition prototype based on [Smart_Health_Wellbeing_Project_Detailed_Guide.docx](./Smart_Health_Wellbeing_Project_Detailed_Guide.docx).

> **CRITICAL SAFETY NOTICE**
> - **Not a medical device.** Readings are for educational demonstration only—never use for diagnosis or treatment.
> - **Power OFF** the circuit before making or changing any wires.
> - **Never apply 5V** to ESP32 GPIO pins or the `3V3` pin. Confirm every breakout board supports **3.3V** and that I²C pull-ups are not tied to 5V.
> - **AD8232 ECG Safety:** Hobby AD8232 boards are **not** medically isolated. **Never** attach electrodes to a person while connected to a laptop, desktop, or mains charger. Use a **5V USB power bank (battery-only)** under adult supervision, or use an ECG signal simulator.

---

## Project Files

- [Smart_Health_Wellbeing_Project_Detailed_Guide.docx](./Smart_Health_Wellbeing_Project_Detailed_Guide.docx) — Original project guide
- [circuit_diagram.svg](./circuit_diagram.svg) — Full schematic diagram (single-side breadboard edge pinout)
- [sketch_dec26b/sketch_dec26b.ino](./sketch_dec26b/sketch_dec26b.ino) — Basic ESP32 serial test (verified)
- [blynk_test/blynk_test.ino](./blynk_test/blynk_test.ino) — Wi-Fi + Blynk dummy-data test for `V0`–`V6` (verified)
- [smart_health_monitor/smart_health_monitor.ino](./smart_health_monitor/smart_health_monitor.ino) — Integrated multi-sensor starter sketch

---

## 1. Hardware & Pin Mapping

Because a 38-pin ESP32S covers one side of a single 830-point breadboard, two pinouts are supported in [smart_health_monitor.ino](./smart_health_monitor/smart_health_monitor.ino) via `#define USE_SINGLE_SIDE_PINS`:

| Signal / Module | Single-Side Breadboard (`USE_SINGLE_SIDE_PINS 1`) | Guide Default (`USE_SINGLE_SIDE_PINS 0`) | Notes |
|---|---|---|---|
| **I²C SDA** (`MAX30102`, `TMP117`, `SH1106`) | `GPIO 26` | `GPIO 21` | Set via `Wire.begin(SDA, SCL)` |
| **I²C SCL** (`MAX30102`, `TMP117`, `SH1106`) | `GPIO 27` | `GPIO 22` | Addresses: `0x57`, `0x48`, `0x3C`/`0x3D` |
| **DHT22 DATA** | `GPIO 25` | `GPIO 4` | Check onboard pull-up & pin order |
| **AD8232 OUTPUT** | `GPIO 34` *(labeled `34`)* | `GPIO 34` | Input-only ADC1 (works with Wi-Fi) |
| **AD8232 LO+** | `GPIO 35` | `GPIO 32` | Input-only digital pin |
| **AD8232 LO−** | `GPIO 32` | `GPIO 33` | Digital input |
| **Active Buzzer SIG** | `GPIO 13` | `GPIO 25` | Check polarity/current; use BC548 if needed |
| **Red LED** (`470Ω` → `GND`) | `GPIO 12` | `GPIO 26` | **Important:** Keep `GPIO 12` LOW at boot (LED to GND only!) |
| **Green LED** (`470Ω` → `GND`) | `GPIO 14` | `GPIO 27` | Anode (`+`) via `470Ω` resistor, cathode (`−`) to `GND` |
| **Power & Ground** | `3V3` & `GND` | `3V3` & `GND` | Common ground across all modules |

> **Note on `GPIO 12`:** On ESP32, `GPIO 12` selects flash voltage at boot. Never attach pull-up sensors (I²C, DHT22) to `GPIO 12`; driving an LED (`GPIO 12 → 470Ω → LED → GND`) keeps it LOW safely at boot.
> **Note on `43`:** ESP32S does not have GPIO 43—the pin next to `35`/`32` is **`GPIO 34`**.

### 1.1 Circuit Diagram

![Single-Side Breadboard Circuit Diagram](./circuit_diagram.svg)

Open [circuit_diagram.svg](./circuit_diagram.svg) in any browser to zoom/print.

### 1.2 Step-by-Step Hardware Wiring (Single-Side Breadboard)

**Power OFF the ESP32 before connecting any wires.**

1. **Mount ESP32S & Power Rails:**
   - Seat the ESP32S on the edge of the 830-point breadboard so the usable pins (`3V3`, `GND`, `12, 14, 13, 27, 26, 25, 32, 35, 34`) plug into the breadboard tie-points and the opposite row overhangs the edge.
   - Jumper ESP32 **`3V3`** → breadboard **`+` (red) rail**, and ESP32 **`GND`** → breadboard **`−` (black/blue) rail**.
   - **Rule:** Only power modules rated for **3.3V** from the `+` rail; connect every module's `GND` to the `−` rail.
2. **Shared I²C Bus (`MAX30102`, `TMP117`, `1.3" SH1106 OLED`):**
   - Pick two unused breadboard rows as your shared `SDA` and `SCL` junction rows (or daisy-chain):
   - Connect ESP32 **`GPIO 26`** → `SDA` of **MAX30102**, **TMP117**, and **SH1106 OLED**.
   - Connect ESP32 **`GPIO 27`** → `SCL` of **MAX30102**, **TMP117**, and **SH1106 OLED**.
   - Connect `VIN`/`VCC` → `3.3V` (`+` rail) and `GND` → `−` rail *(verify OLED pin order `VCC`/`GND`/`SCL`/`SDA` on your module silkscreen—brands vary!)*.
3. **DHT22 / AM2302 (3-Pin Module):**
   - Check module labels (`+` / `OUT` / `−`): `VCC` → `3.3V` (`+` rail), `GND` → `−` rail, `DATA` → ESP32 **`GPIO 25`**.
   - Inspect the 3-pin board for an onboard pull-up resistor before adding an external one.
4. **AD8232 ECG Module:**
   - `3.3V` → `3.3V` (`+` rail), `GND` → `−` rail.
   - `OUTPUT` → ESP32 **`GPIO 34`**, `LO+` → ESP32 **`GPIO 35`**, `LO−` → ESP32 **`GPIO 32`**.
   - Do **not** add resistors to the AD8232 signal path. Use **battery power bank only** (never PC/mains) before attaching electrode pads to a person.
5. **Indicator LEDs (Red & Green):**
   - **Red LED:** ESP32 **`GPIO 12`** → **`470Ω ¼W`** resistor → LED **anode (`+`, long leg)** → LED **cathode (`−`, short leg)** → `GND` (`−` rail).
   - **Green LED:** ESP32 **`GPIO 14`** → **`470Ω ¼W`** resistor → LED **anode (`+`, long leg)** → LED **cathode (`−`, short leg)** → `GND` (`−` rail).
6. **Active Buzzer Module:**
   - `SIG` / `I/O` → ESP32 **`GPIO 13`**, `GND` → `−` rail.
   - Check the buzzer module's **voltage (`3.3V` vs `5V`), active polarity (`HIGH` vs `LOW`), and current draw** before connecting `VCC` (use an NPN transistor driver such as **BC548** if current exceeds GPIO limits).

---

## 2. Step-by-Step Software Setup (macOS)

### Step 1: Install Arduino IDE & ESP32 Core
1. Install **Arduino IDE** from https://www.arduino.cc/en/software/.
2. Open **Arduino IDE → Settings…** (`Cmd + ,`).
3. In **Additional Boards Manager URLs**, add:
   ```text
   https://espressif.github.io/arduino-esp32/package_esp32_index.json
   ```
4. Open **Tools → Board → Boards Manager**, search **`esp32`**, and install **esp32 by Espressif Systems**.
5. Select:
   - **Board:** `ESP32 Dev Module`
   - **Port:** `/dev/cu.usbserial-0001` *(your USB serial port)*

### Step 2: Install Required Libraries
Open **Library Manager** (left sidebar book icon) and install:
1. **Blynk** by Volodymyr Shymanskyy
2. **SparkFun MAX3010x Pulse and Proximity Sensor Library**
3. **Adafruit TMP117**
4. **Adafruit BusIO**
5. **Adafruit Unified Sensor**
6. **DHT sensor library** by Adafruit
7. **U8g2** by olikraus

### Step 3: Add SparkFun SpO₂ Algorithm Files
For the integrated sketch ([smart_health_monitor.ino](./smart_health_monitor/smart_health_monitor.ino)):
1. In Arduino IDE, open **File → Examples → SparkFun MAX3010x Pulse and Proximity Sensor Library → Example8_SPO2**.
2. Copy `spo2_algorithm.h` and `spo2_algorithm.cpp` from that example folder into `smart_health_monitor/`.

---

## 3. Blynk Cloud & Mobile Dashboard Setup

1. Sign in at https://blynk.cloud/.
2. Create template **`Smart Health Monitor`** (`ESP32`, `WiFi`).
3. Create Virtual Pin datastreams:
   - `V0` — Surface Temperature (`Double`)
   - `V1` — Heart Rate (`Integer`)
   - `V2` — SpO2 (`Integer`)
   - `V3` — Room Temperature (`Double`)
   - `V4` — Humidity (`Double`)
   - `V5` — ECG Status (`String`)
   - `V6` — System Status (`String`)
4. Create a device from the template and copy `BLYNK_TEMPLATE_ID`, `BLYNK_TEMPLATE_NAME`, and `BLYNK_AUTH_TOKEN`.
5. In the **Blynk IoT** Android app, add Gauge / Value Display / SuperChart widgets mapped to `V0`–`V6`.
6. Use a **2.4 GHz Wi-Fi** network (ESP32 does not support 5 GHz).

---

## 4. Component-by-Component Testing Order

Test each module individually before running the full integrated sketch. *(If using single-side wiring, set `Wire.begin(26, 27);` and `DHTPIN 25`.)*

### 4.1 ESP32 & Blynk Dummy-Data Test (Already Verified)
- Basic serial check: [sketch_dec26b.ino](./sketch_dec26b/sketch_dec26b.ino) (`115200` baud).
- IoT dummy-data test: [blynk_test.ino](./blynk_test/blynk_test.ino) streams simulated `V0`–`V6` values every 2s.

### 4.2 I²C Scanner
```cpp
#include <Wire.h>
#define SDA_PIN 26  // Change to 21 if using default pins
#define SCL_PIN 27  // Change to 22 if using default pins

void setup() {
  Serial.begin(115200);
  Wire.begin(SDA_PIN, SCL_PIN);
  Serial.println("Scanning I2C...");
  for (byte addr = 1; addr < 127; addr++) {
    Wire.beginTransmission(addr);
    if (Wire.endTransmission() == 0) {
      Serial.printf("Found: 0x%02X\n", addr);
    }
  }
}
void loop() {}
```
Expected: `0x57` (MAX30102), `0x48` (TMP117), `0x3C` or `0x3D` (SH1106 OLED).

### 4.3 TMP117 Test
```cpp
#include <Wire.h>
#include <Adafruit_TMP117.h>
#include <Adafruit_Sensor.h>

Adafruit_TMP117 tmp117;

void setup() {
  Serial.begin(115200);
  Wire.begin(26, 27); // Use (21, 22) for default wiring
  if (!tmp117.begin()) {
    Serial.println("TMP117 not found");
    while (1) delay(10);
  }
}

void loop() {
  sensors_event_t event;
  tmp117.getEvent(&event);
  Serial.printf("Surface Temp: %.2f C\n", event.temperature);
  delay(1000);
}
```

### 4.4 DHT22 Test
```cpp
#include "DHT.h"
#define DHTPIN 25   // Use 4 for default wiring
#define DHTTYPE DHT22
DHT dht(DHTPIN, DHTTYPE);

void setup() {
  Serial.begin(115200);
  dht.begin();
}

void loop() {
  float t = dht.readTemperature();
  float h = dht.readHumidity();
  if (isnan(t) || isnan(h)) {
    Serial.println("DHT22 read failed");
  } else {
    Serial.printf("Room: %.1f C  Humidity: %.1f %%\n", t, h);
  }
  delay(2000);
}
```

### 4.5 SH1106 OLED Test
```cpp
#include <Wire.h>
#include <U8g2lib.h>

U8G2_SH1106_128X64_NONAME_F_HW_I2C u8g2(U8G2_R0, U8X8_PIN_NONE);

void setup() {
  Wire.begin(26, 27); // Use (21, 22) for default wiring
  u8g2.begin();
  u8g2.clearBuffer();
  u8g2.setFont(u8g2_font_6x12_tf);
  u8g2.drawStr(10, 25, "HEALTH MONITOR");
  u8g2.drawStr(10, 45, "ESP32 Working!");
  u8g2.sendBuffer();
}
void loop() {}
```

### 4.6 AD8232 Bench Test (No Person Connected / Battery-Only)
```cpp
#define ECG_PIN 34
void setup() { Serial.begin(115200); }
void loop() {
  Serial.println(analogRead(ECG_PIN));
  delay(4);
}
```
View in **Tools → Serial Plotter** (`115200`).

---

## 5. Full Integrated Code

The complete integrated starter sketch is saved at [smart_health_monitor/smart_health_monitor.ino](./smart_health_monitor/smart_health_monitor.ino).

> **Note:** Keep your `BLYNK_AUTH_TOKEN` and Wi-Fi password private before sharing code publicly. Remember to copy `spo2_algorithm.h` and `spo2_algorithm.cpp` from SparkFun MAX3010x Example 8 into `smart_health_monitor/` before compiling, and validate each sensor on real hardware once assembled.

<details>
<summary>Click to view full <code>smart_health_monitor.ino</code> source</summary>

```cpp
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
  #define RED_LED_PIN    12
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

#define BUZZER_ACTIVE_HIGH       true
#define FORCE_DUMMY_MAX30102     1
#define SIMULATE_MISSING_SENSORS 0

char ssid[] = "realme GT 6";
char pass[] = "12345678";

MAX30105 particleSensor;
Adafruit_TMP117 tmp117;
DHT dht(DHT_PIN, DHT22);
U8G2_SH1106_128X64_NONAME_F_HW_I2C u8g2(U8G2_R0, U8X8_PIN_NONE);
BlynkTimer timer;

bool hasMAX30102 = false;
bool hasTMP117   = false;
bool hasOLED     = true;

#define MAX_BUFFER_LEN 100
uint32_t irBuffer[MAX_BUFFER_LEN];
uint32_t redBuffer[MAX_BUFFER_LEN];
int32_t  spo2Value      = 0;
int8_t   validSPO2      = 0;
int32_t  heartRate      = 0;
int8_t   validHeartRate = 0;
uint8_t  maxIdx         = 0;

double surfaceTemp = 0.0;
double roomTemp    = 0.0;
double humidity    = 0.0;
int    ecgRaw      = 0;
bool   ecgLeadsOff = true;
int    dummyHR     = 76;
int    dummySpO2   = 98;
bool   dhtHasReal  = false;

#define WAVE_W 64
uint8_t ecgWave[WAVE_W];
uint8_t wavePos = 0;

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

  if (now - lastEcgMs >= 4) {
    lastEcgMs = now;
    ecgLeadsOff = (digitalRead(ECG_LO_PLUS) == HIGH || digitalRead(ECG_LO_MINUS) == HIGH);
    ecgRaw = ecgLeadsOff ? 2048 : analogRead(ECG_OUT_PIN);
    uint8_t y = (uint8_t)map(constrain(ecgRaw, 0, 4095), 0, 4095, 63, 40);
    ecgWave[wavePos] = y;
    wavePos = (wavePos + 1) % WAVE_W;
  }

  if (hasTMP117 && (now - lastTempMs >= 1000)) {
    lastTempMs = now;
    sensors_event_t evt;
    tmp117.getEvent(&evt);
    surfaceTemp = evt.temperature;
  }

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

  if (now - lastOledMs >= 250) {
    lastOledMs = now;
    updateOLED();
  }
}
```

</details>

---

## 6. Troubleshooting

| Issue | Check |
|---|---|
| Upload fails (`Resource busy`) | Close **Serial Monitor** in Arduino IDE before uploading |
| Stuck on `Connecting...` | Hold **BOOT** button on ESP32S until flashing starts |
| Wi-Fi / Blynk offline | Confirm **2.4 GHz** hotspot/Wi-Fi, credentials, and Auth Token |
| I²C sensor missing | Power off; check `SDA=26`/`SCL=27` (or `21`/`22`), `3V3`, `GND`, and I²C scanner |
| ESP32 won't boot | Ensure **`GPIO 12`** is not pulled HIGH at reset (only LED + `470Ω` to `GND`) |
| DHT22 fails | Read ≥2s apart; check pull-up resistor and pin order (`+`/`OUT`/`−`) |
