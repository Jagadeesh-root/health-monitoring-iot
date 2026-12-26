#define BLYNK_TEMPLATE_ID   "TMPL35nDfziyM"
#define BLYNK_TEMPLATE_NAME "Smart Health Monitor"
#define BLYNK_AUTH_TOKEN    "NmHP1mLlI4TdLcfmR0ALfWHFsr5RW1mW"

#include <WiFi.h>
#include <BlynkSimpleEsp32.h>
#include <math.h>

char ssid[] = "realme GT 6";
char pass[] = "12345678";

BlynkTimer timer;
float phase = 0.0;

void sendDummyData() {
  phase += 0.4;
  if (phase > 6.28318) phase -= 6.28318;

  double surfaceTemp = 36.4 + 0.5 * sin(phase);
  int heartRate      = 76 + (int)round(6.0 * sin(phase));
  int spo2           = 98 + (int)round(1.0 * cos(phase));
  double roomTemp    = 25.5 + 0.8 * sin(phase * 0.5);
  double humidity    = 53.0 + 3.0 * cos(phase * 0.5);

  Blynk.virtualWrite(V0, surfaceTemp);
  Blynk.virtualWrite(V1, heartRate);
  Blynk.virtualWrite(V2, spo2);
  Blynk.virtualWrite(V3, roomTemp);
  Blynk.virtualWrite(V4, humidity);
  Blynk.virtualWrite(V5, "Simulated Normal");
  Blynk.virtualWrite(V6, "IoT Demo Running");

  Serial.printf("V0=%.1fC V1=%dBPM V2=%d%% V3=%.1fC V4=%.1f%%\n",
                surfaceTemp, heartRate, spo2, roomTemp, humidity);
}

void setup() {
  Serial.begin(115200);
  Blynk.begin(BLYNK_AUTH_TOKEN, ssid, pass);
  timer.setInterval(2000L, sendDummyData);
}

void loop() {
  Blynk.run();
  timer.run();
}
