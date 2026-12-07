/*
 * ╔══════════════════════════════════════════════════════════════╗
 * ║  BlueGrays IoT · CameraDistance                              ║
 * ║  BlueGrays · bluegrays.com                                   ║
 * ║  Bir şey eşik mesafesine girince fotoğraf çek, bildir.       ║
 * ║  Take a photo and notify when something comes too close.     ║
 * ╚══════════════════════════════════════════════════════════════╝
 *
 * Kart / Board: AI Thinker ESP32-CAM, 5V 2A besleme / 5V 2A supply
 * Bağlantı / Wiring
 *   HC-SR04 VCC → 5V   GND → GND   TRIG → GPIO 14
 *   HC-SR04 ECHO → 1 kΩ → GPIO 13, GPIO 13 → 2 kΩ → GND
 *   ECHO 5 V verir; bölücü onu 3.3 V'a indirir, bölücüsüz bağlama.
 *   ECHO gives 5 V; the divider brings it to 3.3 V, do not skip it.
 *
 * Uygulama şablonu / App template: "Mesafe tuzağı"
 * Eşik uygulamadaki kaydırıcıyla değişir (5-200 cm).
 * The threshold is set with the slider in the app (5-200 cm).
 */

#include <BlueGraysIoT.h>
#include <BlueGraysCamera.h>

const char *DEVICE_KEY = "bgd_PASTE_YOUR_DEVICE_KEY";
const char *WIFI_NAME = "YOUR_WIFI_NAME";
const char *WIFI_PASSWORD = "YOUR_WIFI_PASSWORD";

const int TRIG_PIN = 14;
const int ECHO_PIN = 13;
const unsigned long EVENT_GAP_MS = 15000;
const unsigned long FLASH_MAX_MS = 120000;

BlueGraysIoT bg(DEVICE_KEY);
BlueGraysCamera cam;

float thresholdCm = 50;
bool alarmOn = true;
bool snapRequested = false;
int nearCount = 0;
unsigned long lastReadMs = 0;
unsigned long lastEventMs = 0;
unsigned long flashOnAtMs = 0;

// Mesafe (cm); yankı gelmezse -1 / Distance in cm; -1 when no echo comes back
float readCm() {
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);
  unsigned long us = pulseIn(ECHO_PIN, HIGH, 25000UL);  // 25 ms ≈ 4 m
  return us ? us / 58.0f : -1;
}

void setup() {
  Serial.begin(115200);
  pinMode(TRIG_PIN, OUTPUT);
  digitalWrite(TRIG_PIN, LOW);
  pinMode(ECHO_PIN, INPUT);
  if (!cam.begin(FRAMESIZE_SVGA, 12)) Serial.println("Kamera başlatılamadı / Camera failed to start");

  bg.setDebug(Serial);
  bg.setLanguage(BG_LANG_TR);
  bg.onSwitch("alarm", [](bool on) { alarmOn = on; });
  bg.onNumber("esik", [](float v) { thresholdCm = v; });
  bg.onSwitch("flas", [](bool on) {
    cam.setFlash(on);
    flashOnAtMs = millis();
  });
  bg.onSwitch("cek", [](bool on) {
    if (on) snapRequested = true;
  });
  bg.setDeadband("mesafe", 2.0);
  bg.begin(WIFI_NAME, WIFI_PASSWORD);
}

void loop() {
  bg.loop();

  if (millis() - lastReadMs >= 200) {
    lastReadMs = millis();
    float cm = readCm();
    if (cm > 0) {
      bg.send("mesafe", cm > 400 ? 400.0f : cm);
      // Üst üste 2 ölçüm eşiğin altındaysa bir kez tetikle / Fire once after 2 readings in a row below the threshold
      nearCount = cm < thresholdCm ? nearCount + 1 : 0;
      bool gapOk = lastEventMs == 0 || millis() - lastEventMs >= EVENT_GAP_MS;
      if (nearCount == 2 && alarmOn && gapOk) {
        lastEventMs = millis();
        cam.snap(bg, "distance");
      }
    }
  }

  if (snapRequested) {
    snapRequested = false;
    cam.snap(bg, "manual");
    bg.send("cek", false);
  }
  if (cam.flash() && millis() - flashOnAtMs > FLASH_MAX_MS) {
    cam.setFlash(false);
    bg.send("flas", false);
  }
}
