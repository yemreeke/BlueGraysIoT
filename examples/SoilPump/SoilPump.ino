/*
 * ╔══════════════════════════════════════════════════════════════╗
 * ║  BlueGrays IoT · SoilPump                                    ║
 * ║  BlueGrays · bluegrays.com                                   ║
 * ║  Toprak kuruyunca pompayı çalıştır, telefondan izle.         ║
 * ║  Run the pump when the soil dries out, watch it on your phone║
 * ╚══════════════════════════════════════════════════════════════╝
 *
 * Bağlantı / Wiring
 *   Nem sensörü AO  → ESP32 GPIO 34  ·  Pico W GP26 (ADC0)
 *   Nem sensörü VCC → 3V3           Nem sensörü GND → GND
 *   Röle IN         → ESP32 GPIO 26  ·  Pico W GP15
 *   Röle VCC → 5V (VIN / VBUS)      Röle GND → GND
 *   Pompa (+) → röle NO, pompa (−) → GND; pompayı kendi 5–6 V kaynağından besle
 *   Pump (+) → relay NO, pump (−) → GND; power the pump from its own 5–6 V supply
 *
 * Uygulama şablonu / App template: "Toprak nemi + pompa"
 *   toprak → yüzde nem, grafikli / moisture percent with chart
 *   pompa  → anahtar / switch
 *   esik   → sulama eşiği, 0–100 kaydırıcı / watering threshold slider
 */

#include <BlueGraysIoT.h>

const char *DEVICE_KEY = "bgd_PASTE_YOUR_DEVICE_KEY";
const char *WIFI_NAME = "YOUR_WIFI_NAME";
const char *WIFI_PASSWORD = "YOUR_WIFI_PASSWORD";

#if defined(ARDUINO_ARCH_ESP32)
const int RELAY_PIN = 26;
const int SOIL_PIN = 34;
const int SOIL_DRY = 3200;  // kuru toprakta okunan değer / reading in dry soil
const int SOIL_WET = 1300;  // ıslak toprakta okunan değer / reading in wet soil
#elif defined(ARDUINO_ARCH_ESP8266)  // NodeMCU / Wemos D1 mini: GPIO numarası, kartta yazan D adı yorumda / GPIO number, the D label printed on the board in the comment
const int RELAY_PIN = 5;  // D1
const int SOIL_PIN = A0;  // ESP8266'da tek analog giriş / the only analog input on the ESP8266
const int SOIL_DRY = 850;  // 10 bit ADC (0-1023): kuru toprakta okunan değer / 10-bit ADC (0-1023): reading in dry soil
const int SOIL_WET = 400;  // ıslak toprakta okunan değer / reading in wet soil
#else
const int RELAY_PIN = 15;
const int SOIL_PIN = 26;
const int SOIL_DRY = 3000;
const int SOIL_WET = 1200;
#endif
// Çoğu röle modülü LOW ile çeker / Most relay modules switch on LOW
const bool RELAY_ACTIVE_LOW = true;

BlueGraysIoT bg(DEVICE_KEY);

int threshold = 30;  // yüzde / percent
bool pump = false;
unsigned long lastReadMs = 0;

void setRelay(bool on) {
  digitalWrite(RELAY_PIN, (on != RELAY_ACTIVE_LOW) ? HIGH : LOW);
}

void setup() {
  Serial.begin(115200);
  pinMode(RELAY_PIN, OUTPUT);
  setRelay(false);
#if !defined(ARDUINO_ARCH_ESP8266)
  analogReadResolution(12);  // ESP8266'da yok, ADC hep 10 bit / not on the ESP8266, its ADC is always 10-bit
#endif

  bg.setDebug(Serial);
  bg.setLanguage(BG_LANG_TR);

  bg.onSwitch("pompa", [](bool on) { pump = on; setRelay(on); });
  bg.onNumber("esik", [](float v) { threshold = (int)v; });
  bg.setDeadband("toprak", 1.0);  // %1'den küçük oynamalar gönderilmez / changes under 1 % are not sent

  bg.begin(WIFI_NAME, WIFI_PASSWORD);
}

void loop() {
  bg.loop();  // burada uzun delay() kullanma / no long delay() here

  if (millis() - lastReadMs >= 2000) {
    lastReadMs = millis();
    int pct = constrain(map(analogRead(SOIL_PIN), SOIL_DRY, SOIL_WET, 0, 100), 0, 100);
    bg.send("toprak", pct);

    // Eşiğin altına inince pompayı aç, 10 puan üstüne çıkınca kapat.
    // Turn the pump on below the threshold, off 10 points above it.
    if (pct < threshold && !pump) { pump = true; setRelay(true); bg.send("pompa", true); }
    if (pct > threshold + 10 && pump) { pump = false; setRelay(false); bg.send("pompa", false); }
  }
}
