/*
 * ╔══════════════════════════════════════════════════════════════╗
 * ║  BlueGrays IoT · RgbStrip                                    ║
 * ║  BlueGrays · bluegrays.com                                   ║
 * ║  WS2812B şeridin rengini ve efektini telefondan seç.         ║
 * ║  Pick the color and effect of a WS2812B strip from your phone║
 * ╚══════════════════════════════════════════════════════════════╝
 *
 * Bağlantı / Wiring
 *   Şerit DIN → ESP32 GPIO 13  ·  Pico W GP2
 *   Şerit 5V  → 5V (VIN / VBUS)    Şerit GND → GND
 *
 * Tam parlaklıkta 30 LED için şeridi ayrı bir 5 V 2 A adaptörden besle, GND'leri birleştir.
 * For 30 LEDs at full brightness power the strip from a separate 5 V 2 A supply and join the grounds.
 *
 * Kütüphane Yöneticisi / Library Manager: "Adafruit NeoPixel"
 * Uygulama şablonu / App template: "RGB LED şerit"
 *   acik      → anahtar / switch
 *   renk      → renk / color
 *   parlaklik → 0–100 kaydırıcı / slider
 *   efekt     → sabit, gokkusagi, nefes, yanip_sonme, renk_dongusu
 */

#include <BlueGraysIoT.h>
#include <Adafruit_NeoPixel.h>

const char *DEVICE_KEY = "bgd_PASTE_YOUR_DEVICE_KEY";
const char *WIFI_NAME = "YOUR_WIFI_NAME";
const char *WIFI_PASSWORD = "YOUR_WIFI_PASSWORD";

#if defined(ARDUINO_ARCH_ESP32)
const int STRIP_PIN = 13;
#elif defined(ARDUINO_ARCH_ESP8266)  // NodeMCU / Wemos D1 mini: GPIO numarası, kartta yazan D adı yorumda / GPIO number, the D label printed on the board in the comment
const int STRIP_PIN = 14;  // D5
#else
const int STRIP_PIN = 2;
#endif
const int LED_COUNT = 30;  // şeridindeki LED sayısı / number of LEDs on your strip

BlueGraysIoT bg(DEVICE_KEY);
Adafruit_NeoPixel strip(LED_COUNT, STRIP_PIN, NEO_GRB + NEO_KHZ800);

bool isOn = false;
uint8_t cr = 255, cg = 255, cb = 255;
int brightness = 70;      // yüzde / percent
String effect = "sabit";

// Tek renk: gamma düzeltmesiyle renk LED'de ekrandakine yakın görünür.
// Solid color: gamma correction makes the LEDs look like the color on screen.
void paint() {
  strip.setBrightness(isOn ? map(brightness, 0, 100, 0, 255) : 0);
  uint32_t c = strip.gamma32(strip.Color(cr, cg, cb));
  for (int i = 0; i < LED_COUNT; i++) strip.setPixelColor(i, c);
  strip.show();
}

void setup() {
  Serial.begin(115200);
  strip.begin();
  paint();

  bg.setDebug(Serial);
  bg.setLanguage(BG_LANG_TR);

  bg.onSwitch("acik", [](bool on) { isOn = on; paint(); });
  bg.onColor("renk", [](uint8_t r, uint8_t g, uint8_t b) { cr = r; cg = g; cb = b; paint(); });
  bg.onNumber("parlaklik", [](float v) { brightness = (int)v; paint(); });
  bg.onChoice("efekt", [](const char *e) { effect = e; paint(); });

  bg.begin(WIFI_NAME, WIFI_PASSWORD);
}

void loop() {
  bg.loop();  // burada uzun delay() kullanma / no long delay() here

  if (isOn && effect == "gokkusagi") {  // her LED farklı renk, akar / every LED a different hue, flowing
    static uint16_t hue = 0;
    hue += 64;
    for (int i = 0; i < LED_COUNT; i++) strip.setPixelColor(i, strip.gamma32(strip.ColorHSV(hue + i * 2000)));
    strip.show();
    delay(5);
  } else if (isOn && effect == "nefes") {  // yavaşça sönüp yanar / slowly fades out and in
    float wave = (sin(millis() / 600.0) + 1.0) / 2.0;
    float k = 0.15 + 0.85 * wave;
    uint32_t c = strip.gamma32(strip.Color(cr * k, cg * k, cb * k));
    for (int i = 0; i < LED_COUNT; i++) strip.setPixelColor(i, c);
    strip.show();
    delay(10);
  } else if (isOn && effect == "yanip_sonme") {  // yarım saniyede bir yanıp söner / blinks every half second
    bool lit = (millis() / 500) % 2;
    uint32_t c = lit ? strip.gamma32(strip.Color(cr, cg, cb)) : 0;
    for (int i = 0; i < LED_COUNT; i++) strip.setPixelColor(i, c);
    strip.show();
    delay(10);
  } else if (isOn && effect == "renk_dongusu") {  // tüm şerit aynı renk, yumuşak ton geçişi / one color, smooth hue shift
    static uint16_t hue = 0;
    hue += 16;  // hız: 16 → tam tur ~40 sn / speed: 16 → full cycle in about 40 s
    uint32_t c = strip.gamma32(strip.ColorHSV(hue));
    for (int i = 0; i < LED_COUNT; i++) strip.setPixelColor(i, c);
    strip.show();
    delay(10);
  }
}
