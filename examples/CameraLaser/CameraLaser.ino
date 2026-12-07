/*
 * ╔══════════════════════════════════════════════════════════════╗
 * ║  BlueGrays IoT · CameraLaser                                 ║
 * ║  BlueGrays · bluegrays.com                                   ║
 * ║  Lazer ışını kesilince fotoğraf çek, bildirim gönder.        ║
 * ║  Take a photo and notify when the laser beam is broken.      ║
 * ╚══════════════════════════════════════════════════════════════╝
 *
 * Kart / Board: AI Thinker ESP32-CAM, 5V 2A besleme / 5V 2A supply
 * Bağlantı / Wiring
 *   Lazer modülü / laser module KY-008: S → 5V, - → GND (sürekli yanar / always on)
 *   LDR modülü / LDR module: VCC → 3.3V, GND → GND, DO → GPIO 13
 * Lazeri LDR'ye tut, modülün vidasını LED tam sönene kadar çevir.
 * Aim the laser at the LDR, turn the module's screw until its LED just changes.
 * ESP32-CAM'de Wi-Fi açıkken analog pin yok; bu yüzden DO (dijital) kullanılır.
 * On the ESP32-CAM there is no analog pin while Wi-Fi is on, so DO (digital) is used.
 *
 * Uygulama şablonu / App template: "Lazerli tuzak"
 */

#include <BlueGraysIoT.h>
#include <BlueGraysCamera.h>

const char *DEVICE_KEY = "bgd_PASTE_YOUR_DEVICE_KEY";
const char *WIFI_NAME = "YOUR_WIFI_NAME";
const char *WIFI_PASSWORD = "YOUR_WIFI_PASSWORD";

const int LDR_PIN = 13;
// Çoğu LDR modülünde DO karanlıkta HIGH olur; seninki tersse LOW yaz.
// On most LDR modules DO goes HIGH in the dark; if yours is the other way, write LOW.
const int BEAM_BROKEN_LEVEL = HIGH;
const unsigned long EVENT_GAP_MS = 15000;
const unsigned long FLASH_MAX_MS = 120000;

BlueGraysIoT bg(DEVICE_KEY);
BlueGraysCamera cam;

bool alarmOn = true;
bool lastRaw = false;
bool broken = false;
bool snapRequested = false;
unsigned long changedAtMs = 0;
unsigned long lastEventMs = 0;
unsigned long flashOnAtMs = 0;

void setup() {
  Serial.begin(115200);
  pinMode(LDR_PIN, INPUT);
  if (!cam.begin(FRAMESIZE_SVGA, 12)) Serial.println("Kamera başlatılamadı / Camera failed to start");

  bg.setDebug(Serial);
  bg.setLanguage(BG_LANG_TR);
  bg.onSwitch("alarm", [](bool on) { alarmOn = on; });
  bg.onSwitch("flas", [](bool on) {
    cam.setFlash(on);
    flashOnAtMs = millis();
  });
  bg.onSwitch("cek", [](bool on) {
    if (on) snapRequested = true;
  });
  bg.begin(WIFI_NAME, WIFI_PASSWORD);
}

void loop() {
  bg.loop();

  // 30 ms aynı kalırsa geçerli say (titreşim süzgeci) / Count it after 30 ms of the same level (debounce)
  bool raw = digitalRead(LDR_PIN) == BEAM_BROKEN_LEVEL;
  if (raw != lastRaw) {
    lastRaw = raw;
    changedAtMs = millis();
  }
  if (millis() - changedAtMs > 30 && raw != broken) {
    broken = raw;
    bg.send("isin", broken ? "kesildi" : "tamam");
    bool gapOk = lastEventMs == 0 || millis() - lastEventMs >= EVENT_GAP_MS;
    if (broken && alarmOn && gapOk) {
      lastEventMs = millis();
      cam.snap(bg, "laser");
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
