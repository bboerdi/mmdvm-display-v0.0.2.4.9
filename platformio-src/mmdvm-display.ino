struct TrafficTaskRequest;
#ifndef MMDVM_BUILD_TAG
#define MMDVM_BUILD_TAG "CYD-SD-ISO-A-ORIGINAL"
#endif
struct AprsNearbyRecord;
struct AdsbAircraftRecord;
struct FrnClientInfo;

#ifndef MMDVM_DEFAULT_DESKTOP_ONLY
  #if defined(ARDUINO)
    #define MMDVM_DEFAULT_DESKTOP_ONLY 0
  #else
    #define MMDVM_DEFAULT_DESKTOP_ONLY 1
  #endif
#endif

#if MMDVM_DEFAULT_DESKTOP_ONLY && !defined(USE_DESKTOP)
  #define USE_DESKTOP
#endif

#ifdef USE_DESKTOP
  #define MMDVM_ENABLE_AUTOBAHN_TRAFFIC 1
#else
  #define MMDVM_ENABLE_AUTOBAHN_TRAFFIC 0
#endif

#include <ctype.h>
#include <string.h>
#include <new>
#include <memory>
#include <utility>

#ifndef USE_DESKTOP
  #ifndef ARDUINOJSON_ENABLE_STD_STRING
    #define ARDUINOJSON_ENABLE_STD_STRING 0
  #endif
  #ifndef ARDUINOJSON_ENABLE_STD_STREAM
    #define ARDUINOJSON_ENABLE_STD_STREAM 0
  #endif
  #ifndef ARDUINOJSON_ENABLE_NAN
    #define ARDUINOJSON_ENABLE_NAN 0
  #endif
  #ifndef ARDUINOJSON_ENABLE_INFINITY
    #define ARDUINOJSON_ENABLE_INFINITY 0
  #endif
  #ifndef ARDUINOJSON_ENABLE_COMMENTS
    #define ARDUINOJSON_ENABLE_COMMENTS 0
  #endif
#endif
#ifdef USE_DESKTOP
  #include <zlib.h>
  #ifdef local
    #undef local
  #endif
#endif

#ifdef USE_DESKTOP
  #include "desktop.h"
#else
  #include <FS.h>
  #include <WiFi.h>
  #include <WiFiClientSecure.h>
  #include <HTTPClient.h>
  #include <ArduinoJson.h>
  #include <Print.h>
#endif

#define DISPLAY_VERSION "0.0.2.4.9"

#ifndef ENABLE_PISTAR_TOUCH_SSH
  #define ENABLE_PISTAR_TOUCH_SSH 1
#endif

#ifndef MMDVM_CYD_OTA_SQUEEZE
  #define MMDVM_CYD_OTA_SQUEEZE 1
#endif

#ifndef MMDVM_CYD_BUTTON_NAV
  #define MMDVM_CYD_BUTTON_NAV 0
#endif

#ifndef MMDVM_CYD_DEEP_SLEEP
  #define MMDVM_CYD_DEEP_SLEEP MMDVM_CYD_BUTTON_NAV
#endif

#ifndef MMDVM_CYD_NO_TOUCH
  #define MMDVM_CYD_NO_TOUCH 0
#endif

#ifndef FILE_MANAGER_ENABLE_ZIP
  #define FILE_MANAGER_ENABLE_ZIP 1
#endif

#define DISPLAY_BACKEND_2432S028R         0 /* ESP32-2432S028R, also known as CYD / Cheap Yellow Display */
#define DISPLAY_BACKEND_JC3248W535C       1 /* ESP32-S3 JC3248W535C */
#define DISPLAY_BACKEND_WS8048S043C       2 /* Waveshare ESP32-S3-Touch-LCD-4.3C / WS8048S043C */
#define DISPLAY_BACKEND_WS8048S070C       3 /* Waveshare ESP32-S3-Touch-LCD-7 */
#define DISPLAY_BACKEND_EC8048S070C       4 /* Elecrow CrowPanel 7.0 Advance */
#define DISPLAY_BACKEND_EC8048S070B       5 /* Elecrow CrowPanel 7.0 Basic */
#define DISPLAY_BACKEND_EC8048S070CT      6 /* EC8048S070CT / ESP32-S3-Touch-LCD-7 */
#define DISPLAY_BACKEND_WSTOUCHLCD28      7 /* Waveshare ESP32-S3-Touch-LCD-2.8 */
#define DISPLAY_BACKEND_CYD8048S070C      8 /* Sunton ESP32-8048S070C, GT911 */
#define DISPLAY_BACKEND_DESKTOP_SDL2      100 /* Desktop SDL2 demo, Windows/Linux */

#ifdef USE_DESKTOP
  #ifdef ENABLE_PISTAR_TOUCH_SSH
    #undef ENABLE_PISTAR_TOUCH_SSH
  #endif
  #define ENABLE_PISTAR_TOUCH_SSH 0
  #ifdef DISPLAY_BACKEND
    #undef DISPLAY_BACKEND
  #endif
  #define DISPLAY_BACKEND DISPLAY_BACKEND_DESKTOP_SDL2
#endif

#ifndef DISPLAY_BACKEND
  #if defined(ARDUINO_ESP32_2432S028R)
    #define DISPLAY_BACKEND DISPLAY_BACKEND_2432S028R
  #else
    #define DISPLAY_BACKEND DISPLAY_BACKEND_WSTOUCHLCD28
  #endif
#endif

#if MMDVM_CYD_BUTTON_NAV && (DISPLAY_BACKEND != DISPLAY_BACKEND_2432S028R)
  #error "MMDVM_CYD_BUTTON_NAV is only supported on the ESP32-2432S028R CYD."
#endif
#if MMDVM_CYD_DEEP_SLEEP && (DISPLAY_BACKEND != DISPLAY_BACKEND_2432S028R)
  #error "MMDVM_CYD_DEEP_SLEEP is only supported on the ESP32-2432S028R CYD."
#endif
#if MMDVM_CYD_NO_TOUCH && (DISPLAY_BACKEND != DISPLAY_BACKEND_2432S028R)
  #error "MMDVM_CYD_NO_TOUCH is only supported on the ESP32-2432S028R CYD."
#endif
#if MMDVM_CYD_NO_TOUCH && !MMDVM_CYD_BUTTON_NAV
  #error "MMDVM_CYD_NO_TOUCH requires MMDVM_CYD_BUTTON_NAV."
#endif

#if MMDVM_CYD_BUTTON_NAV || MMDVM_CYD_DEEP_SLEEP
  #include <esp_attr.h>
  #include <esp_rom_sys.h>
  #include <esp_sleep.h>
  #include <driver/gpio.h>
  #include <driver/rtc_io.h>
  #include <soc/gpio_struct.h>
#endif

#ifndef MMDVM_CYD_OTA_KEEP_SSH
  #define MMDVM_CYD_OTA_KEEP_SSH 1
#endif

#if MMDVM_CYD_OTA_SQUEEZE && (DISPLAY_BACKEND == DISPLAY_BACKEND_2432S028R)
  #undef FILE_MANAGER_ENABLE_ZIP
  #define FILE_MANAGER_ENABLE_ZIP 0

  #if !MMDVM_CYD_OTA_KEEP_SSH
    #undef ENABLE_PISTAR_TOUCH_SSH
    #define ENABLE_PISTAR_TOUCH_SSH 0
  #endif
#endif

#ifndef MMDVM_ESP32_DRAM_SAVER
  #if DISPLAY_BACKEND == DISPLAY_BACKEND_2432S028R
    #define MMDVM_ESP32_DRAM_SAVER 1
  #else
    #define MMDVM_ESP32_DRAM_SAVER 0
  #endif
#endif

#if ENABLE_PISTAR_TOUCH_SSH && !defined(USE_DESKTOP)
  #include "libssh_esp32.h"
  extern "C" {
    #include <libssh/libssh.h>
  }
#endif

#define DISPLAY_BACKEND_ESP32_S3_TOUCH_LCD_7 DISPLAY_BACKEND_WS8048S070C
#define DISPLAY_BACKEND_ESP32_S3_TOUCH_LCD_2_8 DISPLAY_BACKEND_WSTOUCHLCD28
#define DISPLAY_BACKEND_WS_TOUCHLCD28 DISPLAY_BACKEND_WSTOUCHLCD28
#define DISPLAY_BACKEND_ESP32_8048S070CT DISPLAY_BACKEND_EC8048S070CT
#define DISPLAY_BACKEND_ELECROW_CROWPANEL_ADVANCE_7 DISPLAY_BACKEND_EC8048S070C
#define DISPLAY_BACKEND_ELECROW_CROWPANEL_BASIC_7   DISPLAY_BACKEND_EC8048S070B
#define DISPLAY_BACKEND_IS_ELECROW_CROWPANEL_ADVANCE_7 (DISPLAY_BACKEND == DISPLAY_BACKEND_EC8048S070C)
#define DISPLAY_BACKEND_IS_ELECROW_CROWPANEL_BASIC_7   (DISPLAY_BACKEND == DISPLAY_BACKEND_EC8048S070B)
#define DISPLAY_BACKEND_IS_ELECROW_ESP32_DISPLAY_7 (DISPLAY_BACKEND_IS_ELECROW_CROWPANEL_ADVANCE_7 || DISPLAY_BACKEND_IS_ELECROW_CROWPANEL_BASIC_7)
#define DISPLAY_BACKEND_IS_EC8048S070CT (DISPLAY_BACKEND == DISPLAY_BACKEND_EC8048S070CT)
#define DISPLAY_BACKEND_IS_SUNTON (DISPLAY_BACKEND == DISPLAY_BACKEND_CYD8048S070C)
#define DISPLAY_BACKEND_IS_WS_RGB_800_480 (DISPLAY_BACKEND_IS_SUNTON || DISPLAY_BACKEND == DISPLAY_BACKEND_WS8048S043C || DISPLAY_BACKEND == DISPLAY_BACKEND_WS8048S070C || DISPLAY_BACKEND_IS_EC8048S070CT || DISPLAY_BACKEND_IS_ELECROW_ESP32_DISPLAY_7)
#define DISPLAY_BACKEND_IS_WS_TOUCH_LCD_2_8 (DISPLAY_BACKEND == DISPLAY_BACKEND_WSTOUCHLCD28)
#define DISPLAY_BACKEND_IS_DESKTOP (DISPLAY_BACKEND == DISPLAY_BACKEND_DESKTOP_SDL2)
#define DISPLAY_BACKEND_IS_GFX_COMPAT (DISPLAY_BACKEND == DISPLAY_BACKEND_JC3248W535C || DISPLAY_BACKEND_IS_WS_RGB_800_480 || DISPLAY_BACKEND_IS_WS_TOUCH_LCD_2_8 || DISPLAY_BACKEND_IS_DESKTOP)

#ifndef WS_RGB_LCD_INVERT_COLORS
  #if DISPLAY_BACKEND_IS_SUNTON
    #define WS_RGB_LCD_INVERT_COLORS 1
  #else
    #define WS_RGB_LCD_INVERT_COLORS 0
  #endif
#endif

#if DISPLAY_BACKEND == DISPLAY_BACKEND_2432S028R
  #define DISPLAY_NATIVE_WIDTH  240
  #define DISPLAY_NATIVE_HEIGHT 320

  #define DISPLAY_LOGICAL_WIDTH  DISPLAY_NATIVE_HEIGHT
  #define DISPLAY_LOGICAL_HEIGHT DISPLAY_NATIVE_WIDTH
  #define DISPLAY_ROTATION_NORMAL  1
  #define DISPLAY_ROTATION_FLIPPED 3

  #include <TFT_eSPI.h>
  #if !MMDVM_CYD_NO_TOUCH
    #include <XPT2046_Touchscreen.h>
  #endif

  #include "User_Setup.h"

  #if defined(ST7789_DRIVER)
    #define DISPLAY_CONTROLLER_NAME "ST7789"
  #elif defined(ILI9341_2_DRIVER)
    #define DISPLAY_CONTROLLER_NAME "ILI9341_2"
  #elif defined(ILI9341_DRIVER)
    #define DISPLAY_CONTROLLER_NAME "ILI9341"
  #else
    #define DISPLAY_CONTROLLER_NAME "TFT_eSPI"
  #endif
#elif DISPLAY_BACKEND == DISPLAY_BACKEND_JC3248W535C
  #include <Arduino_GFX_Library.h>
  #include <lvgl.h>
  #include <Wire.h>

  #define USER_SETUP_INFO "JC3248W535C"
  #define DISPLAY_CONTROLLER_NAME "AXS15231B"

  #define TFT_WIDTH  480
  #define TFT_HEIGHT 320

  #define DISPLAY_ROTATION_NORMAL  1
  #define DISPLAY_ROTATION_FLIPPED 3

  #define TFT_BL   1
  #define TFT_BACKLIGHT_ON HIGH

  #define TFT_MISO -1
  #define TFT_MOSI -1
  #define TFT_SCLK 47
  #define TFT_CS   45
  #define TFT_DC   -1
  #define TFT_RST  -1

  #define TOUCH_IRQ    3
  #define TOUCH_MOSI   4
  #define TOUCH_MISO  -1
  #define TOUCH_CLK    8L
  #define TOUCH_CS    -1

  #define SD_CS   10
  #define SD_MISO 13
  #define SD_MOSI 11
  #define SD_SCLK 12

  #define SPI_FREQUENCY       40000000
  #define SPI_READ_FREQUENCY  40000000
  #define SPI_TOUCH_FREQUENCY 400000

  #ifndef JC3248_ENABLE_LVGL
    #define JC3248_ENABLE_LVGL 0
  #endif

  static TwoWire lcdwikiTouchWire = TwoWire(1);
  static inline uint16_t color565(uint8_t r, uint8_t g, uint8_t b) {
    return ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3);
  }

  #ifndef TFT_BLACK
    #define TFT_BLACK     color565(0, 0, 0)
    #define TFT_WHITE     color565(255, 255, 255)
    #define TFT_RED       color565(255, 0, 0)
    #define TFT_GREEN     color565(0, 255, 0)
    #define TFT_BLUE      color565(0, 0, 255)
    #define TFT_YELLOW    color565(255, 255, 0)
    #define TFT_CYAN      color565(0, 255, 255)
    #define TFT_DARKGREY  color565(64, 64, 64)
    #define TFT_LIGHTGREY color565(192, 192, 192)
  #endif

  #ifndef TL_DATUM
    #define TL_DATUM 0
    #define TC_DATUM 1
    #define TR_DATUM 2
    #define ML_DATUM 3
    #define MC_DATUM 4
    #define MR_DATUM 5
  #endif

  struct TS_Point {
    int16_t x;
    int16_t y;
    int16_t z;
    TS_Point(int16_t px = 0, int16_t py = 0, int16_t pz = 0) : x(px), y(py), z(pz) {}
  };

  class DisplayCompat {
  public:
    static const int16_t PHYS_W = 480;
    static const int16_t PHYS_H = 320;
    static const int16_t LOGICAL_W = PHYS_W;
    static const int16_t LOGICAL_H = PHYS_H;

    Arduino_DataBus *bus = nullptr;
    Arduino_AXS15231B *panel = nullptr;
    Arduino_Canvas *gfx = nullptr;
    uint8_t datum = TL_DATUM;
    uint8_t rotation = 1;
    uint8_t textSize = 1;
    uint16_t fg = TFT_WHITE;
    uint16_t bg = TFT_BLACK;

    bool initOk = false;

    float scale() const {
      float sx = (float)PHYS_W / (float)LOGICAL_W;
      float sy = (float)PHYS_H / (float)LOGICAL_H;
      return (sx < sy) ? sx : sy;
    }

    int16_t scaledW() const { return (int16_t)lroundf(LOGICAL_W * scale()); }
    int16_t scaledH() const { return (int16_t)lroundf(LOGICAL_H * scale()); }
    int16_t originX() const { return (PHYS_W - scaledW()) / 2; }
    int16_t originY() const { return (PHYS_H - scaledH()) / 2; }
    int16_t tx(int16_t x) const { return originX() + (int16_t)lroundf(x * scale()); }
    int16_t ty(int16_t y) const { return originY() + (int16_t)lroundf(y * scale()); }
    int16_t tw(int16_t w) const {
      int16_t v = (int16_t)lroundf(w * scale());
      return (v < 1) ? 1 : v;
    }
    int16_t th(int16_t h) const {
      int16_t v = (int16_t)lroundf(h * scale());
      return (v < 1) ? 1 : v;
    }
    int16_t tr(int16_t r) const {
      int16_t v = (int16_t)lroundf(r * scale());
      return (v < 1) ? 1 : v;
    }

    void init() {
      bus = new Arduino_ESP32QSPI(TFT_CS, TFT_SCLK, 21, 48, 40, 39);
      if (!bus) { initOk = false; return; }

      panel = new Arduino_AXS15231B(bus, TFT_RST, 0, false, 320, 480);
      if (!panel) { initOk = false; return; }

      gfx = new Arduino_Canvas(320, 480, panel, 0, 0, rotation);
      if (!gfx) { initOk = false; return; }

      initOk = gfx->begin();
      if (!initOk) {
        Serial.println("WARNING: RGB display begin() failed for WS8048/ESP32-S3-Touch-LCD-7 backend.");
        return;
      }

      gfx->invertDisplay(WS_RGB_LCD_INVERT_COLORS);
      Serial.printf("[INFO][LCD] ILI9341V invertDisplay(%d). If colours are negative, set LCD_INVERT_COLORS to 0.\n", (int)WS_RGB_LCD_INVERT_COLORS);
      gfx->setRotation(rotation);
      gfx->setTextWrap(false);
      gfx->setTextSize(textSize);
      gfx->setTextColor(fg, bg);
      gfx->fillScreen(TFT_BLACK);
      gfx->flush();
    }

    bool ready() const { return initOk && gfx != nullptr; }

    void setRotation(uint8_t r) {
      rotation = r;
      if (ready()) gfx->setRotation(rotation);
      flush();
    }

    int16_t width() const { return LOGICAL_W; }
    int16_t height() const { return LOGICAL_H; }

    void flush() { if (ready()) gfx->flush(); }

    void fillScreen(uint16_t c) { if (ready()) gfx->fillScreen(c); }
    void fillRect(int16_t x, int16_t y, int16_t w, int16_t h, uint16_t c) {
      if (ready()) gfx->fillRect(tx(x), ty(y), tw(w), th(h), c);
    }
    void drawRect(int16_t x, int16_t y, int16_t w, int16_t h, uint16_t c) {
      if (ready()) gfx->drawRect(tx(x), ty(y), tw(w), th(h), c);
    }
    void drawPixel(int16_t x, int16_t y, uint16_t c) { if (ready()) gfx->drawPixel(tx(x), ty(y), c); }
    void drawLine(int16_t x0, int16_t y0, int16_t x1, int16_t y1, uint16_t c) {
      if (ready()) gfx->drawLine(tx(x0), ty(y0), tx(x1), ty(y1), c);
    }
    void drawFastHLine(int16_t x, int16_t y, int16_t w, uint16_t c) {
      if (ready()) gfx->drawFastHLine(tx(x), ty(y), tw(w), c);
    }
    void drawFastVLine(int16_t x, int16_t y, int16_t h, uint16_t c) {
      if (ready()) gfx->drawFastVLine(tx(x), ty(y), th(h), c);
    }
    void drawCircle(int16_t x, int16_t y, int16_t r, uint16_t c) {
      if (ready()) gfx->drawCircle(tx(x), ty(y), tr(r), c);
    }
    void fillCircle(int16_t x, int16_t y, int16_t r, uint16_t c) {
      if (ready()) gfx->fillCircle(tx(x), ty(y), tr(r), c);
    }
    void drawRoundRect(int16_t x, int16_t y, int16_t w, int16_t h, int16_t r, uint16_t c) {
      if (ready()) gfx->drawRoundRect(tx(x), ty(y), tw(w), th(h), tr(r), c);
    }
    void fillRoundRect(int16_t x, int16_t y, int16_t w, int16_t h, int16_t r, uint16_t c) {
      if (ready()) gfx->fillRoundRect(tx(x), ty(y), tw(w), th(h), tr(r), c);
    }

    void setTextColor(uint16_t fgColor, uint16_t bgColor = TFT_BLACK) {
      fg = fgColor;
      bg = bgColor;
      if (ready()) gfx->setTextColor(fg, bg);
    }

    void setTextDatum(uint8_t d) { datum = d; }

    void setTextFont(uint8_t font) {
      if (font >= 8) textSize = 10;
      else if (font >= 7) textSize = 8;
      else if (font >= 6) textSize = 6;
      else if (font >= 4) textSize = 4;
      else if (font >= 2) textSize = 2;
      else textSize = 1;

      if (gfx) {
        gfx->setFont(nullptr);
        gfx->setTextSize(textSize);
      }
    }

    int16_t textWidth(const String& s) {
      if (!gfx) return 0;

      gfx->setFont(nullptr);
      gfx->setTextSize(textSize);
      gfx->setTextWrap(false);

      int16_t bx = 0;
      int16_t by = 0;
      uint16_t bw = 0;
      uint16_t bh = 0;
      gfx->getTextBounds(s, 0, 0, &bx, &by, &bw, &bh);

      return (int16_t)lroundf((float)bw / scale());
    }

    int16_t drawString(const String& s, int32_t x, int32_t y) {
      if (!gfx) return 0;

      gfx->setFont(nullptr);
      gfx->setTextSize(textSize);
      gfx->setTextWrap(false);

      int16_t bx = 0;
      int16_t by = 0;
      uint16_t bw = 0;
      uint16_t bh = 0;
      gfx->getTextBounds(s, 0, 0, &bx, &by, &bw, &bh);

      int16_t logicalW = (int16_t)lroundf((float)bw / scale());
      int16_t logicalH = (int16_t)lroundf((float)bh / scale());

      int32_t px = tx((int16_t)x);
      int32_t py = ty((int16_t)y);

      switch (datum) {
        case TC_DATUM:
          px -= (int32_t)bw / 2;
          break;
        case TR_DATUM:
          px -= (int32_t)bw;
          break;
        case ML_DATUM:
          py -= (int32_t)bh / 2;
          break;
        case MC_DATUM:
          px -= (int32_t)bw / 2;
          py -= (int32_t)bh / 2;
          break;
        case MR_DATUM:
          px -= (int32_t)bw;
          py -= (int32_t)bh / 2;
          break;
        default:
          break;
      }

      px -= bx;
      py -= by;

      gfx->setCursor(px, py);
      gfx->print(s);
      return logicalW > 0 ? logicalW : logicalH;
    }

    bool pushImage(int16_t x, int16_t y, int16_t w, int16_t h, const uint16_t *pixels) {
      if (!ready() || !pixels || w <= 0 || h <= 0) return false;
      gfx->draw16bitRGBBitmap(tx(x), ty(y), const_cast<uint16_t*>(pixels), w, h);
      return true;
    }

    bool pushLvglArea(int32_t x, int32_t y, int32_t w, int32_t h, const uint16_t *pixels) {
      if (!panel || !pixels || w <= 0 || h <= 0) return false;
      panel->draw16bitRGBBitmap(tx((int16_t)x), ty((int16_t)y), const_cast<uint16_t*>(pixels), w, h);
      return true;
    }
  };

  class TouchCompat {
  public:
    static const uint8_t TOUCH_ADDR = 0x3B;
    static const uint8_t MAX_TOUCHES = 1;
    static const int16_t PHYS_W = 480;
    static const int16_t PHYS_H = 320;
    static const int16_t LOGICAL_W = PHYS_W;
    static const int16_t LOGICAL_H = PHYS_H;

    bool initOk = false;
    uint8_t rotation = 1;
    TS_Point lastPoint;
    bool lastTouched = false;
    uint32_t lastPollMs = 0;

    float scale() const {
      float sx = (float)PHYS_W / (float)LOGICAL_W;
      float sy = (float)PHYS_H / (float)LOGICAL_H;
      return (sx < sy) ? sx : sy;
    }

    int16_t scaledW() const { return (int16_t)lroundf(LOGICAL_W * scale()); }
    int16_t scaledH() const { return (int16_t)lroundf(LOGICAL_H * scale()); }
    int16_t originX() const { return (PHYS_W - scaledW()) / 2; }
    int16_t originY() const { return (PHYS_H - scaledH()) / 2; }

    void begin(SPIClass&) {
      Wire.begin(TOUCH_MOSI, TOUCH_CLK);
      lcdwikiTouchWire.setClock(400000);
      if (TOUCH_IRQ >= 0) pinMode(TOUCH_IRQ, INPUT_PULLUP);
      if (TOUCH_CS >= 0) {
        pinMode(TOUCH_CS, OUTPUT);
        digitalWrite(TOUCH_CS, LOW);
        delay(20);
        digitalWrite(TOUCH_CS, HIGH);
        delay(200);
      } else {
        delay(80);
      }
      initOk = true;
      lastTouched = false;
    }

    void setRotation(uint8_t r) { rotation = r; }

    bool touched() {
      poll();
      return lastTouched;
    }

    TS_Point getPoint() const { return lastPoint; }

  private:
    void poll() {
      if (!initOk) {
        lastTouched = false;
        lastPoint = TS_Point();
        return;
      }

      if ((millis() - lastPollMs) < 12) return;
      lastPollMs = millis();

      uint8_t data[MAX_TOUCHES * 6 + 2] = {0};
      const uint8_t read_cmd[11] = {
        0xB5, 0xAB, 0xA5, 0x5A, 0x00, 0x00,
        (uint8_t)(((MAX_TOUCHES * 6) + 2) >> 8),
        (uint8_t)(((MAX_TOUCHES * 6) + 2) & 0xFF),
        0x00, 0x00, 0x00
      };

      Wire.beginTransmission(TOUCH_ADDR);
      Wire.write(read_cmd, sizeof(read_cmd));
      if (Wire.endTransmission() != 0) {
        lastTouched = false;
        lastPoint = TS_Point();
        return;
      }

      if (Wire.requestFrom((int)TOUCH_ADDR, (int)sizeof(data)) != (int)sizeof(data)) {
        lastTouched = false;
        lastPoint = TS_Point();
        return;
      }

      for (size_t i = 0; i < sizeof(data); ++i) {
        data[i] = Wire.read();
      }

      if (data[1] == 0 || data[1] > MAX_TOUCHES) {
        lastTouched = false;
        lastPoint = TS_Point();
        return;
      }

      uint16_t rawX = ((data[2] & 0x0F) << 8) | data[3];
      uint16_t rawY = ((data[4] & 0x0F) << 8) | data[5];

      if ((rawX == 273 && rawY == 273) || rawX > 4000 || rawY > 4000) {
        lastTouched = false;
        lastPoint = TS_Point();
        return;
      }

      int16_t physX = constrain((int16_t)rawY, 0, PHYS_W - 1);
      int16_t physY = constrain((int16_t)map(rawX, 0, 320, PHYS_H, 0), 0, PHYS_H - 1);

      if (rotation == 3) {
        physX = (PHYS_W - 1) - physX;
        physY = (PHYS_H - 1) - physY;
      }

      if (physX < originX() || physX >= (originX() + scaledW()) || physY < originY() || physY >= (originY() + scaledH())) {
        lastTouched = false;
        lastPoint = TS_Point();
        return;
      }

      int16_t logicalX = (int16_t)((physX - originX()) / scale());
      int16_t logicalY = (int16_t)((physY - originY()) / scale());

      lastPoint = TS_Point(
        constrain(logicalX, 0, LOGICAL_W - 1),
        constrain(logicalY, 0, LOGICAL_H - 1),
        1
      );
      lastTouched = true;
    }
  };

  extern DisplayCompat tft;

  #if JC3248_ENABLE_LVGL
    static uint32_t jc3248_lv_last_tick = 0;
    static bool jc3248_lv_ready = false;

    #if LVGL_VERSION_MAJOR >= 9
      static lv_display_t *jc3248_lv_display = nullptr;
      static lv_color_t *jc3248_lv_buf_1 = nullptr;
      static lv_color_t *jc3248_lv_buf_2 = nullptr;

      static void jc3248LvglFlush(lv_display_t *disp, const lv_area_t *area, uint8_t *color_p) {
        (void)disp;
        int32_t w = area->x2 - area->x1 + 1;
        int32_t h = area->y2 - area->y1 + 1;
        tft.pushLvglArea(area->x1, area->y1, w, h, reinterpret_cast<const uint16_t *>(color_p));
        lv_display_flush_ready(disp);
      }
    #else
      static lv_disp_draw_buf_t jc3248_lv_draw_buf;
      static lv_color_t *jc3248_lv_buf_1 = nullptr;
      static lv_color_t *jc3248_lv_buf_2 = nullptr;
      static lv_disp_drv_t jc3248_lv_drv;

      static void jc3248LvglFlush(lv_disp_drv_t *disp, const lv_area_t *area, lv_color_t *color_p) {
        int32_t w = area->x2 - area->x1 + 1;
        int32_t h = area->y2 - area->y1 + 1;
        tft.pushLvglArea(area->x1, area->y1, w, h, reinterpret_cast<const uint16_t *>(color_p));
        lv_disp_flush_ready(disp);
      }
    #endif

    static void jc3248InitLvglBridge() {
      if (jc3248_lv_ready) return;

      lv_init();

      size_t buffer_pixels = TFT_WIDTH * 40;
      jc3248_lv_buf_1 = static_cast<lv_color_t*>(heap_caps_malloc(buffer_pixels * sizeof(lv_color_t), MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT));
      jc3248_lv_buf_2 = static_cast<lv_color_t*>(heap_caps_malloc(buffer_pixels * sizeof(lv_color_t), MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT));
      if (!jc3248_lv_buf_1) jc3248_lv_buf_1 = static_cast<lv_color_t*>(heap_caps_malloc(buffer_pixels * sizeof(lv_color_t), MALLOC_CAP_8BIT));
      if (!jc3248_lv_buf_2) jc3248_lv_buf_2 = static_cast<lv_color_t*>(heap_caps_malloc(buffer_pixels * sizeof(lv_color_t), MALLOC_CAP_8BIT));
      if (!jc3248_lv_buf_1 || !jc3248_lv_buf_2) return;

      #if LVGL_VERSION_MAJOR >= 9
        jc3248_lv_display = lv_display_create(TFT_WIDTH, TFT_HEIGHT);
        if (!jc3248_lv_display) return;
        lv_display_set_flush_cb(jc3248_lv_display, jc3248LvglFlush);
        lv_display_set_buffers(
          jc3248_lv_display,
          jc3248_lv_buf_1,
          jc3248_lv_buf_2,
          buffer_pixels * sizeof(lv_color_t),
          LV_DISPLAY_RENDER_MODE_PARTIAL
        );
      #else
        lv_disp_draw_buf_init(&jc3248_lv_draw_buf, jc3248_lv_buf_1, jc3248_lv_buf_2, buffer_pixels);
        lv_disp_drv_init(&jc3248_lv_drv);
        jc3248_lv_drv.hor_res = TFT_WIDTH;
        jc3248_lv_drv.ver_res = TFT_HEIGHT;
        jc3248_lv_drv.flush_cb = jc3248LvglFlush;
        jc3248_lv_drv.draw_buf = &jc3248_lv_draw_buf;
        lv_disp_drv_register(&jc3248_lv_drv);
      #endif

      jc3248_lv_last_tick = millis();
      jc3248_lv_ready = true;
    }

    static void jc3248HandleLvgl() {
      if (!jc3248_lv_ready) return;
      uint32_t now = millis();
      uint32_t elapsed = now - jc3248_lv_last_tick;
      if (elapsed > 0) {
        #if LVGL_VERSION_MAJOR >= 9
          lv_tick_inc(elapsed);
          lv_timer_handler();
        #else
          lv_tick_inc(elapsed);
          lv_timer_handler();
        #endif
        jc3248_lv_last_tick = now;
      }
    }
  #else
    static void jc3248InitLvglBridge() {}
    static void jc3248HandleLvgl() {}
  #endif

#elif DISPLAY_BACKEND_IS_WS_TOUCH_LCD_2_8
  #include <Arduino_GFX_Library.h>
  #include <Wire.h>
  #include <soc/soc_caps.h>

  #define USER_SETUP_INFO "LCDwiki ESP32-S3 2.8 ES3C28P/ES3N28P"
  #define DISPLAY_CONTROLLER_NAME "ILI9341V / FT6336G"

  #ifndef WS_TOUCH_LCD_2_8_INVERT_COLORS
    #define WS_TOUCH_LCD_2_8_INVERT_COLORS 0
  #endif

  #ifndef LCDWIKI_FONT1_TEXTSIZE
    #define LCDWIKI_FONT1_TEXTSIZE 1
  #endif
  #ifndef LCDWIKI_FONT2_TEXTSIZE
    #define LCDWIKI_FONT2_TEXTSIZE 1
  #endif
  #ifndef LCDWIKI_FONT4_TEXTSIZE
    #define LCDWIKI_FONT4_TEXTSIZE 2
  #endif
  #ifndef LCDWIKI_FONT6_TEXTSIZE
    #define LCDWIKI_FONT6_TEXTSIZE 3
  #endif
  #ifndef LCDWIKI_FONT7_TEXTSIZE
    #define LCDWIKI_FONT7_TEXTSIZE 3
  #endif
  #ifndef LCDWIKI_FONT8_TEXTSIZE
    #define LCDWIKI_FONT8_TEXTSIZE 4
  #endif

  static inline uint8_t lcdwikiTextSizeForFont(uint8_t font) {
    if (font >= 8) return LCDWIKI_FONT8_TEXTSIZE;
    if (font >= 7) return LCDWIKI_FONT7_TEXTSIZE;
    if (font >= 6) return LCDWIKI_FONT6_TEXTSIZE;
    if (font >= 4) return LCDWIKI_FONT4_TEXTSIZE;
    if (font >= 2) return LCDWIKI_FONT2_TEXTSIZE;
    return LCDWIKI_FONT1_TEXTSIZE;
  }

  #define TFT_NATIVE_WIDTH  240
  #define TFT_NATIVE_HEIGHT 320
  #define TFT_WIDTH  320
  #define TFT_HEIGHT 240

  #define DISPLAY_ROTATION_NORMAL  1
  #define DISPLAY_ROTATION_FLIPPED 3

  #define TFT_BL   45
  #define TFT_BACKLIGHT_ON HIGH
  #define TFT_CS   10
  #define TFT_DC   46
  #define TFT_SCLK 12
  #define TFT_MOSI 11
  #define TFT_MISO 13
  #define TFT_RST  -1

  #define TOUCH_SDA  16
  #define TOUCH_SCL  15
  #define TOUCH_RST  18
  #define TOUCH_IRQ  17
  #define TOUCH_MOSI TOUCH_SDA
  #define TOUCH_MISO -1
  #define TOUCH_CLK  TOUCH_SCL
  #define TOUCH_CS   -1

  #ifndef WS28_ENABLE_TOUCH
    #define WS28_ENABLE_TOUCH 1
  #endif

  #ifndef WS28_TOUCH_I2C_SCAN
    #define WS28_TOUCH_I2C_SCAN 1
  #endif

  static TwoWire lcdwikiTouchWire = TwoWire(1);

  #ifndef WS28_USE_SD_MMC
    #define WS28_USE_SD_MMC 1
  #endif
  #define WS28_SD_CLK 38
  #define WS28_SD_CMD 40
  #define WS28_SD_D0  39
  #define WS28_SD_D1  41
  #define WS28_SD_D2  48
  #define WS28_SD_D3  47

  #define SD_CS   WS28_SD_D3
  #define SD_MISO WS28_SD_D0
  #define SD_MOSI WS28_SD_CMD
  #define SD_SCLK WS28_SD_CLK

  static inline uint16_t color565(uint8_t r, uint8_t g, uint8_t b) {
    return ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3);
  }

  #ifndef TFT_BLACK
    #define TFT_BLACK     color565(0, 0, 0)
    #define TFT_WHITE     color565(255, 255, 255)
    #define TFT_RED       color565(255, 0, 0)
    #define TFT_GREEN     color565(0, 255, 0)
    #define TFT_BLUE      color565(0, 0, 255)
    #define TFT_YELLOW    color565(255, 255, 0)
    #define TFT_CYAN      color565(0, 255, 255)
    #define TFT_DARKGREY  color565(64, 64, 64)
    #define TFT_LIGHTGREY color565(192, 192, 192)
  #endif

  #ifndef TL_DATUM
    #define TL_DATUM 0
    #define TC_DATUM 1
    #define TR_DATUM 2
    #define ML_DATUM 3
    #define MC_DATUM 4
    #define MR_DATUM 5
  #endif

  struct TS_Point {
    int16_t x;
    int16_t y;
    int16_t z;
    TS_Point(int16_t px = 0, int16_t py = 0, int16_t pz = 0) : x(px), y(py), z(pz) {}
  };

  class DisplayCompat {
  public:
    static const int16_t PHYS_W = TFT_WIDTH;
    static const int16_t PHYS_H = TFT_HEIGHT;
    static const int16_t LOGICAL_W = PHYS_W;
    static const int16_t LOGICAL_H = PHYS_H;

    Arduino_DataBus *bus = nullptr;
    Arduino_GFX *gfx = nullptr;
    uint8_t datum = TL_DATUM;
    uint8_t rotation = DISPLAY_ROTATION_NORMAL;
    uint8_t textSize = 1;
    uint16_t fg = TFT_WHITE;
    uint16_t bg = TFT_BLACK;
    bool initOk = false;

    float scale() const { return 1.0f; }
    int16_t tx(int16_t x) const { return x; }
    int16_t ty(int16_t y) const { return y; }
    int16_t tw(int16_t w) const { return (w < 1) ? 1 : w; }
    int16_t th(int16_t h) const { return (h < 1) ? 1 : h; }
    int16_t tr(int16_t r) const { return (r < 1) ? 1 : r; }

    void init() {
      pinMode(TFT_CS, OUTPUT);
      digitalWrite(TFT_CS, HIGH);
      #if !WS28_USE_SD_MMC
        pinMode(SD_CS, OUTPUT);
        digitalWrite(SD_CS, HIGH);
      #endif
      pinMode(TFT_BL, OUTPUT);
      digitalWrite(TFT_BL, TFT_BACKLIGHT_ON);

      pinMode(TFT_DC, OUTPUT);
      if (TFT_RST >= 0) {
        pinMode(TFT_RST, OUTPUT);
        digitalWrite(TFT_RST, HIGH); delay(20);
        digitalWrite(TFT_RST, LOW);  delay(50);
        digitalWrite(TFT_RST, HIGH); delay(120);
      }

      bus = new Arduino_ESP32SPI(TFT_DC, TFT_CS, TFT_SCLK, TFT_MOSI, TFT_MISO, FSPI);
      if (!bus) { initOk = false; return; }

      gfx = new Arduino_ILI9341(
        bus, TFT_RST, 0, true, TFT_NATIVE_WIDTH, TFT_NATIVE_HEIGHT,
        0, 0, 0, 0,
        ili9341_type2_init_operations, sizeof(ili9341_type2_init_operations));
      if (!gfx) { initOk = false; return; }

      initOk = gfx->begin(40000000);
      if (!initOk) {
        Serial.println("WARNING: ILI9341 display begin() failed for ESP32-S3 2.8 backend.");
        return;
      }

      gfx->invertDisplay(WS_TOUCH_LCD_2_8_INVERT_COLORS);
      Serial.printf("[INFO][LCD] ILI9341V invertDisplay(%d). If colours are negative, set LCD_INVERT_COLORS to 0.\n", (int)WS_TOUCH_LCD_2_8_INVERT_COLORS);
      gfx->setRotation(rotation);
      gfx->setTextWrap(false);
      gfx->setTextSize(textSize);
      gfx->setTextColor(fg, bg);
      Serial.printf("[INFO][LCD] SMALL font map: font1=%d font2=%d font4=%d font6=%d font7=%d font8=%d.\n",
                    LCDWIKI_FONT1_TEXTSIZE, LCDWIKI_FONT2_TEXTSIZE, LCDWIKI_FONT4_TEXTSIZE,
                    LCDWIKI_FONT6_TEXTSIZE, LCDWIKI_FONT7_TEXTSIZE, LCDWIKI_FONT8_TEXTSIZE);
      gfx->fillScreen(TFT_BLACK);
    }

    bool ready() const { return initOk && gfx != nullptr; }

    void setRotation(uint8_t r) {
      rotation = r;
      if (ready()) gfx->setRotation(rotation);
      flush();
    }

    int16_t width() const { return LOGICAL_W; }
    int16_t height() const { return LOGICAL_H; }

    void flush() { if (ready()) gfx->flush(); }

    void fillScreen(uint16_t c) { if (ready()) gfx->fillScreen(c); }
    void fillRect(int16_t x, int16_t y, int16_t w, int16_t h, uint16_t c) { if (ready()) gfx->fillRect(tx(x), ty(y), tw(w), th(h), c); }
    void drawRect(int16_t x, int16_t y, int16_t w, int16_t h, uint16_t c) { if (ready()) gfx->drawRect(tx(x), ty(y), tw(w), th(h), c); }
    void drawPixel(int16_t x, int16_t y, uint16_t c) { if (ready()) gfx->drawPixel(tx(x), ty(y), c); }
    void drawLine(int16_t x0, int16_t y0, int16_t x1, int16_t y1, uint16_t c) { if (ready()) gfx->drawLine(tx(x0), ty(y0), tx(x1), ty(y1), c); }
    void drawFastHLine(int16_t x, int16_t y, int16_t w, uint16_t c) { if (ready()) gfx->drawFastHLine(tx(x), ty(y), tw(w), c); }
    void drawFastVLine(int16_t x, int16_t y, int16_t h, uint16_t c) { if (ready()) gfx->drawFastVLine(tx(x), ty(y), th(h), c); }
    void drawCircle(int16_t x, int16_t y, int16_t r, uint16_t c) { if (ready()) gfx->drawCircle(tx(x), ty(y), tr(r), c); }
    void fillCircle(int16_t x, int16_t y, int16_t r, uint16_t c) { if (ready()) gfx->fillCircle(tx(x), ty(y), tr(r), c); }
    void drawRoundRect(int16_t x, int16_t y, int16_t w, int16_t h, int16_t r, uint16_t c) { if (ready()) gfx->drawRoundRect(tx(x), ty(y), tw(w), th(h), tr(r), c); }
    void fillRoundRect(int16_t x, int16_t y, int16_t w, int16_t h, int16_t r, uint16_t c) { if (ready()) gfx->fillRoundRect(tx(x), ty(y), tw(w), th(h), tr(r), c); }

    void setTextColor(uint16_t fgColor, uint16_t bgColor = TFT_BLACK) { fg = fgColor; bg = bgColor; if (ready()) gfx->setTextColor(fg, bg); }
    void setTextDatum(uint8_t d) { datum = d; }

    void setTextFont(uint8_t font) {
      textSize = lcdwikiTextSizeForFont(font);
      if (gfx) { gfx->setFont(nullptr); gfx->setTextSize(textSize); }
    }

    int16_t textWidth(const String& s) {
      if (!gfx) return 0;
      gfx->setFont(nullptr); gfx->setTextSize(textSize); gfx->setTextWrap(false);
      int16_t bx = 0, by = 0; uint16_t bw = 0, bh = 0;
      gfx->getTextBounds(s, 0, 0, &bx, &by, &bw, &bh);
      return (int16_t)bw;
    }

    int16_t drawString(const String& s, int32_t x, int32_t y) {
      if (!gfx) return 0;
      gfx->setFont(nullptr); gfx->setTextSize(textSize); gfx->setTextWrap(false);
      int16_t bx = 0, by = 0; uint16_t bw = 0, bh = 0;
      gfx->getTextBounds(s, 0, 0, &bx, &by, &bw, &bh);
      int32_t px = tx((int16_t)x), py = ty((int16_t)y);
      switch (datum) {
        case TC_DATUM: px -= (int32_t)bw / 2; break;
        case TR_DATUM: px -= (int32_t)bw; break;
        case ML_DATUM: py -= (int32_t)bh / 2; break;
        case MC_DATUM: px -= (int32_t)bw / 2; py -= (int32_t)bh / 2; break;
        case MR_DATUM: px -= (int32_t)bw; py -= (int32_t)bh / 2; break;
        default: break;
      }
      px -= bx; py -= by;
      gfx->setCursor(px, py); gfx->print(s);
      return bw > 0 ? (int16_t)bw : (int16_t)bh;
    }

    bool pushImage(int16_t x, int16_t y, int16_t w, int16_t h, const uint16_t *pixels) {
      if (!ready() || !pixels || w <= 0 || h <= 0) return false;
      gfx->draw16bitRGBBitmap(tx(x), ty(y), const_cast<uint16_t*>(pixels), w, h);
      return true;
    }

    bool pushLvglArea(int32_t x, int32_t y, int32_t w, int32_t h, const uint16_t *pixels) {
      if (!ready() || !pixels || w <= 0 || h <= 0) return false;
      gfx->draw16bitRGBBitmap(tx((int16_t)x), ty((int16_t)y), const_cast<uint16_t*>(pixels), w, h);
      return true;
    }
  };

  class TouchCompat {
  public:
    static const uint8_t TOUCH_ADDR = 0x38;
    static const uint8_t REG_TD_STATUS = 0x02;
    static const uint8_t REG_P1_XH     = 0x03;
    static const uint8_t REG_CHIP_ID   = 0xA3;
    static const uint8_t REG_VENDOR_ID = 0xA8;
    static const int16_t LOGICAL_W = TFT_WIDTH;
    static const int16_t LOGICAL_H = TFT_HEIGHT;

    bool initOk = false;
    uint8_t rotation = DISPLAY_ROTATION_NORMAL;
    TS_Point lastPoint;
    bool lastTouched = false;
    uint32_t lastPollMs = 0;

    void begin(SPIClass&) {
      #if !WS28_ENABLE_TOUCH
        initOk = false;
        lastTouched = false;
        lastPoint = TS_Point();
        Serial.println("[INFO][TOUCH] FT6336G touch probe disabled.");
        return;
      #endif

      lcdwikiTouchWire.begin(TOUCH_SDA, TOUCH_SCL, 400000);
      Wire.setClock(400000);
      lcdwikiTouchWire.setTimeOut(100);
      Serial.printf("[INFO][TOUCH] FT6336G init on I2C1 SDA=%d SCL=%d RST=%d IRQ=%d ADDR=0x%02X.\n",
                    TOUCH_SDA, TOUCH_SCL, TOUCH_RST, TOUCH_IRQ, TOUCH_ADDR);

      if (TOUCH_IRQ >= 0) pinMode(TOUCH_IRQ, INPUT_PULLUP);
      if (TOUCH_RST >= 0) {
        pinMode(TOUCH_RST, OUTPUT);
        digitalWrite(TOUCH_RST, HIGH); delay(20);
        digitalWrite(TOUCH_RST, LOW);  delay(20);
        digitalWrite(TOUCH_RST, HIGH); delay(200);
      } else {
        delay(200);
      }

      initOk = probeController();
      if (initOk) {
        uint8_t chip = 0, vendor = 0;
        bool chipOk = read8(REG_CHIP_ID, chip);
        bool vendorOk = read8(REG_VENDOR_ID, vendor);
        Serial.print("[INFO][TOUCH] FT6336G touch controller detected");
        if (chipOk) { Serial.printf(", CHIP_ID=0x%02X", chip); }
        if (vendorOk) { Serial.printf(", VENDOR_ID=0x%02X", vendor); }
        Serial.println(".");
      } else {
        Serial.println("WARNING: FT6336G touch controller not detected on ESP32-S3 2.8 backend.");
        #if WS28_TOUCH_I2C_SCAN
          scanI2CBus();
        #endif
      }
      lastTouched = false;
    }

    void setRotation(uint8_t r) { rotation = r; }
    bool touched() { poll(); return lastTouched; }
    TS_Point getPoint() const { return lastPoint; }

  private:
    void scanI2CBus() {
      Serial.printf("[INFO][TOUCH] I2C scan on I2C1 bus SDA=%d SCL=%d...\n", TOUCH_SDA, TOUCH_SCL);
      bool found = false;
      for (uint8_t addr = 1; addr < 127; ++addr) {
        lcdwikiTouchWire.beginTransmission(addr);
        uint8_t err = lcdwikiTouchWire.endTransmission();
        if (err == 0) {
          found = true;
          Serial.printf("[INFO][TOUCH] I2C device found at 0x%02X", addr);
          if (addr == TOUCH_ADDR) Serial.print(" (expected FT6336G touch)");
          Serial.println();
          delay(2);
        }
      }
      if (!found) {
        Serial.println("[INFO][TOUCH] I2C scan found no devices on the configured FT6336G touch bus.");
        Serial.println("[INFO][TOUCH] Check board model ES3C28P/E32C28P vs ES3N28P/E32N28P: N variants have no touch screen.");
      }
    }

    bool probeController() {
      lcdwikiTouchWire.beginTransmission(TOUCH_ADDR);
      return lcdwikiTouchWire.endTransmission(true) == 0;
    }

    bool readBytes(uint8_t reg, uint8_t *buf, size_t len) {
      if (!buf || !len) return false;
      lcdwikiTouchWire.beginTransmission(TOUCH_ADDR);
      lcdwikiTouchWire.write(reg);
      if (lcdwikiTouchWire.endTransmission(false) != 0) return false;
      if (lcdwikiTouchWire.requestFrom((int)TOUCH_ADDR, (int)len) != (int)len) return false;
      for (size_t i = 0; i < len; ++i) buf[i] = lcdwikiTouchWire.read();
      return true;
    }

    bool read8(uint8_t reg, uint8_t &val) {
      return readBytes(reg, &val, 1);
    }

    void poll() {
      if (!initOk) { lastTouched = false; lastPoint = TS_Point(); return; }
      if ((millis() - lastPollMs) < 12) return;
      lastPollMs = millis();

      uint8_t data[5] = {0};
      if (!readBytes(REG_TD_STATUS, data, sizeof(data))) {
        lastTouched = false;
        lastPoint = TS_Point();
        return;
      }

      uint8_t points = data[0] & 0x0F;
      if (points == 0 || points > 2) {
        lastTouched = false;
        lastPoint = TS_Point();
        return;
      }

      uint16_t rawX = ((uint16_t)(data[1] & 0x0F) << 8) | data[2];
      uint16_t rawY = ((uint16_t)(data[3] & 0x0F) << 8) | data[4];
      static uint8_t touchDebugPrints = 0;
      if (touchDebugPrints < 12) {
        Serial.printf("[INFO][TOUCH] raw point #%u: points=%u rawX=%u rawY=%u.\n",
                      (unsigned)touchDebugPrints + 1, (unsigned)points, (unsigned)rawX, (unsigned)rawY);
        touchDebugPrints++;
      }
      rawX = constrain((int)rawX, 0, TFT_NATIVE_WIDTH - 1);
      rawY = constrain((int)rawY, 0, TFT_NATIVE_HEIGHT - 1);

      int16_t x = 0, y = 0;
      if (rotation == DISPLAY_ROTATION_FLIPPED) {
        x = (int16_t)((LOGICAL_W - 1) - constrain((int)rawY, 0, LOGICAL_W - 1));
        y = (int16_t)constrain((int)rawX, 0, LOGICAL_H - 1);
      } else {
        x = (int16_t)constrain((int)rawY, 0, LOGICAL_W - 1);
        y = (int16_t)((LOGICAL_H - 1) - constrain((int)rawX, 0, LOGICAL_H - 1));
      }

      lastPoint = TS_Point(x, y, points);
      lastTouched = true;
    }
  };

  extern DisplayCompat tft;

  static void ws28InitLvglBridge() {}
  static void ws28HandleLvgl() {}

#elif DISPLAY_BACKEND_IS_WS_RGB_800_480
  #define LGFX_USE_V1
  #include <LovyanGFX.hpp>
  #include <lgfx/v1/platforms/esp32s3/Panel_RGB.hpp>
  #include <lgfx/v1/platforms/esp32s3/Bus_RGB.hpp>
  #include <Wire.h>

  #if DISPLAY_BACKEND_IS_SUNTON
    #define USER_SETUP_INFO "Sunton CYD ESP32-8048S070C"
    #define DISPLAY_CONTROLLER_NAME "RGB 800x480 / GT911"
  #elif DISPLAY_BACKEND_IS_ELECROW_CROWPANEL_BASIC_7
    #define USER_SETUP_INFO "ELECROW CrowPanel 7.0 Basic"
    #define DISPLAY_CONTROLLER_NAME "EK9716BD3/EK73002 RGB / GT911"
  #elif DISPLAY_BACKEND_IS_ELECROW_CROWPANEL_ADVANCE_7
    #define USER_SETUP_INFO "ELECROW CrowPanel 7.0 Advance"
    #define DISPLAY_CONTROLLER_NAME "SC7277 RGB / GT911"
  #elif DISPLAY_BACKEND_IS_EC8048S070CT
    #define USER_SETUP_INFO "EC8048S070CT / ESP32-S3-Touch-LCD-7"
    #define DISPLAY_CONTROLLER_NAME "ST7262 RGB / GT911"
  #elif DISPLAY_BACKEND == DISPLAY_BACKEND_WS8048S070C
    #define USER_SETUP_INFO "ESP32-S3-Touch-LCD-7"
    #define DISPLAY_CONTROLLER_NAME "ST7262 RGB / GT911"
  #else
    #define USER_SETUP_INFO "WS8048S043C"
    #define DISPLAY_CONTROLLER_NAME "ST7262 RGB / GT911"
  #endif

  #define TFT_WIDTH  800
  #define TFT_HEIGHT 480

  #define DISPLAY_ROTATION_NORMAL  0
  #define DISPLAY_ROTATION_FLIPPED 2

  #if DISPLAY_BACKEND_IS_ELECROW_CROWPANEL_BASIC_7 || DISPLAY_BACKEND_IS_SUNTON
    #define TFT_BL 2
    #define TFT_BACKLIGHT_ON HIGH

    #define WS_LCD_DE    41
    #define WS_LCD_VSYNC 40
    #define WS_LCD_HSYNC 39
    #if DISPLAY_BACKEND_IS_SUNTON
      #define WS_LCD_PCLK 42
    #else
      #define WS_LCD_PCLK 0
    #endif

    #define WS_LCD_B0 15
    #define WS_LCD_B1  7
    #define WS_LCD_B2  6
    #define WS_LCD_B3  5
    #define WS_LCD_B4  4
    #define WS_LCD_G0  9
    #define WS_LCD_G1 46
    #define WS_LCD_G2  3
    #define WS_LCD_G3  8
    #define WS_LCD_G4 16
    #define WS_LCD_G5  1
    #define WS_LCD_R0 14
    #define WS_LCD_R1 21
    #define WS_LCD_R2 47
    #define WS_LCD_R3 48
    #define WS_LCD_R4 45

    #define WS_LCD_PCLK_HZ 15000000
    #define WS_LCD_HSYNC_POLARITY   0
    #define WS_LCD_HSYNC_FRONT      40
    #define WS_LCD_HSYNC_PULSE      48
    #define WS_LCD_HSYNC_BACK       40
    #define WS_LCD_VSYNC_POLARITY   0
    #define WS_LCD_VSYNC_FRONT      1
    #define WS_LCD_VSYNC_PULSE      31
    #define WS_LCD_VSYNC_BACK       13
    #define WS_LCD_PCLK_ACTIVE_NEG  1

    #define TOUCH_IRQ   -1
    #define TOUCH_RST   38
    #define TOUCH_SDA   19
    #define TOUCH_SCL   20
    #define TOUCH_MOSI  TOUCH_SDA
    #define TOUCH_MISO  -1
    #define TOUCH_CLK   TOUCH_SCL
    #define TOUCH_CS    -1

    #define SD_CS       10
    #define SD_MISO     13
    #define SD_MOSI     11
    #define SD_SCLK     12

  #elif DISPLAY_BACKEND_IS_ELECROW_CROWPANEL_ADVANCE_7
    #define TFT_BL -1
    #define TFT_BACKLIGHT_ON HIGH

    #define WS_LCD_DE    42
    #define WS_LCD_VSYNC 41
    #define WS_LCD_HSYNC 40
    #define WS_LCD_PCLK  39

    #define WS_LCD_B0 21
    #define WS_LCD_B1 47
    #define WS_LCD_B2 48
    #define WS_LCD_B3 45
    #define WS_LCD_B4 38
    #define WS_LCD_G0  9
    #define WS_LCD_G1 10
    #define WS_LCD_G2 11
    #define WS_LCD_G3 12
    #define WS_LCD_G4 13
    #define WS_LCD_G5 14
    #define WS_LCD_R0  7
    #define WS_LCD_R1 17
    #define WS_LCD_R2 18
    #define WS_LCD_R3  3
    #define WS_LCD_R4 46

    #define WS_LCD_PCLK_HZ 18000000
    #define WS_LCD_HSYNC_POLARITY   1
    #define WS_LCD_HSYNC_FRONT      8
    #define WS_LCD_HSYNC_PULSE      4
    #define WS_LCD_HSYNC_BACK       8
    #define WS_LCD_VSYNC_POLARITY   1
    #define WS_LCD_VSYNC_FRONT      8
    #define WS_LCD_VSYNC_PULSE      4
    #define WS_LCD_VSYNC_BACK       8
    #define WS_LCD_PCLK_ACTIVE_NEG  0

    #define TOUCH_IRQ   -1
    #define TOUCH_SDA   15
    #define TOUCH_SCL   16
    #define TOUCH_MOSI  TOUCH_SDA
    #define TOUCH_MISO  -1
    #define TOUCH_CLK   TOUCH_SCL
    #define TOUCH_CS    -1

    #define SD_CS        7
    #define SD_MISO      4
    #define SD_MOSI      6
    #define SD_SCLK      5

  #else
    #define TFT_BL   -1
    #define TFT_BACKLIGHT_ON HIGH

    #define WS_LCD_DE     5
    #define WS_LCD_VSYNC  3
    #define WS_LCD_HSYNC 46
    #define WS_LCD_PCLK   7

    #define WS_LCD_B0 14
    #define WS_LCD_B1 38
    #define WS_LCD_B2 18
    #define WS_LCD_B3 17
    #define WS_LCD_B4 10
    #define WS_LCD_G0 39
    #define WS_LCD_G1  0
    #define WS_LCD_G2 45
    #define WS_LCD_G3 48
    #define WS_LCD_G4 47
    #define WS_LCD_G5 21
    #define WS_LCD_R0  1
    #define WS_LCD_R1  2
    #define WS_LCD_R2 42
    #define WS_LCD_R3 41
    #define WS_LCD_R4 40

    #define WS_LCD_PCLK_HZ 16000000
    #define WS_LCD_HSYNC_POLARITY   0
    #define WS_LCD_HSYNC_FRONT      8
    #define WS_LCD_HSYNC_PULSE      4
    #define WS_LCD_HSYNC_BACK       8
    #define WS_LCD_VSYNC_POLARITY   0
    #define WS_LCD_VSYNC_FRONT      8
    #define WS_LCD_VSYNC_PULSE      4
    #define WS_LCD_VSYNC_BACK       8
    #define WS_LCD_PCLK_ACTIVE_NEG  1

    #define TOUCH_IRQ    4
    #define TOUCH_SDA    8
    #define TOUCH_SCL    9
    #define TOUCH_MOSI   TOUCH_SDA
    #define TOUCH_MISO  -1
    #define TOUCH_CLK    TOUCH_SCL
    #define TOUCH_CS    -1

    #define SD_CS        -1
    #define SD_MISO      13
    #define SD_MOSI      11
    #define SD_SCLK      12
  #endif



  #if DISPLAY_BACKEND_IS_ELECROW_CROWPANEL_ADVANCE_7
    #define ELECROW_BACKLIGHT_I2C_ADDR 0x30
    #ifndef ELECROW_BACKLIGHT_V12
      #define ELECROW_BACKLIGHT_V12 0
    #endif
    #define WS_IO_TOUCH_RESET 0
    #define WS_IO_BACKLIGHT   0
    #define WS_IO_LCD_RESET   0
    #define WS_IO_SD_CS       0
    #define WS_IO_USB_SEL     0
  #elif DISPLAY_BACKEND_IS_ELECROW_CROWPANEL_BASIC_7 || DISPLAY_BACKEND_IS_SUNTON
    #define WS_IO_TOUCH_RESET TOUCH_RST
    #define WS_IO_BACKLIGHT   TFT_BL
    #define WS_IO_LCD_RESET   -1
    #define WS_IO_SD_CS       SD_CS
    #define WS_IO_USB_SEL     -1
  #else
    #define WS_IO_EXTENSION_WR_SET_ADDR 0x24
    #define WS_IO_EXTENSION_WR_OC_ADDR  0x23
    #define WS_IO_EXTENSION_WR_IO_ADDR  0x38
    #define WS_IO_EXTENSION_RD_IO_ADDR  0x26
    #define WS_IO_EXTENSION_WR_SET_IO_OUTPUT 0x01
    #define WS_IO_EXTENSION_WR_OC_DEFAULT    0x0F
    #define WS_IO_EXTENSION_WR_IO_DEFAULT    0xFF

    #define WS_IO_TOUCH_RESET           1
    #define WS_IO_BACKLIGHT             2
    #define WS_IO_LCD_RESET             3
    #define WS_IO_SD_CS                 4
    #define WS_IO_USB_SEL               5
  #endif

  #ifndef WS8048_USE_SD_MMC
    #if DISPLAY_BACKEND == DISPLAY_BACKEND_WS8048S043C
      #define WS8048_USE_SD_MMC 1
    #else
      #define WS8048_USE_SD_MMC 0
    #endif
  #endif

  #if !WS8048_USE_SD_MMC
    #define WS8048_SD_SPI_CS SD_CS
  #endif

  static inline uint16_t color565(uint8_t r, uint8_t g, uint8_t b) {
    return ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3);
  }

  #ifndef TFT_BLACK
    #define TFT_BLACK     color565(0, 0, 0)
    #define TFT_WHITE     color565(255, 255, 255)
    #define TFT_RED       color565(255, 0, 0)
    #define TFT_GREEN     color565(0, 255, 0)
    #define TFT_BLUE      color565(0, 0, 255)
    #define TFT_YELLOW    color565(255, 255, 0)
    #define TFT_CYAN      color565(0, 255, 255)
    #define TFT_DARKGREY  color565(64, 64, 64)
    #define TFT_LIGHTGREY color565(192, 192, 192)
  #endif

  #ifndef TL_DATUM
    #define TL_DATUM 0
    #define TC_DATUM 1
    #define TR_DATUM 2
    #define ML_DATUM 3
    #define MC_DATUM 4
    #define MR_DATUM 5
  #endif

  struct TS_Point {
    int16_t x;
    int16_t y;
    int16_t z;
    TS_Point(int16_t px = 0, int16_t py = 0, int16_t pz = 0) : x(px), y(py), z(pz) {}
  };

  static bool ws8048_i2c_ready = false;
  static bool ws8048_io_ready = false;
  static uint8_t ws8048_io_output = 0xFF;

  #ifndef TOUCH_SDA
    #define TOUCH_SDA TOUCH_MOSI
  #endif
  #ifndef TOUCH_SCL
    #define TOUCH_SCL TOUCH_CLK
  #endif
  #ifndef TOUCH_RST
    #define TOUCH_RST -1
  #endif

  static void ws8048EnsureI2C() {
    if (ws8048_i2c_ready) return;
    Wire.begin(TOUCH_SDA, TOUCH_SCL);
    Wire.setClock(100000);
    Wire.setTimeOut(100);
    ws8048_i2c_ready = true;
  }

  static bool ws8048I2cWriteBytes(uint8_t addr, const uint8_t *data, size_t len) {
    ws8048EnsureI2C();
    Wire.beginTransmission(addr);
    Wire.write(data, len);
    return Wire.endTransmission() == 0;
  }

  static bool ws8048I2cWriteByte(uint8_t addr, uint8_t value) {
    return ws8048I2cWriteBytes(addr, &value, 1);
  }

  #if DISPLAY_BACKEND_IS_ELECROW_CROWPANEL_BASIC_7 || DISPLAY_BACKEND_IS_SUNTON
    static uint8_t ws8048_pwm_level = 0;

    static void ws8048AttachBacklightPwm() {
      static bool pwm_ready = false;
      if (pwm_ready) return;
      pinMode(TFT_BL, OUTPUT);
      #ifndef ESP_ARDUINO_VERSION_MAJOR
        #define ESP_ARDUINO_VERSION_MAJOR 2
      #endif
      #if ESP_ARDUINO_VERSION_MAJOR >= 3
        ledcAttach(TFT_BL, 300, 8);
      #else
        ledcSetup(0, 300, 8);
        ledcAttachPin(TFT_BL, 0);
      #endif
      pwm_ready = true;
    }

    static void ws8048SetBacklightPwm(uint8_t brightness) {
      ws8048AttachBacklightPwm();
      ws8048_pwm_level = brightness;
      #if ESP_ARDUINO_VERSION_MAJOR >= 3
        ledcWrite(TFT_BL, brightness);
      #else
        ledcWrite(0, brightness);
      #endif
    }

    static void ws8048IoInit() {
      if (ws8048_io_ready) return;
      ws8048AttachBacklightPwm();
      ws8048SetBacklightPwm(0);

      pinMode(TOUCH_RST, OUTPUT);
      digitalWrite(TOUCH_RST, LOW);
      delay(20);
      digitalWrite(TOUCH_RST, HIGH);
      delay(80);

      if (SD_CS >= 0) {
        pinMode(SD_CS, OUTPUT);
        digitalWrite(SD_CS, HIGH);
      }
      ws8048_io_ready = true;
    }

    static void ws8048IoOutput(uint8_t pin, bool value) {
      if ((int8_t)pin < 0) return;
      ws8048IoInit();
      pinMode(pin, OUTPUT);
      digitalWrite(pin, value ? HIGH : LOW);
    }

    static void ws8048Backlight(uint8_t brightness) {
      ws8048SetBacklightPwm(brightness);
    }

    static void ws8048SdCardEnable(bool enabled) {
      if (SD_CS >= 0) {
        pinMode(SD_CS, OUTPUT);
        digitalWrite(SD_CS, enabled ? LOW : HIGH);
        delay(2);
      }
    }

  #elif DISPLAY_BACKEND_IS_ELECROW_CROWPANEL_ADVANCE_7
    static void ws8048IoInit() {
      if (ws8048_io_ready) return;
      ws8048EnsureI2C();
      ws8048_io_ready = true;
    }

    static void ws8048IoOutput(uint8_t pin, bool value) {
      (void)pin;
      (void)value;
      ws8048IoInit();
    }

    static void ws8048Backlight(uint8_t brightness) {
      ws8048EnsureI2C();

      #if ELECROW_BACKLIGHT_V12
        if (brightness == 0) {
          ws8048I2cWriteByte(ELECROW_BACKLIGHT_I2C_ADDR, 0x05);
          return;
        }
        uint8_t level = (uint8_t)(0x06 + ((uint16_t)(brightness - 1) * (0x10 - 0x06) / 254U));
        ws8048I2cWriteByte(ELECROW_BACKLIGHT_I2C_ADDR, 0x19);
        delay(2);
        ws8048I2cWriteByte(ELECROW_BACKLIGHT_I2C_ADDR, 0x10);
        delay(2);
        ws8048I2cWriteByte(ELECROW_BACKLIGHT_I2C_ADDR, level);
      #else
        uint8_t level = (brightness == 0)
          ? 245
          : (uint8_t)(244U - ((uint16_t)(brightness - 1) * 244U / 254U));
        ws8048I2cWriteByte(ELECROW_BACKLIGHT_I2C_ADDR, 0x19);
        delay(2);
        ws8048I2cWriteByte(ELECROW_BACKLIGHT_I2C_ADDR, 0x10);
        delay(2);
        ws8048I2cWriteByte(ELECROW_BACKLIGHT_I2C_ADDR, 0x18);
        delay(2);
        ws8048I2cWriteByte(ELECROW_BACKLIGHT_I2C_ADDR, level);
      #endif
    }

    static void ws8048SdCardEnable(bool enabled) {
      (void)enabled;
    }

  #else
    static bool ws8048Ch422WriteSet(uint8_t value) {
      return ws8048I2cWriteByte(WS_IO_EXTENSION_WR_SET_ADDR, value);
    }

    static bool ws8048Ch422WriteOc(uint8_t value) {
      return ws8048I2cWriteByte(WS_IO_EXTENSION_WR_OC_ADDR, value & 0x0F);
    }

    static bool ws8048Ch422WriteIo(uint8_t value) {
      return ws8048I2cWriteByte(WS_IO_EXTENSION_WR_IO_ADDR, value);
    }

    static void ws8048IoFlush() {
      ws8048Ch422WriteIo(ws8048_io_output);
    }

    static void ws8048IoInit() {
      if (ws8048_io_ready) return;
      ws8048EnsureI2C();

      ws8048_io_output = WS_IO_EXTENSION_WR_IO_DEFAULT;
      bool ok = true;
      ok &= ws8048Ch422WriteSet(WS_IO_EXTENSION_WR_SET_IO_OUTPUT);
      ok &= ws8048Ch422WriteOc(WS_IO_EXTENSION_WR_OC_DEFAULT);
      ok &= ws8048Ch422WriteIo(ws8048_io_output);
      ws8048_io_ready = ok;

      if (!ok) {
        Serial.println("WARNING: CH422G I/O expander init failed; RGB LCD backlight/reset may stay off.");
      }
    }

    static void ws8048IoOutput(uint8_t pin, bool value) {
      ws8048IoInit();
      if (value) ws8048_io_output |= (1 << pin);
      else ws8048_io_output &= ~(1 << pin);
      ws8048IoFlush();
    }

    static void ws8048Backlight(uint8_t brightness) {
      ws8048IoOutput(WS_IO_BACKLIGHT, brightness > 0);
    }

    static void ws8048SdCardEnable(bool enabled) {
      ws8048IoOutput(WS_IO_SD_CS, !enabled);
      delay(2);
    }
  #endif

  class RgbScreen : public lgfx::LGFX_Device {
    lgfx::Panel_RGB panel;
    lgfx::Bus_RGB bus;
  public:
    RgbScreen() {
      auto b = bus.config();
      b.panel = &panel;
      b.pin_d0 = WS_LCD_B0;
      b.pin_d1 = WS_LCD_B1;
      b.pin_d2 = WS_LCD_B2;
      b.pin_d3 = WS_LCD_B3;
      b.pin_d4 = WS_LCD_B4;
      b.pin_d5 = WS_LCD_G0;
      b.pin_d6 = WS_LCD_G1;
      b.pin_d7 = WS_LCD_G2;
      b.pin_d8 = WS_LCD_G3;
      b.pin_d9 = WS_LCD_G4;
      b.pin_d10 = WS_LCD_G5;
      b.pin_d11 = WS_LCD_R0;
      b.pin_d12 = WS_LCD_R1;
      b.pin_d13 = WS_LCD_R2;
      b.pin_d14 = WS_LCD_R3;
      b.pin_d15 = WS_LCD_R4;
      b.pin_henable = WS_LCD_DE;
      b.pin_hsync = WS_LCD_HSYNC;
      b.pin_vsync = WS_LCD_VSYNC;
      b.pin_pclk = WS_LCD_PCLK;
      b.freq_write = WS_LCD_PCLK_HZ;
      b.hsync_polarity = WS_LCD_HSYNC_POLARITY;
      b.hsync_front_porch = WS_LCD_HSYNC_FRONT;
      b.hsync_pulse_width = WS_LCD_HSYNC_PULSE;
      b.hsync_back_porch = WS_LCD_HSYNC_BACK;
      b.vsync_polarity = WS_LCD_VSYNC_POLARITY;
      b.vsync_front_porch = WS_LCD_VSYNC_FRONT;
      b.vsync_pulse_width = WS_LCD_VSYNC_PULSE;
      b.vsync_back_porch = WS_LCD_VSYNC_BACK;
      b.pclk_active_neg = WS_LCD_PCLK_ACTIVE_NEG;
      b.de_idle_high = false;
      b.pclk_idle_high = false;
      bus.config(b);
      panel.setBus(&bus);
      auto p = panel.config();
      p.memory_width = p.panel_width = TFT_WIDTH;
      p.memory_height = p.panel_height = TFT_HEIGHT;
      panel.config(p);
      setPanel(&panel);
    }
  };

  class DisplayCompat {
  public:
    static const int16_t PHYS_W = 800;
    static const int16_t PHYS_H = 480;
    static const int16_t LOGICAL_W = PHYS_W;
    static const int16_t LOGICAL_H = PHYS_H;

    RgbScreen *gfx = nullptr;
    uint8_t datum = TL_DATUM;
    uint8_t rotation = DISPLAY_ROTATION_NORMAL;
    uint8_t textSize = 1;
    uint16_t fg = TFT_WHITE;
    uint16_t bg = TFT_BLACK;
    bool initOk = false;

    float scale() const { return 1.0f; }
    int16_t tx(int16_t x) const { return x; }
    int16_t ty(int16_t y) const { return y; }
    int16_t tw(int16_t w) const { return (w < 1) ? 1 : w; }
    int16_t th(int16_t h) const { return (h < 1) ? 1 : h; }
    int16_t tr(int16_t r) const { return (r < 1) ? 1 : r; }

    void init() {
      ws8048IoInit();
      ws8048IoOutput(WS_IO_TOUCH_RESET, true);
      ws8048IoOutput(WS_IO_LCD_RESET, true);
      ws8048Backlight(255);
      delay(20);

      static RgbScreen screen;
      gfx = &screen;
      initOk = gfx->init();
      if (!initOk) {
        Serial.println("WARNING: RGB display begin() failed for RGB 800x480 backend.");
        return;
      }

      gfx->invertDisplay(WS_RGB_LCD_INVERT_COLORS);
      gfx->setRotation(rotation);
      gfx->setTextWrap(false);
      gfx->setTextSize(textSize);
      gfx->setTextColor(fg, bg);
      gfx->fillScreen(TFT_BLACK);
      gfx->display();
    }

    bool ready() const { return initOk && gfx != nullptr; }

    void setRotation(uint8_t r) {
      rotation = r;
      if (ready()) gfx->setRotation(rotation);
      flush();
    }

    int16_t width() const { return LOGICAL_W; }
    int16_t height() const { return LOGICAL_H; }

    void flush() { if (ready()) gfx->display(); }

    void fillScreen(uint16_t c) { if (ready()) gfx->fillScreen(c); }
    void fillRect(int16_t x, int16_t y, int16_t w, int16_t h, uint16_t c) {
      if (ready()) gfx->fillRect(tx(x), ty(y), tw(w), th(h), c);
    }
    void drawRect(int16_t x, int16_t y, int16_t w, int16_t h, uint16_t c) {
      if (ready()) gfx->drawRect(tx(x), ty(y), tw(w), th(h), c);
    }
    void drawPixel(int16_t x, int16_t y, uint16_t c) { if (ready()) gfx->drawPixel(tx(x), ty(y), c); }
    void drawLine(int16_t x0, int16_t y0, int16_t x1, int16_t y1, uint16_t c) {
      if (ready()) gfx->drawLine(tx(x0), ty(y0), tx(x1), ty(y1), c);
    }
    void drawFastHLine(int16_t x, int16_t y, int16_t w, uint16_t c) {
      if (ready()) gfx->drawFastHLine(tx(x), ty(y), tw(w), c);
    }
    void drawFastVLine(int16_t x, int16_t y, int16_t h, uint16_t c) {
      if (ready()) gfx->drawFastVLine(tx(x), ty(y), th(h), c);
    }
    void drawCircle(int16_t x, int16_t y, int16_t r, uint16_t c) {
      if (ready()) gfx->drawCircle(tx(x), ty(y), tr(r), c);
    }
    void fillCircle(int16_t x, int16_t y, int16_t r, uint16_t c) {
      if (ready()) gfx->fillCircle(tx(x), ty(y), tr(r), c);
    }
    void drawRoundRect(int16_t x, int16_t y, int16_t w, int16_t h, int16_t r, uint16_t c) {
      if (ready()) gfx->drawRoundRect(tx(x), ty(y), tw(w), th(h), tr(r), c);
    }
    void fillRoundRect(int16_t x, int16_t y, int16_t w, int16_t h, int16_t r, uint16_t c) {
      if (ready()) gfx->fillRoundRect(tx(x), ty(y), tw(w), th(h), tr(r), c);
    }

    void setTextColor(uint16_t fgColor, uint16_t bgColor = TFT_BLACK) {
      fg = fgColor;
      bg = bgColor;
      if (ready()) gfx->setTextColor(fg, bg);
    }

    void setTextDatum(uint8_t d) { datum = d; }

    void setTextFont(uint8_t font) {
      if (font >= 8) textSize = 10;
      else if (font >= 7) textSize = 8;
      else if (font >= 6) textSize = 6;
      else if (font >= 4) textSize = 4;
      else if (font >= 2) textSize = 2;
      else textSize = 1;

      if (gfx) {
        gfx->setFont(&fonts::Font0);
        gfx->setTextSize(textSize);
      }
    }

    int16_t textWidth(const String& s) {
      return ready() ? gfx->textWidth(s.c_str()) : 0;
    }

    int16_t drawString(const String& s, int32_t x, int32_t y) {
      if (!ready()) return 0;
      int16_t w = textWidth(s);
      if (datum == TC_DATUM || datum == MC_DATUM) x -= w / 2;
      if (datum == TR_DATUM || datum == MR_DATUM) x -= w;
      if (datum == ML_DATUM || datum == MC_DATUM || datum == MR_DATUM) y -= gfx->fontHeight() / 2;
      return gfx->drawString(s.c_str(), x, y);
    }

    bool pushImage(int16_t x, int16_t y, int16_t w, int16_t h, const uint16_t *pixels) {
      if (!ready() || !pixels || w <= 0 || h <= 0) return false;
      gfx->pushImage(x, y, w, h, pixels);
      return true;
    }

    bool pushLvglArea(int32_t x, int32_t y, int32_t w, int32_t h, const uint16_t *pixels) {
      if (!ready() || !pixels || w <= 0 || h <= 0) return false;
      gfx->pushImage(x, y, w, h, pixels);
      return true;
    }
  };

  class TouchCompat {
  public:
    static const uint8_t TOUCH_ADDR_PRIMARY = 0x5D;
    static const uint8_t TOUCH_ADDR_BACKUP  = 0x14;
    static const uint16_t REG_STATUS        = 0x814E;
    static const uint16_t REG_POINT1        = 0x8150;
    static const uint16_t REG_PRODUCT_ID    = 0x8140;
    static const int16_t PHYS_W = 800;
    static const int16_t PHYS_H = 480;

    bool initOk = false;
    uint8_t addr = TOUCH_ADDR_PRIMARY;
    uint8_t rotation = DISPLAY_ROTATION_NORMAL;
    TS_Point lastPoint;
    bool lastTouched = false;
    uint32_t lastPollMs = 0;

    void begin(SPIClass&) {
      ws8048EnsureI2C();
      if (TOUCH_IRQ >= 0) pinMode(TOUCH_IRQ, INPUT_PULLUP);
      delay(80);

      bool detected = false;
      if (probeAddress(TOUCH_ADDR_PRIMARY)) {
        addr = TOUCH_ADDR_PRIMARY;
        detected = true;
      } else if (probeAddress(TOUCH_ADDR_BACKUP)) {
        addr = TOUCH_ADDR_BACKUP;
        detected = true;
      }

      initOk = detected;
      if (initOk) {
        clearStatus();
        Serial.printf("[INFO][TOUCH] GT911 detected at 0x%02X on SDA=%d SCL=%d RST=%d.\n",
                      addr, TOUCH_SDA, TOUCH_SCL, TOUCH_RST);
      } else {
        Serial.printf("WARNING: GT911 not detected on SDA=%d SCL=%d. Tried 0x%02X and 0x%02X.\n",
                      TOUCH_SDA, TOUCH_SCL, TOUCH_ADDR_PRIMARY, TOUCH_ADDR_BACKUP);
      }
      lastTouched = false;
    }

    void setRotation(uint8_t r) { rotation = r; }

    bool touched() {
      poll();
      return lastTouched;
    }

    TS_Point getPoint() const { return lastPoint; }

  private:
    bool probeAddress(uint8_t candidate) {
      uint8_t buf[4] = {0};
      return readReg(candidate, REG_PRODUCT_ID, buf, sizeof(buf));
    }

    bool writeReg(uint8_t devAddr, uint16_t reg, uint8_t value) {
      uint8_t data[3] = {(uint8_t)(reg >> 8), (uint8_t)(reg & 0xFF), value};
      return ws8048I2cWriteBytes(devAddr, data, sizeof(data));
    }

    bool readReg(uint8_t devAddr, uint16_t reg, uint8_t *buf, size_t len) {
      if (!buf || !len) return false;
      ws8048EnsureI2C();
      Wire.beginTransmission(devAddr);
      Wire.write((uint8_t)(reg >> 8));
      Wire.write((uint8_t)(reg & 0xFF));
      if (Wire.endTransmission(false) != 0) return false;
      if (Wire.requestFrom((int)devAddr, (int)len) != (int)len) return false;
      for (size_t i = 0; i < len; ++i) buf[i] = Wire.read();
      return true;
    }

    void clearStatus() {
      writeReg(addr, REG_STATUS, 0x00);
    }

    void poll() {
      if (!initOk) {
        lastTouched = false;
        lastPoint = TS_Point();
        return;
      }

      if ((millis() - lastPollMs) < 12) return;
      lastPollMs = millis();

      uint8_t status = 0;
      if (!readReg(addr, REG_STATUS, &status, 1)) {
        lastTouched = false;
        lastPoint = TS_Point();
        return;
      }

      if ((status & 0x80) == 0) {
        lastTouched = false;
        lastPoint = TS_Point();
        return;
      }

      uint8_t touchCount = status & 0x0F;
      if (touchCount == 0 || touchCount > 5) {
        clearStatus();
        lastTouched = false;
        lastPoint = TS_Point();
        return;
      }

      uint8_t data[8] = {0};
      if (!readReg(addr, REG_POINT1, data, sizeof(data))) {
        clearStatus();
        lastTouched = false;
        lastPoint = TS_Point();
        return;
      }

      clearStatus();

      uint16_t rawX = ((uint16_t)data[1] << 8) | data[0];
      uint16_t rawY = ((uint16_t)data[3] << 8) | data[2];

      int16_t x = constrain((int)rawX, 0, PHYS_W - 1);
      int16_t y = constrain((int)rawY, 0, PHYS_H - 1);

      if (rotation == DISPLAY_ROTATION_FLIPPED) {
        x = (PHYS_W - 1) - x;
        y = (PHYS_H - 1) - y;
      }

      lastPoint = TS_Point(x, y, 1);
      lastTouched = true;
    }
  };

  extern DisplayCompat tft;

  static void ws8048InitLvglBridge() {}
  static void ws8048HandleLvgl() {}

#elif DISPLAY_BACKEND_IS_DESKTOP
  #define USER_SETUP_INFO "Desktop SDL2"
  #define DISPLAY_CONTROLLER_NAME "SDL2"
  #define TFT_WIDTH  800
  #define TFT_HEIGHT 480
  #define DISPLAY_ROTATION_NORMAL  0
  #define DISPLAY_ROTATION_FLIPPED 2
#else
  #error "Unsupported DISPLAY_BACKEND value"
#endif

using fs::FS;
using fs::File;

#if FILE_MANAGER_ENABLE_ZIP
bool fileManagerSeekRead(fs::File& f, uint32_t pos, uint8_t* buf, size_t len);
bool fileManagerZipPrepareOutput(const String& targetPath, fs::File& out, String& err);
bool fileManagerZipExtractStored(fs::File& zip, uint32_t dataOffset, uint32_t compSize, uint32_t expectedCrc, const String& targetPath, uint32_t& writtenBytes, String& err);
bool fileManagerZipExtractDeflated(fs::File& zip, uint32_t dataOffset, uint32_t compSize, uint32_t uncompSize, uint32_t expectedCrc, const String& targetPath, uint32_t& writtenBytes, String& err);
#endif
#ifndef USE_DESKTOP
  #include <SD.h>
  #if DISPLAY_BACKEND_IS_WS_RGB_800_480
    #include <LittleFS.h>
    #include <esp_partition.h>
    static bool rgbFlashMounted = false;
  #endif
  #if (DISPLAY_BACKEND_IS_WS_RGB_800_480 && WS8048_USE_SD_MMC) || (DISPLAY_BACKEND_IS_WS_TOUCH_LCD_2_8 && WS28_USE_SD_MMC)
    #include <SD_MMC.h>
  #endif
  #include <SPI.h>
  #include <PNGdec.h>
  #include <time.h>
  #include <WebServer.h>
  #include <WebSockets.h>
  #include <WebSocketsServer.h>
  #include <TJpg_Decoder.h>
  #ifndef CONTENT_LENGTH_UNKNOWN
    #define CONTENT_LENGTH_UNKNOWN ((size_t)-1)
  #endif
  #include <Update.h>
  #if FILE_MANAGER_ENABLE_ZIP
    #include <zlib.h>
    #ifdef local
      #undef local
    #endif
  #endif
  #include <esp_system.h>
  #include <esp_heap_caps.h>
  #include <rom/rtc.h>
  #include "freertos/FreeRTOS.h"
  #include "freertos/semphr.h"
#endif

#if DISPLAY_BACKEND == DISPLAY_BACKEND_2432S028R
TFT_eSPI tft = TFT_eSPI();
    #if !MMDVM_CYD_NO_TOUCH
      XPT2046_Touchscreen ts(TOUCH_CS, TOUCH_IRQ);
    #endif
#else
DisplayCompat tft;
TouchCompat ts;
#endif

#if DISPLAY_BACKEND == DISPLAY_BACKEND_2432S028R
    #if !MMDVM_CYD_NO_TOUCH
      #if defined(ESP32) && !defined(CONFIG_IDF_TARGET_ESP32S3)
        SPIClass touchSPI(VSPI);
      #else
        SPIClass touchSPI(FSPI);
      #endif
  #endif
#else
  SPIClass touchSPI(FSPI);
#endif
SPIClass sdSPI(HSPI);
WebServer server(80);

#ifndef NETWORK_LOCK_TIMEOUT_MS
  #define NETWORK_LOCK_TIMEOUT_MS 30000UL
#endif

SemaphoreHandle_t networkMutex = nullptr;

class NetworkGuard {
public:
  bool locked = false;

  explicit NetworkGuard(uint32_t timeoutMs = NETWORK_LOCK_TIMEOUT_MS) {
    if (!networkMutex) {
      locked = true;
      return;
    }
    locked = (xSemaphoreTakeRecursive(networkMutex, pdMS_TO_TICKS(timeoutMs)) == pdTRUE);
  }

  ~NetworkGuard() {
    if (locked && networkMutex) xSemaphoreGiveRecursive(networkMutex);
  }

  operator bool() const { return locked; }
};

static void handleWebClientSafely(uint32_t timeoutMs = 0) {
  NetworkGuard net(timeoutMs);
  if (net) server.handleClient();
}

PNG pngDecoder;
File pngFile;
uint16_t* pngLineBuffer = nullptr;
size_t pngLineBufferPixels = 0;
uint8_t* pngMaskBuffer = nullptr;
size_t pngMaskBufferBytes = 0;
int16_t pngDrawX = 0;
int16_t pngDrawY = 0;
int16_t pngMaxW = 0;
int16_t pngMaxH = 0;
bool pngDecodeOk = false;
uint16_t pngBlendBg565 = 0;
uint16_t pngBlendBg565Buffer = 0;
uint8_t pngBlendBgR = 0;
uint8_t pngBlendBgG = 0;
uint8_t pngBlendBgB = 0;
int pngPixelType = 0;
bool pngHasAlpha = false;

#ifndef PNG_PIXEL_TRUECOLOR_ALPHA
  #define PNG_PIXEL_TRUECOLOR_ALPHA 6
#endif

static inline void rgb565To888Components(uint16_t c, uint8_t &r, uint8_t &g, uint8_t &b) {
  r = (uint8_t)(((c >> 11) & 0x1F) * 255 / 31);
  g = (uint8_t)(((c >> 5) & 0x3F) * 255 / 63);
  b = (uint8_t)((c & 0x1F) * 255 / 31);
}

static inline uint16_t pngBufferColor565(uint16_t c) {
#if DISPLAY_BACKEND == DISPLAY_BACKEND_2432S028R
  return (uint16_t)((c << 8) | (c >> 8));
#else
  return c;
#endif
}

#ifndef CYD_TOUCH_MIN_X
  #define CYD_TOUCH_MIN_X 200
#endif
#ifndef CYD_TOUCH_MAX_X
  #define CYD_TOUCH_MAX_X 3700
#endif
#ifndef CYD_TOUCH_MIN_Y
  #define CYD_TOUCH_MIN_Y 240
#endif
#ifndef CYD_TOUCH_MAX_Y
  #define CYD_TOUCH_MAX_Y 3800
#endif

int touchMinX = CYD_TOUCH_MIN_X;
int touchMaxX = CYD_TOUCH_MAX_X;
int touchMinY = CYD_TOUCH_MIN_Y;
int touchMaxY = CYD_TOUCH_MAX_Y;

#if DISPLAY_BACKEND == DISPLAY_BACKEND_2432S028R
  const int SCREEN_W = DISPLAY_LOGICAL_WIDTH;
  const int SCREEN_H = DISPLAY_LOGICAL_HEIGHT;

  static const int UI_REF_W = 320;
  static const int UI_REF_H = 240;
#elif DISPLAY_BACKEND_IS_GFX_COMPAT
  const int SCREEN_W = TFT_WIDTH;
  const int SCREEN_H = TFT_HEIGHT;

  static const int UI_REF_W = 320;
  static const int UI_REF_H = 240;
#endif

#define UX(v) ((int)((((int32_t)(v)) * SCREEN_W + (UI_REF_W / 2)) / UI_REF_W))
#define UY(v) ((int)((((int32_t)(v)) * SCREEN_H + (UI_REF_H / 2)) / UI_REF_H))
#define UW(v) ((int)((((int32_t)(v)) * SCREEN_W + (UI_REF_W / 2)) / UI_REF_W))
#define UH(v) ((int)((((int32_t)(v)) * SCREEN_H + (UI_REF_H / 2)) / UI_REF_H))
#define UR(v) ((int)min(UW(v), UH(v)))

const char* CONFIG_FILE = "/config.json";
const char* IMPORT_CONFIG_TEMP_FILE = "/config-import.json";
const char* DEVICE_CALLSIGN = "13MAD86";

#ifndef CONFIG_JSON_DOC_CAPACITY
  #define CONFIG_JSON_DOC_CAPACITY 32768
#endif

#ifndef AP_SETUP_TIMEOUT_MS
  #define AP_SETUP_TIMEOUT_MS 180000UL
#endif

#ifndef WIFI_CONNECT_TIMEOUT_MS
  #define WIFI_CONNECT_TIMEOUT_MS 15000UL
#endif

#ifndef MAX_WIFI_PROFILES
  #define MAX_WIFI_PROFILES 5
#endif

#ifndef WIFI_RETRY_INTERVAL_MS
  #define WIFI_RETRY_INTERVAL_MS 30000UL
#endif

#ifndef WIFI_RETRY_TIMEOUT_MS
  #define WIFI_RETRY_TIMEOUT_MS 3000UL
#endif

#ifndef START_SETUP_AP_ON_WIFI_LOSS
  #define START_SETUP_AP_ON_WIFI_LOSS 0
#endif

#ifndef WIFI_PROFILE_RETRY_COUNT_DEFAULT
  #define WIFI_PROFILE_RETRY_COUNT_DEFAULT 2
#endif

#ifndef WIFI_PROFILE_RETRY_COUNT_MIN
  #define WIFI_PROFILE_RETRY_COUNT_MIN 0
#endif

#ifndef WIFI_PROFILE_RETRY_COUNT_MAX
  #define WIFI_PROFILE_RETRY_COUNT_MAX 10
#endif

#ifndef HTTP_CONNECT_TIMEOUT_MS
  #define HTTP_CONNECT_TIMEOUT_MS 3000
#endif

#ifndef HTTP_READ_TIMEOUT_MS
  #define HTTP_READ_TIMEOUT_MS 3000
#endif

#ifndef ENABLE_TARGET_LIST_SD_LOOKUP
  #define ENABLE_TARGET_LIST_SD_LOOKUP 1
#endif

#ifndef ENABLE_TARGET_LIST_AUTO_DOWNLOAD
  #define ENABLE_TARGET_LIST_AUTO_DOWNLOAD 0
#endif

#ifndef TARGET_LIST_LOOKUP_CACHE_SIZE
  #if MMDVM_ESP32_DRAM_SAVER
    #define TARGET_LIST_LOOKUP_CACHE_SIZE 8
  #else
    #define TARGET_LIST_LOOKUP_CACHE_SIZE 16
  #endif
#endif

#ifndef TARGET_LIST_DOWNLOAD_MIN_INTERVAL_MS
  #define TARGET_LIST_DOWNLOAD_MIN_INTERVAL_MS 10000UL
#endif

#ifndef TARGET_LIST_AUTO_RETRY_MS
  #define TARGET_LIST_AUTO_RETRY_MS (15UL * 60UL * 1000UL)
#endif

#ifndef TARGET_LIST_REFRESH_EVERY_BOOT
  #define TARGET_LIST_REFRESH_EVERY_BOOT 0
#endif

bool apModeActive = false;
String activeStorageLabel = "SD";
String apSsid = "";
String apPass = "12345678";

struct HeardRecord;
struct AdsbAircraftRecord;
struct RadioIdLookupCacheEntry;
struct TargetNameLookupCacheEntry;

String normalizeHamCallsign(const String& input);
String trimSafe(const String& s);
String countryCodeFromCallsign(const String& cs);
String flagBmpPathFromCode(const String& code);
String flagFilePathFromCode(const String& code, bool preferLarge);
int responsiveFlagIconSize();
bool bmp24DimensionsFromSD(const char *filename, int16_t &bmpW, int16_t &bmpH);
bool flagPngDimensionsFromSD(const char *filename, int16_t &pngW, int16_t &pngH);
bool drawFlagFileCentered(const String& path, int x, int y, int w, int h, uint16_t bg565);
bool drawFlagForCountryCode(int x, int y, int w, int h, const String& code, uint16_t bg565);
bool drawFlagForCallsign(int x, int y, int w, int h, const String& callsign, uint16_t bg565 = TFT_BLACK);
bool drawBmp24ScaledFromSD(const char *filename, int16_t x, int16_t y, int16_t drawW, int16_t drawH);
bool drawBmp24FromSD(const char *filename, int16_t x, int16_t y, int16_t maxW, int16_t maxH);
bool drawPngFromSD(const char *filename, int16_t x, int16_t y, int16_t maxW, int16_t maxH, uint16_t bg565 = 0);
String adsbAirlineLogoPath(const AdsbAircraftRecord& rec, bool preferLarge = false);
int responsiveAdsbLogoSize();
bool drawAdsbAirlineLogo(const AdsbAircraftRecord& rec, int x, int y, int w, int h, uint16_t bg565);
void *pngOpen(const char *filename, int32_t *size);
void pngClose(void *handle);
int32_t pngRead(PNGFILE *page, uint8_t *buffer, int32_t length);
int32_t pngSeek(PNGFILE *page, int32_t position);
int pngDraw(PNGDRAW *pDraw);
String csvFieldAt(const String& line, int wantedIndex);
String buildOperatorName(const String& firstName, const String& lastName);
String clipWithTilde(const String& input, size_t maxChars);
String formatCallsignName(const String& callsign, const String& name, size_t maxNameChars = 10, size_t maxCallsignChars = 10);
String cleanSvxlinkTargetValue(String value);
String stripTargetLabelPrefix(String value, const String& label);
String cleanTargetValueForMode(String value, const String& mode);
String lookupCommonTalkgroupName(const String& target);
String urlEncodeComponent(const String& value);
String buildRadioIdUsersUrl(const String& callsign);
bool radioIdLookupNeeded(const String& callsign, const String& name);
String radioIdLookupSignatureForRecord(const HeardRecord& r);
void queueRadioIdLookupForRecord(const HeardRecord& r);
void clearRadioIdLookupCache();
int radioIdLookupCacheIndexForCallsign(const String& normalizedCallsign);
struct RadioIdLookupCacheEntry* radioIdLookupCacheSlotForCallsign(const String& normalizedCallsign, bool createIfMissing);
String lookupPlainTextNameFromPayload(const String& payload, const String& normalizedCallsign);
bool populateRadioIdEntryFromJsonObject(JsonObject obj, struct RadioIdLookupCacheEntry& entry);
bool parseRadioIdUserResponse(const String& payload, struct RadioIdLookupCacheEntry& entry);
bool fetchRadioIdProfile(const String& normalizedCallsign, struct RadioIdLookupCacheEntry& outEntry);
void applyRadioIdCacheToRecord(struct HeardRecord& r, bool allowFetch = true);
String radioIdDisplayNameForRecord(const struct HeardRecord& r, bool allowFetch = true);
String radioIdDisplayCountryForRecord(const struct HeardRecord& r, bool allowFetch = true);
void applyRadioIdCacheToList(struct HeardRecord* list, int count);
bool applyRadioIdCacheToActiveData();
void processRadioIdLookups();
bool httpGetString(const String& url, String& payload, int& codeOut, const String& accept, const String& token);
String uppercaseTrimmed(String value);
String htmlEntityDecode(String value);
String readableAsciiText(String value);
String stripHtmlTags(String html);
String targetDigitsOnly(const String& value);
String trimLeadingZeros(String value);
String normalizeW0chpMode(const String& rawMode);
bool targetListLookupSupported(const String& mode);
String normalizeDstarReflectorKey(String value);
String normalizeTargetLookupKey(const String& mode, const String& target);
bool targetNumericCellMatches(const String& cell, const String& key);
bool targetDstarCellMatches(const String& cell, const String& key);
String targetNameLookupCached(const String& mode, const String& target);
const char* targetListDefaultPathForMode(const String& mode);
const char* targetListFilePathForMode(const String& mode);
String targetListOverrideUrlForMode(const String& mode);
String targetListUrlForMode(const String& mode);
String targetListModeFieldName(const String& mode);
String targetListFileSizeText(const String& mode);
const char* targetListTempFilePathForMode(const String& mode);
int targetNameLookupCacheIndex(const String& mode, const String& key);
struct TargetNameLookupCacheEntry* targetNameLookupCacheSlot(const String& mode, const String& key, bool createIfMissing);
bool extractHtmlCellsFromRow(const String& row, String* cells, int maxCells, int& cellCount);
String sanitizeTargetListName(String name);
bool writeTargetListLine(Print& out, const String& mode, const String& rawKey, const String& rawName, int& writtenCount);
void writeTargetListEntriesFromCells(Print& out, const String& mode, String* cells, int cellCount, int& writtenCount);
bool writeTargetListFileFromW0chpHtml(const String& mode, const String& payload, const char* finalPath, const char* tmpPath, int& entryCount);
bool writeTargetListFileFromPlainText(const String& mode, const String& payload, const char* finalPath, const char* tmpPath, int& entryCount);
bool splitTargetListLine(const String& line, String& keyPart, String& namePart);
bool lookupTargetNameInSdFile(const String& mode, const String& key, String& outName);
bool downloadTargetListForMode(const String& mode, String* detailOut = nullptr);
void clearTargetNameLookupCache();
void processTargetNameLookups();
void handleTargetListsPage();
void handleSaveTargetLists();
void handleDvswitchPage();
void handleSaveDvswitch();
void handleHamqslPage();
void handleSaveHamqsl();
void handleScreenMirrorPage();
void handleSaveScreenMirror();
void handleAdsbPage();
void handleSaveAdsb();
void handleAlertsPage();
void handleSaveAlerts();
void handleUpdateTargetLists();

struct ModeStatus {
  bool known = false;
  bool enabled = false;
};

struct QuickActionSlotConfig {
  bool enabled = false;
  bool useSudo = false;
  String label = "";
  String command = "";
};

void readActionRowsFromForm(const char* prefix, QuickActionSlotConfig* slots, uint8_t count);

static inline const char* storageOpenMode(const char* mode) {
  if (strcmp(mode, "rb") == 0) return FILE_READ;
  if (strcmp(mode, "wb") == 0) return FILE_WRITE;
  if (strcmp(mode, "ab") == 0) return FILE_APPEND;
  return mode;
}

static fs::FS& activeStorageFS() {
#if DISPLAY_BACKEND_IS_WS_RGB_800_480
  if (rgbFlashMounted) return LittleFS;
#endif
#if (DISPLAY_BACKEND_IS_WS_RGB_800_480 && WS8048_USE_SD_MMC) || (DISPLAY_BACKEND_IS_WS_TOUCH_LCD_2_8 && WS28_USE_SD_MMC)
  return SD_MMC;
#else
  return SD;
#endif
}

File storageOpen(const char* path, const char* mode = FILE_READ) {
  return activeStorageFS().open(path, storageOpenMode(mode));
}

bool storageExists(const char* path) {
  return activeStorageFS().exists(path);
}

bool storageRemove(const char* path) {
  return !storageExists(path) || activeStorageFS().remove(path);
}

bool storageMkdir(const char* path) {
  return storageExists(path) || activeStorageFS().mkdir(path);
}

bool storageRename(const char* fromPath, const char* toPath) {
  return activeStorageFS().rename(fromPath, toPath);
}

bool storageRmdir(const char* path) {
  return activeStorageFS().rmdir(path);
}

static const char* DEFAULT_TZ_RULE = "CET-1CEST,M3.5.0/2,M10.5.0/3";
static const char* TARGET_LIST_BASE_URL_DEFAULT = "https://w0chp.radio/digital-radio-lists/";
static const char* TARGET_LIST_DMR_PATH_DEFAULT = "brandmeister-talkgroups/";
static const char* TARGET_LIST_DSTAR_PATH_DEFAULT = "xlx-reflectors/";
static const char* TARGET_LIST_YSF_PATH_DEFAULT = "ysf-reflectors/";
static const char* TARGET_LIST_P25_PATH_DEFAULT = "p25-reflectors/";
static const char* TARGET_LIST_NXDN_PATH_DEFAULT = "nxdn-reflectors/";
static const uint8_t QUICK_ACTION_SLOT_COUNT = 4;
static const uint8_t SVXLINK_ACTION_SLOT_COUNT = 4;
static const uint8_t DVSWITCH_ACTION_SLOT_COUNT = 4;
static const uint16_t APRS_REFRESH_MINUTES_DEFAULT = 30;
static const uint16_t APRS_REFRESH_MINUTES_MIN = 10;
static const uint16_t APRS_REFRESH_MINUTES_MAX = 1440;
static const uint16_t APRS_RANGE_KM_DEFAULT = 50;
static const uint16_t APRS_RANGE_KM_MIN = 1;
static const uint16_t APRS_RANGE_KM_MAX = 999;
static const uint8_t APRS_NEARBY_MAX = MMDVM_ESP32_DRAM_SAVER ? 8 : 12;
static const unsigned long APRS_MIN_REQUEST_GAP_MS = 5UL * 60UL * 1000UL;
static const unsigned long APRS_MIN_RETRY_MS = 5UL * 60UL * 1000UL;
static const unsigned long APRS_MAX_RETRY_MS = 2UL * 60UL * 60UL * 1000UL;
static const unsigned long APRS_RATE_LIMIT_BACKOFF_MS = 60UL * 60UL * 1000UL;
static const uint16_t HAMQSL_REFRESH_MINUTES_DEFAULT = 60;
static const uint16_t HAMQSL_REFRESH_MINUTES_MIN = 60;
static const uint16_t HAMQSL_REFRESH_MINUTES_MAX = 1440;
static const char* HAMQSL_SOLAR_XML_URL_DEFAULT = "https://www.hamqsl.com/solarxml.php";
static const uint16_t SCREEN_MIRROR_PORT_DEFAULT = 81;
static const uint16_t SCREEN_MIRROR_PORT_MIN = 1;
static const uint16_t SCREEN_MIRROR_PORT_MAX = 65535;
static const uint16_t SCREEN_MIRROR_FRAME_WIDTH_DEFAULT = 320;
static const uint16_t SCREEN_MIRROR_FRAME_HEIGHT_DEFAULT = 240;
static const uint16_t SCREEN_MIRROR_FRAME_WIDTH_MIN = 80;
static const uint16_t SCREEN_MIRROR_FRAME_HEIGHT_MIN = 60;
static const uint16_t SCREEN_MIRROR_FRAME_WIDTH_MAX = 1024;
static const uint16_t SCREEN_MIRROR_FRAME_HEIGHT_MAX = 768;
static const uint16_t SCREEN_MIRROR_MAX_JPEG_KB_DEFAULT = 300;
static const uint16_t SCREEN_MIRROR_MAX_JPEG_KB_MIN = 32;
static const uint16_t SCREEN_MIRROR_MAX_JPEG_KB_MAX = 768;
static const uint16_t SCREEN_MIRROR_REFRESH_MS_DEFAULT = 1000;
static const uint16_t SCREEN_MIRROR_REFRESH_MS_MIN = 250;
static const uint16_t SCREEN_MIRROR_REFRESH_MS_MAX = 10000;
static const uint16_t ADSB_REFRESH_SECONDS_DEFAULT = 10;
static const uint16_t ADSB_REFRESH_SECONDS_MIN = 5;
static const uint16_t ADSB_REFRESH_SECONDS_MAX = 600;
static const uint16_t ADSB_RANGE_KM_DEFAULT = 150;
static const uint16_t ADSB_RANGE_KM_MIN = 1;
static const uint16_t ADSB_RANGE_KM_MAX = 999;
static const uint8_t ADSB_AIRCRAFT_MAX = MMDVM_ESP32_DRAM_SAVER ? 10 : 16;
static const char* ADSB_AIRCRAFT_PATH_DEFAULT = "/dump1090-fa/data/aircraft.json";
static const char* ADSB_LOGO_DIR = "/adsb";
static const char* ADSB_AIRLINES_DAT_PATH = "/adsb/airlines.dat";
static const uint8_t ADSB_AIRLINE_LOOKUP_CACHE_SIZE = 16;
static const uint16_t ALERT_REFRESH_MINUTES_DEFAULT = 60;
static const uint16_t ALERT_REFRESH_MINUTES_MIN = 60;
static const uint16_t ALERT_REFRESH_MINUTES_MAX = 1440;
static const unsigned long ALERT_TOAST_VISIBLE_MS = 25000UL;
#if MMDVM_ENABLE_AUTOBAHN_TRAFFIC
static const char* TRAFFIC_API_HOST = "verkehr.autobahn.de";
static const char* TRAFFIC_API_BASE_URL = "https://verkehr.autobahn.de/o/autobahn/";
static const char* TRAFFIC_DEFAULT_ROADS = "A3;A5;A45;A66";
static const uint16_t TRAFFIC_REFRESH_MINUTES_DEFAULT = 5;
static const uint16_t TRAFFIC_REFRESH_MINUTES_MIN = 1;
static const uint16_t TRAFFIC_REFRESH_MINUTES_MAX = 120;
static const uint16_t TRAFFIC_RADIUS_KM_DEFAULT = 120;
static const uint16_t TRAFFIC_RADIUS_KM_MIN = 10;
static const uint16_t TRAFFIC_RADIUS_KM_MAX = 500;
static const uint8_t TRAFFIC_MAX_ROADS = 8;
static const uint8_t TRAFFIC_MAX_RESULTS = 3;
static const uint8_t TRAFFIC_CANDIDATE_SLOTS = 8;
static const uint32_t TRAFFIC_INITIAL_FETCH_DELAY_MS = 8000UL;
static const uint32_t TRAFFIC_RETRY_INTERVAL_MS = 60000UL;
#ifndef USE_DESKTOP
static const uint32_t TRAFFIC_TASK_STACK_SIZE = 8192UL;
static const uint8_t TRAFFIC_TASK_PRIORITY = 1;
static const int TRAFFIC_TASK_CORE = 1;
#endif
static const uint32_t TRAFFIC_HTTP_CONNECT_TIMEOUT_MS = 15000UL;
static const uint32_t TRAFFIC_HTTP_READ_TIMEOUT_MS = 10000UL;
#endif
static const char* NINA_DASHBOARD_BASE_URL_DEFAULT = "https://warnung.bund.de/api31/dashboard/";
static const char* NOAA_ALERTS_BASE_URL_DEFAULT = "https://api.weather.gov/alerts/active?zone=";
static const char* METEOALARM_ATOM_BASE_URL_DEFAULT = "https://feeds.meteoalarm.org/feeds/meteoalarm-legacy-atom-";
static const char* METEOALARM_EDR_LOCATIONS_BASE_URL_DEFAULT = "https://api.meteoalarm.org/edr/v1/collections/warnings/locations/";
static const char* METEOALARM_EDR_QUERY_DEFAULT = "language=de";
static const uint8_t smallFont = 1;


struct WifiProfileConfig {
  String ssid = "";
  String pass = "";
};

struct AppConfig {
  String backend;
  String wifiSsid;
  String wifiPass;
  WifiProfileConfig wifiProfiles[MAX_WIFI_PROFILES];
  uint8_t wifiRetriesPerProfile = WIFI_PROFILE_RETRY_COUNT_DEFAULT;
  String pistarHost;
  bool dvswitchEnabled = false;
  String dvswitchHost = "";
  String dvswitchLastHeardPath = "/include/lh.php";
  String dvswitchStatusPath = "/include/status.php";
  bool svxlinkEnabled = false;
  String svxlinkDashboard = "legacy";
  String svxlinkDc9vqHost = "";
  String svxlinkDl3elHost = "";
  String svxlinkSource = "url";
  String svxlinkHost = "";
  String svxlinkApiPath = "/index.php";
  String svxlinkApiToken = "";
  bool frnEnabled = false;
  String frnServer = "";
  uint16_t frnPort = 10024;
  String frnNet = "";
  String frnEmail = "";
  String frnPassword = "";
  String frnCallsignUser = "";
  String frnCountry = "";
  String frnCity = "";
  String frnDescription = "MMDVM Display monitor";
  bool aprsEnabled = false;
  String aprsApiKey = "";
  uint16_t aprsRefreshMinutes = APRS_REFRESH_MINUTES_DEFAULT;
  uint16_t aprsRangeKm = APRS_RANGE_KM_DEFAULT;
  String aprsCenterLat = "";
  String aprsCenterLon = "";
  String startPageAfterBoot = "mmdvm_live";
  String deviceCallsign = "";
  String themeColor = "#35C2FF";
  uint32_t refreshMs = 1500;
  uint32_t callsignHoldMs = 12000;
  bool scrollingTextEnabled = true;
  bool apiUtcToLocalTime = true;
  String timezoneTz = DEFAULT_TZ_RULE;
  uint8_t brightness = 220;
  bool flipScreen = false;
  bool desktopCursorVisible = false;
  bool screensaverEnabled = true;
  bool wxscreensaverEnabled = false; /* DL3EL */
  uint32_t screensaverTimeoutMs = 240000;
  uint8_t screensaverDimBrightness = 25;
  bool weatherEnabled = false;
  uint16_t weatherRefreshMinutes = 10;
  String weatherLat = "";
  String weatherLon = "";
  String weatherApiKey = "";
#if MMDVM_ENABLE_AUTOBAHN_TRAFFIC
  bool trafficEnabled = false;
  uint16_t trafficRefreshMinutes = TRAFFIC_REFRESH_MINUTES_DEFAULT;
  uint16_t trafficRadiusKm = TRAFFIC_RADIUS_KM_DEFAULT;
  String trafficLocationSource = "auto";
  String trafficLat = "";
  String trafficLon = "";
  String trafficRoads = TRAFFIC_DEFAULT_ROADS;
#endif
  bool hamqslEnabled = false;
  uint16_t hamqslRefreshMinutes = HAMQSL_REFRESH_MINUTES_DEFAULT;
  String hamqslUrl = HAMQSL_SOLAR_XML_URL_DEFAULT;
  bool screenMirrorEnabled = false;
  uint16_t screenMirrorPort = SCREEN_MIRROR_PORT_DEFAULT;
  uint16_t screenMirrorFrameWidth = SCREEN_MIRROR_FRAME_WIDTH_DEFAULT;
  uint16_t screenMirrorFrameHeight = SCREEN_MIRROR_FRAME_HEIGHT_DEFAULT;
  uint16_t screenMirrorMaxJpegKb = SCREEN_MIRROR_MAX_JPEG_KB_DEFAULT;
  uint16_t screenMirrorRefreshMs = SCREEN_MIRROR_REFRESH_MS_DEFAULT;
  bool adsbEnabled = false;
  String adsbHost = "";
  String adsbPath = ADSB_AIRCRAFT_PATH_DEFAULT;
  uint16_t adsbRefreshSeconds = ADSB_REFRESH_SECONDS_DEFAULT;
  uint16_t adsbRangeKm = ADSB_RANGE_KM_DEFAULT;
  String adsbCenterLat = "";
  String adsbCenterLon = "";
  bool katwarnEnabled = false;
  String katwarnLocationId = "";
  String ninaDashboardBaseUrl = NINA_DASHBOARD_BASE_URL_DEFAULT;
  bool noaaEnabled = false;
  String noaaZone = "";
  String noaaAlertsBaseUrl = NOAA_ALERTS_BASE_URL_DEFAULT;
  bool meteoalarmEnabled = false;
  String meteoalarmFeed = "germany";
  String meteoalarmAtomBaseUrl = METEOALARM_ATOM_BASE_URL_DEFAULT;
  String meteoalarmMode = "edr";
  String meteoalarmCountryCode = "DE";
  String meteoalarmEdrBaseUrl = METEOALARM_EDR_LOCATIONS_BASE_URL_DEFAULT;
  String meteoalarmEdrQuery = METEOALARM_EDR_QUERY_DEFAULT;
  String meteoalarmApiToken = "";
  bool meteoalarmFilterByCoordinates = true;
  uint16_t alertRefreshMinutes = ALERT_REFRESH_MINUTES_DEFAULT;
  bool radioIdLookupEnabled = true;
  String radioIdUsersApiBase = "https://radioid.net/api/users?callsign=";
  bool targetListLookupEnabled = true;
  String targetListBaseUrl = "https://w0chp.radio/digital-radio-lists/";
  String targetListDmrUrl = "";
  String targetListDstarUrl = "";
  String targetListYsfUrl = "";
  String targetListP25Url = "";
  String targetListNxdnUrl = "";
  bool touchModeSshEnabled = false;
  String pistarSshUser = "pi-star";
  String pistarSshPass = "";
  uint16_t pistarSshPort = 22;
  bool svxlinkSshEnabled = false;
  String svxlinkSshUser = "svxlink";
  String svxlinkSshPass = "";
  uint16_t svxlinkSshPort = 22;
  bool dvswitchSshEnabled = false;
  String dvswitchSshUser = "root";
  String dvswitchSshPass = "";
  uint16_t dvswitchSshPort = 22;
  String dvswitchSwitchScript = "/opt/MMDVM_Bridge/dvswitch.sh";
  QuickActionSlotConfig quickActions[QUICK_ACTION_SLOT_COUNT];
  QuickActionSlotConfig svxlinkActions[SVXLINK_ACTION_SLOT_COUNT];
  QuickActionSlotConfig dvswitchActions[DVSWITCH_ACTION_SLOT_COUNT];
} cfg;

static const uint8_t WEATHER_FORECAST_DAYS = 3;

struct WeatherForecastDay {
  bool valid = false;
  String date = "";
  String dayLabel = "";
  String icon = "";
  String summary = "";
  float tempMinC = 0.0f;
  float tempMaxC = 0.0f;
  int popPercent = 0;
  int sampleScore = 999;
};

struct WeatherState {
  bool valid = false;
  bool fetchInProgress = false;
  float tempC = 0.0f;
  float feelsLikeC = 0.0f;
  float tempMinC = 0.0f;
  float tempMaxC = 0.0f;
  float windSpeedMs = 0.0f;
  int windDeg = 0;
  int humidity = 0;
  int pressureHpa = 0;
  int visibilityM = 0;
  String icon = "";
  String summary = "";
  String description = "";
  String location = "";
  WeatherForecastDay forecast[WEATHER_FORECAST_DAYS];
  uint8_t forecastCount = 0;
  int forecastLastHttpCode = 0;
  String forecastError = "";
  unsigned long forecastLastSuccessMillis = 0;
  unsigned long lastSuccessMillis = 0;
  unsigned long lastAttemptMillis = 0;
  int lastHttpCode = 0;
} weatherState;

struct HamqslBandCondition {
  String name = "";
  String day = "";
  String night = "";
};

struct HamqslVhfCondition {
  String name = "";
  String location = "";
  String condition = "";
};

#if MMDVM_ENABLE_AUTOBAHN_TRAFFIC
struct TrafficState {
  bool valid = false;
  bool fetchInProgress = false;
  String text = "";
  String error = "";
  String locationSource = "";
  unsigned long lastAttemptMillis = 0;
  unsigned long lastSuccessMillis = 0;
  unsigned long nextAttemptMillis = 0;
  int lastHttpCode = 0;
  uint32_t generation = 1;
} trafficState;

struct TrafficTaskRequest {
  String roads;
  String locationSource;
  float lat = 0.0f;
  float lon = 0.0f;
  uint16_t radiusKm = TRAFFIC_RADIUS_KM_DEFAULT;
  uint32_t generation = 0;
  bool hasLocation = false;
#ifndef USE_DESKTOP
  IPAddress apiIp;
  bool apiIpValid = false;
#endif
};

static SemaphoreHandle_t trafficMutex = nullptr;
#ifdef USE_DESKTOP
static std::atomic<bool> trafficTaskActive{false};
static std::thread trafficDesktopThread;
#else
static volatile bool trafficTaskActive = false;
static const size_t TRAFFIC_TLS_RESERVE_BYTES = 16U * 1024U;
static uint8_t* trafficTlsReserve = nullptr;
static void releaseScreenMirrorScratchBufferForTraffic();

static bool trafficTlsReserveAcquire(const char* reason) {
  if (trafficTlsReserve) return true;
  const size_t largestBefore = heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
  trafficTlsReserve = static_cast<uint8_t*>(heap_caps_malloc(TRAFFIC_TLS_RESERVE_BYTES, MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT));
  Serial.printf("[TRAFFIC][TLS-RESERVE] arm %s: ok=%d bytes=%u heap=%u largest_before=%u largest_after=%u\n",
                reason ? reason : "", trafficTlsReserve ? 1 : 0,
                (unsigned)TRAFFIC_TLS_RESERVE_BYTES, (unsigned)ESP.getFreeHeap(),
                (unsigned)largestBefore,
                (unsigned)heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT));
  return trafficTlsReserve != nullptr;
}

static void trafficTlsReserveRelease(const char* reason) {
  if (trafficTlsReserve) {
    free(trafficTlsReserve);
    trafficTlsReserve = nullptr;
    delay(0);
  }
  Serial.printf("[TRAFFIC][TLS-RESERVE] release %s: heap=%u largest=%u\n",
                reason ? reason : "", (unsigned)ESP.getFreeHeap(),
                (unsigned)heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT));
}

static void releaseTrafficRenderScratch() {
  if (pngLineBuffer) {
    free(pngLineBuffer);
    pngLineBuffer = nullptr;
    pngLineBufferPixels = 0;
  }
  if (pngMaskBuffer) {
    free(pngMaskBuffer);
    pngMaskBuffer = nullptr;
    pngMaskBufferBytes = 0;
  }
  releaseScreenMirrorScratchBufferForTraffic();
}

class TrafficTlsMemoryLease {
public:
  TrafficTlsMemoryLease() {
    releaseTrafficRenderScratch();
    trafficTlsReserveRelease("before handshake");
    delay(2);
  }
  ~TrafficTlsMemoryLease() {
    delay(10);
    trafficTlsReserveAcquire("after handshake");
  }
};

static volatile unsigned long trafficNetworkCooldownUntil = 0;
static bool trafficNetworkReadyForOtherClients(uint32_t timeoutMs = NETWORK_LOCK_TIMEOUT_MS);
#endif
static TaskHandle_t trafficTaskHandle = nullptr;
static bool trafficResultReady = false;
static bool trafficPendingSuccess = false;
static int trafficPendingHttpCode = 0;
static uint32_t trafficPendingGeneration = 0;
static String trafficPendingText;
static String trafficPendingError;
static String trafficPendingLocationSource;
static unsigned long lastTrafficFooterFrameMs = 0;
#endif

struct HamqslState {
  bool valid = false;
  bool fetchInProgress = false;
  String updated = "";
  String solarFlux = "";
  String sunspots = "";
  String aIndex = "";
  String kIndex = "";
  String xray = "";
  String geomagField = "";
  String signalNoise = "";
  String solarWind = "";
  String magneticField = "";
  String aurora = "";
  String auroraLatitude = "";
  String muf = "";
  String fof2 = "";
  HamqslBandCondition hfBands[4];
  uint8_t hfBandCount = 0;
  HamqslVhfCondition vhfConditions[6];
  uint8_t vhfConditionCount = 0;
  String error = "";
  unsigned long lastSuccessMillis = 0;
  unsigned long lastAttemptMillis = 0;
  int lastHttpCode = 0;
} hamqslState;

struct AdsbAircraftRecord {
  bool valid = false;
  String hex = "";
  String flight = "";
  String squawk = "";
  float lat = 0.0f;
  float lon = 0.0f;
  float distanceKm = 0.0f;
  bool altitudeValid = false;
  int altitudeFt = 0;
  bool speedValid = false;
  float speedKt = 0.0f;
  bool trackValid = false;
  int trackDeg = 0;
  float seenSec = 0.0f;
};

struct AdsbState {
  bool valid = false;
  bool fetchInProgress = false;
  String error = "";
  uint32_t messages = 0;
  uint16_t totalAircraft = 0;
  uint16_t positionAircraft = 0;
  unsigned long lastSuccessMillis = 0;
  unsigned long lastAttemptMillis = 0;
  int lastHttpCode = 0;
  AdsbAircraftRecord aircraft[ADSB_AIRCRAFT_MAX];
  uint8_t aircraftCount = 0;
} adsbState;

struct AdsbAirlineLookupCacheEntry {
  bool valid = false;
  String icao = "";
  String iata = "";
};

AdsbAirlineLookupCacheEntry adsbAirlineLookupCache[ADSB_AIRLINE_LOOKUP_CACHE_SIZE];
uint8_t adsbAirlineLookupCacheNext = 0;

struct AlertToastState {
  bool valid = false;
  bool fetchInProgress = false;
  bool visible = false;
  String source = "";
  String id = "";
  String lastShownId = "";
  String title = "";
  String detail = "";
  String severity = "";
  String error = "";
  unsigned long lastSuccessMillis = 0;
  unsigned long lastAttemptMillis = 0;
  unsigned long visibleUntilMillis = 0;
  int lastHttpCode = 0;
} alertToastState;


struct AprsNearbyRecord {
  bool valid = false;
  String callsign = "";
  String symbol = "";
  float lat = 0.0f;
  float lng = 0.0f;
  bool speedValid = false;
  float speedKmh = 0.0f;
  bool courseValid = false;
  int courseDeg = 0;
  bool altitudeValid = false;
  float altitudeM = 0.0f;
  String comment = "";
  String status = "";
  String path = "";
  String lastSeenText = "";
  float distanceKm = 0.0f;
};

struct AprsState {
  bool valid = false;
  bool fetchInProgress = false;
  String callsign = "";
  String sourceCallsign = "";
  String dstCallsign = "";
  String symbol = "";
  float lat = 0.0f;
  float lng = 0.0f;
  bool speedValid = false;
  float speedKmh = 0.0f;
  bool courseValid = false;
  int courseDeg = 0;
  bool altitudeValid = false;
  float altitudeM = 0.0f;
  String comment = "";
  String path = "";
  String status = "";
  String lastSeenText = "";
  String error = "";
  String failCode = "";
  uint8_t consecutiveFailures = 0;
  unsigned long lastSuccessMillis = 0;
  unsigned long lastAttemptMillis = 0;
  unsigned long nextAllowedAttemptMillis = 0;
  int lastHttpCode = 0;
  AprsNearbyRecord nearby[APRS_NEARBY_MAX];
  uint8_t nearbyCount = 0;
  bool nearbyValid = false;
  String nearbyError = "";
} aprsState;

void aprsInsertNearbySorted(const AprsNearbyRecord& rec);
bool aprsRecordFromJsonEntry(JsonObject entry, AprsNearbyRecord& rec);
void aprsApplyPrimaryRecord(const AprsNearbyRecord& rec, JsonObject entry, const String& sourceCallsign);
String aprsNearbyDetail(const AprsNearbyRecord& rec);
#if DISPLAY_BACKEND_IS_DESKTOP
static bool desktopAprsRecordFromRawObject(const std::string& entry, AprsNearbyRecord& rec);
#endif

static const char* RADIOID_USERS_API_BASE_DEFAULT = "https://radioid.net/api/users?callsign=";
static const int RADIOID_LOOKUP_CACHE_SIZE = MMDVM_ESP32_DRAM_SAVER ? 4 : 8;
static const unsigned long RADIOID_LOOKUP_TTL_MS = 24UL * 60UL * 60UL * 1000UL;
static const unsigned long RADIOID_LOOKUP_RETRY_MS = 15UL * 60UL * 1000UL;
static const unsigned long RADIOID_LOOKUP_MIN_INTERVAL_MS = 1500UL;

struct RadioIdLookupCacheEntry {
  String callsign = "";
  String name = "";
  String country = "";
  String city = "";
  String state = "";
  bool valid = false;
  bool found = false;
  unsigned long lastFetchMillis = 0;
};

RadioIdLookupCacheEntry radioIdLookupCache[RADIOID_LOOKUP_CACHE_SIZE];
int radioIdLookupCacheWriteIndex = 0;
unsigned long lastRadioIdLookupMillis = 0;
String pendingRadioIdLookupCallsign = "";
String lastRadioIdLookupSignature = "";

struct TargetNameLookupCacheEntry {
  String mode = "";
  String target = "";
  String name = "";
  bool valid = false;
  bool found = false;
  unsigned long lastFetchMillis = 0;
};

TargetNameLookupCacheEntry targetNameLookupCache[TARGET_LIST_LOOKUP_CACHE_SIZE];
int targetNameLookupCacheWriteIndex = 0;
unsigned long lastTargetListDownloadMillis = 0;
unsigned long lastTargetListDownloadFailureMillis = 0;
uint8_t targetListDownloadIndex = 0;
bool targetListForceUpdateRequested = false;
bool targetListBootUpdateFinished = false;

struct SvxlinkModuleState {
  String name = "";
  bool active = false;
};

static const uint8_t SVXLINK_MAX_LOGICS = 6;
static const uint8_t SVXLINK_MAX_MODULES = 8;
String svxlinkCallsign = "";
String svxlinkNetworkName = "";
String svxlinkRadioStatus = "";
String svxlinkReflectorStatus = "";
String svxlinkModeText = "";
String svxlinkDefaultTg = "";
String svxlinkActiveTg = "";
String svxlinkMonitorTgs = "";
String svxlinkLastReboot = "";
String svxlinkSystemText = "";
String svxlinkLogics[SVXLINK_MAX_LOGICS];

/* DL3EL */
String  svxlinkLat = "";
String  svxlinkLon = "";

bool useWeatherAsScreensaver = true; 
/* DL3EL */

uint8_t svxlinkLogicCount = 0;
SvxlinkModuleState svxlinkModules[SVXLINK_MAX_MODULES];
uint8_t svxlinkModuleCount = 0;
unsigned long svxlinkLastSuccessMillis = 0;

struct Theme {
  uint16_t bg;
  uint16_t panel;
  uint16_t panel2;
  uint16_t border;
  uint16_t text;
  uint16_t subtext;
  uint16_t accent;
  uint16_t good;
  uint16_t warn;
  uint16_t bad;
  uint16_t live;
  uint16_t rx;
  uint16_t tx;
  uint16_t tabIdle;
  uint16_t tabActive;
} theme;

ModeStatus modeDMR, modeDSTAR, modeYSF, modeP25, modeNXDN, modePOCSAG;

enum Page {
  PAGE_LIVE = 0,
  PAGE_LAST = 1,
  PAGE_STATUS = 2,
  PAGE_AP = 3,
  PAGE_INFO = 4,
  PAGE_ABOUT = 5
};

enum WatchSource {
  WATCH_MMDVM = 0,
  WATCH_SVXLINK = 1,
  WATCH_APRS = 2,
  WATCH_WEATHER = 3,
  WATCH_HAMQSL = 4,
  WATCH_ADSB = 5,
  WATCH_SCREEN_MIRROR = 6,
  WATCH_DVSWITCH = 7,
  WATCH_FRN = 8
};

#if MMDVM_CYD_BUTTON_NAV
struct CydButtonView {
  WatchSource source;
  Page page;
  bool selectSource;
};

static const CydButtonView CYD_BUTTON_VIEWS[] = {
  { WATCH_SVXLINK, PAGE_LIVE, true },
  { WATCH_WEATHER, PAGE_LAST, true },
  { WATCH_HAMQSL, PAGE_LIVE, true },
  { WATCH_SVXLINK, PAGE_LAST, true },
  { WATCH_APRS, PAGE_LAST, true },
  { WATCH_MMDVM, PAGE_INFO, false },
  { WATCH_MMDVM, PAGE_STATUS, false },
  { WATCH_MMDVM, PAGE_AP, false }
};
static const uint8_t CYD_BUTTON_VIEW_COUNT = sizeof(CYD_BUTTON_VIEWS) / sizeof(CYD_BUTTON_VIEWS[0]);
#endif

#if MMDVM_CYD_BUTTON_NAV || MMDVM_CYD_DEEP_SLEEP
static const uint8_t CYD_BOOT_BUTTON_PIN = 0;
static const uint32_t CYD_BUTTON_DEBOUNCE_MS = 30UL;
static const uint32_t CYD_BUTTON_LONG_PRESS_MS = 3000UL;
static const uint8_t CYD_BUTTON_ACTION_QUEUE_SIZE = 16;
static const uint8_t CYD_BUTTON_ACTION_LONG_PRESS = 2;
static const uint32_t CYD_RGB_WIFI_TOGGLE_MS = 1000UL;
static const uint32_t CYD_RGB_WIFI_CONNECTED_PULSE_MS = 200UL;
static const uint32_t CYD_RGB_WIFI_CONNECTED_PAUSE_MS = 9000UL;
static const uint64_t CYD_SLEEP_LED_PERIOD_US = 2000000ULL;
static const uint32_t CYD_SLEEP_LED_PULSE_MS = 200UL;
static const uint8_t CYD_RGB_LED_ON = 1;
#if MMDVM_CYD_BUTTON_NAV
static const uint8_t CYD_BUTTON_ACTION_SHORT_CLICK = 1;
uint8_t cydButtonViewIndex = CYD_BUTTON_VIEW_COUNT - 1;
#endif
portMUX_TYPE cydButtonEventMux = portMUX_INITIALIZER_UNLOCKED;
volatile uint8_t cydButtonActionQueue[CYD_BUTTON_ACTION_QUEUE_SIZE] = {};
volatile uint8_t cydButtonActionHead = 0;
volatile uint8_t cydButtonActionTail = 0;
volatile bool cydButtonActionQueueOverflow = false;
volatile bool cydButtonIsrPressed = false;
volatile bool cydButtonIsrLongPressHandled = false;
volatile uint32_t cydButtonIsrPressedAt = 0;
volatile uint32_t cydButtonIsrLastEdgeAt = 0;
static const uint8_t CYD_RGB_LED_RED_PIN = 4;
static const uint8_t CYD_RGB_LED_GREEN_PIN = 16;
static const uint8_t CYD_RGB_LED_BLUE_PIN = 17;
static const uint32_t CYD_RGB_LED_TOGGLE_MS = 180UL;
uint8_t cydRgbLedTogglesRemaining = 0;
uint32_t cydRgbLedNextToggleAt = 0;
bool cydRgbLedIsOn = false;
uint32_t cydRgbWifiNextToggleAt = 0;
bool cydRgbWifiIsOn = true;
bool cydRgbWifiStatusKnown = false;
bool cydRgbWifiWasConnected = false;
uint8_t cydRgbLastRed = 255;
uint8_t cydRgbLastGreen = 255;
uint8_t cydRgbLastBlue = 255;

static void cydRgbLedWrite(uint8_t red, uint8_t green, uint8_t blue) {
  digitalWrite(CYD_RGB_LED_RED_PIN, red ? LOW : HIGH);
  digitalWrite(CYD_RGB_LED_GREEN_PIN, green ? LOW : HIGH);
  digitalWrite(CYD_RGB_LED_BLUE_PIN, blue ? LOW : HIGH);
}

static void cydRgbLedSet(uint8_t red, uint8_t green, uint8_t blue) {
  if (red == cydRgbLastRed && green == cydRgbLastGreen && blue == cydRgbLastBlue) return;
  cydRgbLedWrite(red, green, blue);
  cydRgbLastRed = red;
  cydRgbLastGreen = green;
  cydRgbLastBlue = blue;
}

void applyBrightness();

void startCydHeardStationBlink() {
  cydRgbLedTogglesRemaining = 6;
  cydRgbLedNextToggleAt = millis();
  cydRgbLedIsOn = false;
}

void serviceCydRgbLed() {
  const uint32_t now = millis();
  const bool wifiConnected = WiFi.status() == WL_CONNECTED;
  if (!cydRgbWifiStatusKnown || wifiConnected != cydRgbWifiWasConnected) {
    cydRgbWifiStatusKnown = true;
    cydRgbWifiWasConnected = wifiConnected;
    cydRgbWifiIsOn = true;
    cydRgbWifiNextToggleAt = now + (wifiConnected
      ? CYD_RGB_WIFI_CONNECTED_PULSE_MS
      : CYD_RGB_WIFI_TOGGLE_MS);
  }

  if (cydRgbLedTogglesRemaining) {
    if ((int32_t)(now - cydRgbLedNextToggleAt) >= 0) {
      cydRgbLedIsOn = !cydRgbLedIsOn;
      cydRgbLedSet(0, cydRgbLedIsOn ? CYD_RGB_LED_ON : 0, 0);
      cydRgbLedTogglesRemaining--;
      if (cydRgbLedTogglesRemaining) cydRgbLedNextToggleAt = now + CYD_RGB_LED_TOGGLE_MS;
    }
    return;
  }

  if ((int32_t)(now - cydRgbWifiNextToggleAt) >= 0) {
    cydRgbWifiIsOn = !cydRgbWifiIsOn;
    cydRgbWifiNextToggleAt = now + (wifiConnected
      ? (cydRgbWifiIsOn ? CYD_RGB_WIFI_CONNECTED_PULSE_MS : CYD_RGB_WIFI_CONNECTED_PAUSE_MS)
      : CYD_RGB_WIFI_TOGGLE_MS);
  }
  if (wifiConnected) {
    cydRgbLedSet(0, cydRgbWifiIsOn ? CYD_RGB_LED_ON : 0, 0);
  } else {
    cydRgbLedSet(cydRgbWifiIsOn ? CYD_RGB_LED_ON : 0, 0, 0);
  }
}

void enterCydDeepSleep() {
  if (TFT_BL >= 0) {
    analogWrite(TFT_BL, 0);
    gpio_hold_en((gpio_num_t)TFT_BL);
  }
  cydRgbLedWrite(0, 0, 0);
  cydRgbLastRed = 0;
  cydRgbLastGreen = 0;
  cydRgbLastBlue = 0;

  while (digitalRead(CYD_BOOT_BUTTON_PIN) == LOW) delay(10);
  delay(CYD_BUTTON_DEBOUNCE_MS);

  rtc_gpio_init((gpio_num_t)CYD_BOOT_BUTTON_PIN);
  rtc_gpio_set_direction((gpio_num_t)CYD_BOOT_BUTTON_PIN, RTC_GPIO_MODE_INPUT_ONLY);
  rtc_gpio_pullup_en((gpio_num_t)CYD_BOOT_BUTTON_PIN);
  rtc_gpio_pulldown_dis((gpio_num_t)CYD_BOOT_BUTTON_PIN);
  const esp_err_t wakeupResult = esp_sleep_enable_ext0_wakeup((gpio_num_t)CYD_BOOT_BUTTON_PIN, 0);
  if (wakeupResult != ESP_OK) {
    Serial.printf("[ERROR][CYD] Could not configure BOOT-button wakeup: %d\n", (int)wakeupResult);
    gpio_deep_sleep_hold_dis();
    if (TFT_BL >= 0) gpio_hold_dis((gpio_num_t)TFT_BL);
    pinMode(CYD_BOOT_BUTTON_PIN, INPUT_PULLUP);
    cydRgbLastRed = 255;
    cydRgbLastGreen = 255;
    cydRgbLastBlue = 255;
    applyBrightness();
    return;
  }

  const esp_err_t timerWakeupResult = esp_sleep_enable_timer_wakeup(CYD_SLEEP_LED_PERIOD_US);
  if (timerWakeupResult != ESP_OK) {
    Serial.printf("[WARN][CYD] Could not configure blue LED timer wakeup: %d\n", (int)timerWakeupResult);
  }

  esp_err_t rtcHoldResult = rtc_gpio_init((gpio_num_t)CYD_RGB_LED_RED_PIN);
  if (rtcHoldResult == ESP_OK) {
    rtcHoldResult = rtc_gpio_set_direction((gpio_num_t)CYD_RGB_LED_RED_PIN, RTC_GPIO_MODE_OUTPUT_ONLY);
  }
  if (rtcHoldResult == ESP_OK) {
    rtcHoldResult = rtc_gpio_set_level((gpio_num_t)CYD_RGB_LED_RED_PIN, 1);
  }
  if (rtcHoldResult == ESP_OK) {
    rtcHoldResult = rtc_gpio_hold_en((gpio_num_t)CYD_RGB_LED_RED_PIN);
  }
  if (rtcHoldResult != ESP_OK) {
    Serial.printf("[ERROR][CYD] Could not configure red LED off for deep sleep: %d\n", (int)rtcHoldResult);
    gpio_hold_en((gpio_num_t)CYD_RGB_LED_RED_PIN);
  }
  pinMode(CYD_RGB_LED_GREEN_PIN, INPUT_PULLUP);
  digitalWrite(CYD_RGB_LED_BLUE_PIN, HIGH);
  const esp_err_t greenHoldResult = gpio_hold_en((gpio_num_t)CYD_RGB_LED_GREEN_PIN);
  const esp_err_t blueHoldResult = gpio_hold_en((gpio_num_t)CYD_RGB_LED_BLUE_PIN);
  if (greenHoldResult != ESP_OK) {
    Serial.printf("[ERROR][CYD] Could not hold green LED off during deep sleep: %d\n", (int)greenHoldResult);
  }
  if (blueHoldResult != ESP_OK) {
    Serial.printf("[ERROR][CYD] Could not hold blue LED off during deep sleep: %d\n", (int)blueHoldResult);
  }
  gpio_deep_sleep_hold_en();
  Serial.printf("[INFO][CYD] LED levels before sleep (red/green/blue): %d/%d/%d; hold results green/blue: %d/%d\n",
                gpio_get_level((gpio_num_t)CYD_RGB_LED_RED_PIN),
                gpio_get_level((gpio_num_t)CYD_RGB_LED_GREEN_PIN),
                gpio_get_level((gpio_num_t)CYD_RGB_LED_BLUE_PIN),
                (int)greenHoldResult, (int)blueHoldResult);
  Serial.println("[INFO][CYD] Entering deep sleep; hold BOOT for 3 seconds to wake.");
  Serial.flush();
  esp_deep_sleep_start();
}

bool prepareCydDeepSleepWake() {
  const esp_sleep_wakeup_cause_t wakeupCause = esp_sleep_get_wakeup_cause();
  if (wakeupCause == ESP_SLEEP_WAKEUP_TIMER &&
      digitalRead(CYD_BOOT_BUTTON_PIN) != LOW) {
    cydRgbLedSet(0, 0, CYD_RGB_LED_ON);
    delay(CYD_SLEEP_LED_PULSE_MS);
    if (digitalRead(CYD_BOOT_BUTTON_PIN) != LOW) {
      cydRgbLedWrite(0, 0, 0);
      cydRgbLastRed = 0;
      cydRgbLastGreen = 0;
      cydRgbLastBlue = 0;
      enterCydDeepSleep();
      return false;
    }
  }
  if (wakeupCause != ESP_SLEEP_WAKEUP_EXT0 &&
      !(wakeupCause == ESP_SLEEP_WAKEUP_TIMER &&
        digitalRead(CYD_BOOT_BUTTON_PIN) == LOW)) return false;

  cydRgbLedSet(0, 0, CYD_RGB_LED_ON);
  const uint32_t pressedAt = millis();
  while (digitalRead(CYD_BOOT_BUTTON_PIN) == LOW &&
         millis() - pressedAt < CYD_BUTTON_LONG_PRESS_MS) {
    delay(10);
  }

  if (millis() - pressedAt < CYD_BUTTON_LONG_PRESS_MS) {
    enterCydDeepSleep();
    return false;
  }
  return true;
}

void notifyCydNewHeardStation(const String& previous, const String& current) {
  String previousCallsign = previous;
  String currentCallsign = current;
  previousCallsign.trim();
  currentCallsign.trim();
  previousCallsign.toUpperCase();
  currentCallsign.toUpperCase();
  if (previousCallsign.length() && currentCallsign.length() && previousCallsign != currentCallsign) {
    startCydHeardStationBlink();
  }
}
#else
void notifyCydNewHeardStation(const String& previous, const String& current) {
  (void)previous;
  (void)current;
}
#endif

enum LastHeardFilter {
  LAST_HEARD_FILTER_ALL = 0,
  LAST_HEARD_FILTER_DMR,
  LAST_HEARD_FILTER_DSTAR,
  LAST_HEARD_FILTER_YSF,
  LAST_HEARD_FILTER_P25,
  LAST_HEARD_FILTER_NXDN,
  LAST_HEARD_FILTER_POCSAG
};

enum LastHeardSort {
  LAST_HEARD_SORT_NEWEST = 0,
  LAST_HEARD_SORT_CALLSIGN,
  LAST_HEARD_SORT_MODE
};

Page currentPage = PAGE_LIVE;
Page previousPage = PAGE_LIVE;
WatchSource currentWatchSource = WATCH_MMDVM;
bool watchSourcePopupOpen = false;
Page watchSourcePopupTargetPage = PAGE_LIVE;
unsigned long lastPoll = 0;
bool wifiOk = false;
bool configOkState = false;
bool setupRequired = false;
String footerText = "Booting...";
bool timeConfigured = false;
String lastError = "";
bool uiDirty = true;
bool parseHexColor(String s, uint16_t &out565);
bool footerDirty = true;
bool headerClockDirty = true;
bool lastLiveActiveState = false;
int lastRenderedPage = -1;
WatchSource lastRenderedWatchSource = WATCH_MMDVM;
bool lastDetailPopupState = false;
bool screensaverActive = false;
#if MMDVM_CYD_BUTTON_NAV || MMDVM_CYD_DEEP_SLEEP
bool cydDeepSleepWakeButtonConsumed = false;
#endif
unsigned long lastInteractionMillis = 0;
unsigned long lastScreensaverFrameMillis = 0;
unsigned long lastWifiRetryMillis = 0;
bool pendingConfigApply = false;
unsigned long pendingConfigApplyAt = 0;
bool wifiConnectInProgress = false;
unsigned long wifiConnectStartedAt = 0;
int8_t wifiConnectProfileIndex = -1;
uint8_t wifiConnectAttemptNumber = 1;
uint8_t wifiNextProfileIndex = 0;
bool wifiProfileTriedThisRound[MAX_WIFI_PROFILES] = { false };
unsigned long lastWifiStateCheck = 0;
int screensaverPosX = 16;
int screensaverPosY = 72;
int screensaverVelX = 4;
int screensaverVelY = 3;
String lastHeaderClock = "";
unsigned long lastClockCheck = 0;
bool nextFetchHeard = false;
unsigned long lastWeatherPollCheck = 0;
unsigned long lastHamqslPollCheck = 0;
unsigned long lastAdsbPollCheck = 0;
unsigned long lastAlertPollCheck = 0;
int alertPopupScrollLines = 0;
int alertPopupMaxScrollLines = 0;
int alertPopupPageStepLines = 1;
LastHeardFilter lastHeardFilter = LAST_HEARD_FILTER_ALL;
LastHeardSort lastHeardSort = LAST_HEARD_SORT_NEWEST;
int lastHeardPageIndex = 0;
static const uint8_t LAST_HEARD_ROWS_PER_PAGE = 4;
static const unsigned long SCROLL_TEXT_STEP_MS = 230UL;
bool scrollingTextActiveFrame = false;
bool scrollingTextDirty = false;
unsigned long lastScrollingTextFrameMs = 0;

void requestRedraw() {
  uiDirty = true;
}

String getDeviceCallsign();
void noteScreenActivity(bool fromTouch = false);

String resolveTargetDisplay(const HeardRecord& rec);
String resolveTargetLabel(const HeardRecord& rec);
String prettyMetricValue(const String& value, const char* suffix = nullptr, bool keepPercent = false);
String firstNonEmpty(const String& a, const String& b, const String& c = "", const String& d = "", const String& e = "", const String& f = "");
bool dvswitchFeatureEnabled();
bool isCurrentWatchDvswitch();
bool isDvswitchBackend();
String ensureLeadingSlash(const String& rawPath);
String stripTrailingSlash(const String& rawUrl);
String dvswitchUrl(const String& path);
bool fetchDvswitchData();
bool svxlinkFeatureEnabled();
bool isCurrentWatchSvxlink();
bool isSvxlinkBackend();
bool frnFeatureEnabled();
bool isCurrentWatchFrn();
bool isFrnBackend();
void frnService();
void frnResetConnection(bool immediate = true);
String frnActiveName();
void drawFrnLivePage();
void drawFrnClientsPage();
bool aprsFeatureEnabled();
bool isCurrentWatchAprs();
bool isAprsBackend();
bool weatherFeatureEnabled();
bool isCurrentWatchWeather();
bool isWeatherBackend();
bool hamqslFeatureEnabled();
bool isCurrentWatchHamqsl();
bool isHamqslBackend();
bool screenMirrorFeatureEnabled();
bool isCurrentWatchScreenMirror();
bool isScreenMirrorBackend();
bool adsbFeatureEnabled();
bool isCurrentWatchAdsb();
bool isAdsbBackend();
bool alertFeatureEnabled();
String canonicalStartPageAfterBootValue(const String& rawValue);
bool startPageAfterBootOptionsAvailable();
bool startPageAfterBootChoiceAvailable(const String& value, bool requireRuntimeReady = false);
String normalizedStartPageAfterBoot(bool requireRuntimeReady = false);
String startPageAfterBootLabel(const String& value);
void readStartPageAfterBootFromForm();
void applyStartPageAfterBoot();
void setCurrentWatchSource(WatchSource source);
void saveActiveHeardCache();
void loadActiveHeardCache();
String activeBackendHost();
String displayBackendHost();
String svxlinkApiUrl();
String aprsApiUrl(const String& callsign);
String aprsLookupCallsign();
String aprsBuildBatchCallsigns();
bool aprsConfiguredAreaCenter(float& lat, float& lng);
float aprsDistanceKm(float lat1, float lon1, float lat2, float lon2);
float aprsBearingDeg(float lat1, float lon1, float lat2, float lon2);
String aprsCompassPoint(float deg);
String aprsFormatEpoch(const String& epochText);
String aprsIconPath(const String& symbol);
bool drawAprsIcon(const String& symbol, int x, int y, uint16_t bg565);
void resetAprsState();
bool fetchAprsData(bool force = false);
void drawAprsLivePage();
void drawAprsHeardPage();
uint8_t aprsSmallTextFont();
uint8_t svxlinkSmallTextFont();
uint8_t frnSmallTextFont();
String formatApiDateTime(const struct tm& tmValue);
void resetSvxlinkState();
void parseSvxlinkStatusFromObject(JsonObject root);
bool fetchSvxlinkData();
void drawSvxlinkLivePage();
void drawSvxlinkHeardPage();
void updateSessionInfoFromRecord(const HeardRecord& rec);
void drawInfoPage();
void drawAboutPage();
String getDateText();
String getDetailedClockText();
String getLastHeardFilterLabel();
String getLastHeardSortLabel();
bool heardRecordMatchesLastHeardFilter(const HeardRecord& rec);
int buildLastHeardVisibleIndices(int* outIndices, int maxCount);
void normalizeLastHeardBrowseState();
void normalizeSvxlinkHeardBrowseState();

void setFooterText(const String& text, bool countAsScreenActivity = true) {
  if (footerText != text) {
    footerText = text;
    footerDirty = true;
    if (countAsScreenActivity) noteScreenActivity(false);
  }
}

void applyDisplaySettings();
void setScreensaverActive(bool active);
void noteUserInteraction(bool fromTouch = false);
void drawScreensaver(bool forceClear = false);
bool configLooksValid();
bool startSetupAccessPoint();
void stopSetupAccessPoint();
void beginWiFiConnectAttempt(bool stopApFirst = true);
void handleWiFiConnectProgress();
void syncTimeIfNeeded();

String weatherRequestUrl();
String weatherForecastRequestUrl();
void clearWeatherData();
bool fetchWeatherForecastData();

float lastAppliedLat = 0.0f;
float lastAppliedLon = 0.0f;
const float MIN_DISTANCE_THRESHOLD = 0.04f;

bool weatherConfigured();
#if MMDVM_ENABLE_AUTOBAHN_TRAFFIC
bool trafficFeatureEnabled();
String canonicalTrafficLocationSource(String value);
void resetTrafficState(unsigned long delayMs = TRAFFIC_INITIAL_FETCH_DELAY_MS);
void pollTrafficDataIfDue();
String trafficFooterDisplayText();
#endif
String weatherDisplayText();
String weatherIconPath();
String weatherDetailSummary();
String weatherWindText();
String weatherVisibilityText();
String weatherLastUpdatedText();
bool fetchWeatherData();
void drawWeatherLivePage();
void drawWeatherForecastPage();
void clearHamqslData();
bool hamqslConfigured();
String hamqslRequestUrl();
String hamqslLastUpdatedText();
bool fetchHamqslData();
void drawHamqslLivePage();
void drawScreenMirrorPage();
void screenMirrorBeginIfNeeded();
void screenMirrorStop();
void screenMirrorService();
bool screenMirrorHandleTouch(int x, int y);
void clearAdsbData();
String adsbNormalizePath(const String& rawPath);
String adsbAircraftUrl();
bool adsbConfiguredAreaCenter(float& lat, float& lon);
bool fetchAdsbData(bool force = false);
void drawAdsbLivePage();
void drawAdsbHeardPage();
void clearAlertToast();
bool fetchAlertData(bool force = false);
void pollAlertDataIfDue();
bool alertToastVisible();
void drawAlertToastOverlay();
bool handleWatchSourceSwipe(int dx);
bool persistConfigDocument(DynamicJsonDocument& doc, const char* path = CONFIG_FILE);
bool loadConfig();
void sendNoCacheHeaders();
void sendWebChunk(const String& chunk);
void sendWebChunk(const char* chunk);

bool applyConfigFromFile(const char* path, String* errMsg = nullptr);
void applyConfigAfterLoad();
void sendWebMessagePage(const String& title, const String& lead, const String& detail = "", bool isError = false);
void handleExportConfig();
void handleImportConfig();
void handleImportConfigUpload();
void handleFileManagerPage();
void handleFileManagerList();
void handleFileManagerDownload();
void handleFileManagerRead();
void handleFileManagerSave();
void handleFileManagerDelete();
void handleFileManagerMkdir();
void handleFileManagerRename();
void handleFileManagerUploadDone();
void handleFileManagerUploadData();

String jsonEscape(const String& s);
String formatMillisAgoBrief(unsigned long sinceMs);
String otaErrorText();
void noteApiFetchResult(bool ok, int statusCode, unsigned long latencyMs);
void noteWeatherFetchResult(bool ok, int statusCode);
void noteHamqslFetchResult(bool ok, int statusCode);
void handleHamqslPage();
void handleSaveHamqsl();
void handleAdsbPage();
void handleSaveAdsb();
void handleAlertsPage();
void handleSaveAlerts();
void showAlertToast(const String& source, const String& id, const String& title, const String& detail, const String& severity);
void handleOtaPage();
void handleOtaUpload();
void handleOtaUpdate();
String getDisplayDeviceLabel();
bool alertConfiguredCoordinates(float& lat, float& lon, String* source = nullptr);

String formatUptimeBrief() {
  unsigned long totalSeconds = millis() / 1000UL;
  unsigned long days = totalSeconds / 86400UL;
  unsigned long hours = (totalSeconds % 86400UL) / 3600UL;
  unsigned long minutes = (totalSeconds % 3600UL) / 60UL;

  if (days > 0) return String(days) + "d " + String(hours) + "h";
  if (hours > 0) return String(hours) + "h " + String(minutes) + "m";
  return String(minutes) + "m";
}

String getBuildStamp() {
  return String(__DATE__) + " " + String(__TIME__);
}

String getDisplayDeviceLabel() {
#if DISPLAY_BACKEND == DISPLAY_BACKEND_2432S028R
  #if CYD_TFT_CONTROLLER == CYD_TFT_CONTROLLER_ST7789
    return "2432S028R (ST7789)";
  #elif CYD_TFT_CONTROLLER == CYD_TFT_CONTROLLER_ILI9341
    #if CYD_ILI9341_V2
      return "2432S028R (ILI9341-2)";
    #else
      return "2432S028R (ILI9341)";
    #endif
  #else
    return "2432S028R (unknown controller)";
  #endif
#elif DISPLAY_BACKEND == DISPLAY_BACKEND_JC3248W535C
  return "JC3248W535C";
#elif DISPLAY_BACKEND_IS_SUNTON
  return "CYD8048S070C";
#elif DISPLAY_BACKEND == DISPLAY_BACKEND_WS8048S043C
  return "WS8048S043C";
#elif DISPLAY_BACKEND == DISPLAY_BACKEND_WS8048S070C
  return "WS8048S070C";
#elif DISPLAY_BACKEND == DISPLAY_BACKEND_EC8048S070C
  return "EC8048S070C";
#elif DISPLAY_BACKEND == DISPLAY_BACKEND_EC8048S070B
  return "EC8048S070B";
#elif DISPLAY_BACKEND == DISPLAY_BACKEND_EC8048S070CT
  return "EC8048S070CT";
#elif DISPLAY_BACKEND == DISPLAY_BACKEND_WSTOUCHLCD28
  return "WSTouchLCD28";
#elif DISPLAY_BACKEND == DISPLAY_BACKEND_DESKTOP_SDL2
  return "Desktop SDL2";
#else
  return "Unknown";
#endif
}

String getWifiSignalText() {
  if (!wifiOk) return "Offline";
  long rssi = WiFi.RSSI();
  if (rssi == 0) return "Connected";
  return String(rssi) + " dBm";
}

void clearWeatherData() {
  weatherState.valid = false;
  weatherState.fetchInProgress = false;
  weatherState.tempC = 0.0f;
  weatherState.feelsLikeC = 0.0f;
  weatherState.tempMinC = 0.0f;
  weatherState.tempMaxC = 0.0f;
  weatherState.windSpeedMs = 0.0f;
  weatherState.windDeg = 0;
  weatherState.humidity = 0;
  weatherState.pressureHpa = 0;
  weatherState.visibilityM = 0;
  weatherState.icon = "";
  weatherState.summary = "";
  weatherState.description = "";
  weatherState.location = "";
  weatherState.forecastCount = 0;
  for (uint8_t i = 0; i < WEATHER_FORECAST_DAYS; i++) {
    weatherState.forecast[i] = WeatherForecastDay();
  }
  weatherState.lastSuccessMillis = 0;
  weatherState.lastAttemptMillis = 0;
  weatherState.lastHttpCode = 0;
}

bool weatherConfigured() {
	/* DL3EL */
	if (svxlinkLat.length() && svxlinkLon.length()) {
		float currentLat = svxlinkLat.toFloat();
		float currentLon = svxlinkLon.toFloat();

		if (lastAppliedLat == 0.0f && lastAppliedLon == 0.0f) {
			cfg.weatherLat = svxlinkLat;
			cfg.weatherLon = svxlinkLon;
			lastAppliedLat = currentLat;
			lastAppliedLon = currentLon;
		} else {
			float diffLat = abs(currentLat - lastAppliedLat);
			float diffLon = abs(currentLon - lastAppliedLon);

			if (diffLat >= MIN_DISTANCE_THRESHOLD || diffLon >= MIN_DISTANCE_THRESHOLD) {
				cfg.weatherLat = svxlinkLat;
				cfg.weatherLon = svxlinkLon;
				lastAppliedLat = currentLat;
				lastAppliedLon = currentLon;
				weatherState.valid = false; 
				Serial.printf("[Weather] new coodinates %s %s \n",svxlinkLat,svxlinkLon);
			}
		}
	}
	/* DL3EL */

	return cfg.weatherEnabled && trimSafe(cfg.weatherLat).length() && trimSafe(cfg.weatherLon).length() && trimSafe(cfg.weatherApiKey).length();
}

String weatherRequestUrl() {
  if (!weatherConfigured()) return "";
  String url = "https://api.openweathermap.org/data/2.5/weather?lat=";
  url += trimSafe(cfg.weatherLat);
  url += "&lon=";
  url += trimSafe(cfg.weatherLon);
  url += "&units=metric&appid=";
  url += trimSafe(cfg.weatherApiKey);
  return url;
}

String weatherForecastRequestUrl() {
  if (!weatherConfigured()) return "";
  String url = "https://api.openweathermap.org/data/2.5/forecast?lat=";
  url += trimSafe(cfg.weatherLat);
  url += "&lon=";
  url += trimSafe(cfg.weatherLon);
  url += "&units=metric&cnt=32&appid=";
  url += trimSafe(cfg.weatherApiKey);
  return url;
}

String weatherDisplayText() {
  if (!weatherState.valid) return "";
  return String((int)lroundf(weatherState.tempC)) + " C";
}

String weatherIconCandidatePath(const String& icon, const String& shortCode, const char* suffix) {
  String candidate = String("/weather/") + icon + suffix + ".png";
  if (storageExists(candidate.c_str())) return candidate;
  candidate = String("/weather/") + shortCode + suffix + ".png";
  if (storageExists(candidate.c_str())) return candidate;
  return "";
}

String weatherIconPathForCodeSized(const String& iconCode, uint8_t preferredSize) {
  String icon = trimSafe(iconCode);
  if (icon.length() < 2) return "";
  String shortCode = icon.substring(0, 2);
  String candidate;

  if (preferredSize >= 64) {
    candidate = weatherIconCandidatePath(icon, shortCode, "_64");
    if (candidate.length()) return candidate;
    candidate = weatherIconCandidatePath(icon, shortCode, "_32");
    if (candidate.length()) return candidate;
    candidate = weatherIconCandidatePath(icon, shortCode, "");
    if (candidate.length()) return candidate;
    candidate = weatherIconCandidatePath(icon, shortCode, "_24");
    if (candidate.length()) return candidate;
  } else if (preferredSize >= 32) {
    candidate = weatherIconCandidatePath(icon, shortCode, "_32");
    if (candidate.length()) return candidate;
    candidate = weatherIconCandidatePath(icon, shortCode, "_64");
    if (candidate.length()) return candidate;
    candidate = weatherIconCandidatePath(icon, shortCode, "");
    if (candidate.length()) return candidate;
    candidate = weatherIconCandidatePath(icon, shortCode, "_24");
    if (candidate.length()) return candidate;
  } else {
    candidate = weatherIconCandidatePath(icon, shortCode, "");
    if (candidate.length()) return candidate;
    candidate = weatherIconCandidatePath(icon, shortCode, "_24");
    if (candidate.length()) return candidate;
    candidate = weatherIconCandidatePath(icon, shortCode, "_32");
    if (candidate.length()) return candidate;
    candidate = weatherIconCandidatePath(icon, shortCode, "_64");
    if (candidate.length()) return candidate;
  }

  return "";
}

String weatherIconPath() {
  if (!weatherState.valid) return "";
  return weatherIconPathForCodeSized(weatherState.icon, 24);
}

String weatherIconPath32() {
  if (!weatherState.valid) return "";
  return weatherIconPathForCodeSized(weatherState.icon, 32);
}

String weatherIconPathForCode(const String& iconCode, bool prefer32 = true) {
  return weatherIconPathForCodeSized(iconCode, prefer32 ? 32 : 0);
}

String weatherForecastDayLabelFromDate(const String& dateText) {
  int year = 0;
  int month = 0;
  int day = 0;
  if (sscanf(dateText.c_str(), "%d-%d-%d", &year, &month, &day) != 3) return "DAY";
  if (year < 1970 || month < 1 || month > 12 || day < 1 || day > 31) return "DAY";

  static const char* shortLabels[] = { "SUN", "MON", "TUE", "WED", "THU", "FRI", "SAT" };
  static const char* fullLabels[] = { "SUNDAY", "MONDAY", "TUESDAY", "WEDNESDAY", "THURSDAY", "FRIDAY", "SATURDAY" };
  int y = year - (month <= 2 ? 1 : 0);
  int era = (y >= 0 ? y : y - 399) / 400;
  unsigned yoe = (unsigned)(y - era * 400);
  unsigned m = (unsigned)month;
  unsigned doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + (unsigned)day - 1;
  unsigned doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
  int64_t days = (int64_t)era * 146097 + (int64_t)doe - 719468;
  int weekday = (int)((days + 4) % 7);
  if (weekday < 0) weekday += 7;

#if DISPLAY_BACKEND_IS_WS_RGB_800_480 || DISPLAY_BACKEND == DISPLAY_BACKEND_DESKTOP_SDL2
  const bool useFullDayNames = (SCREEN_W >= 480);
#else
  const bool useFullDayNames = false;
#endif
  return String(useFullDayNames ? fullLabels[weekday] : shortLabels[weekday]);
}

String weatherForecastIconPath(uint8_t index, uint8_t preferredSize = 32) {
  if (index >= weatherState.forecastCount || index >= WEATHER_FORECAST_DAYS) return "";
  return weatherIconPathForCodeSized(weatherState.forecast[index].icon, preferredSize);
}

String weatherForecastSummaryShort(const String& text) {
  String s = trimSafe(text);
  if (!s.length()) return "Forecast";
  if (s.length() > 0) s.setCharAt(0, (char)toupper((unsigned char)s.charAt(0)));
  return s;
}

String weatherDetailSummary() {
  if (!weatherState.valid) return "";
  String text = trimSafe(weatherState.description.length() ? weatherState.description : weatherState.summary);
  if (!text.length()) return "Weather updated";
  if (text.length() > 0) text.setCharAt(0, (char)toupper((unsigned char)text.charAt(0)));
  return text;
}

String weatherCompassDirectionText(int deg) {
  if (deg <= 0) return "";
  static const char* dirs[] = { "N", "NE", "E", "SE", "S", "SW", "W", "NW" };
  int index = ((deg + 22) % 360) / 45;
  return String(dirs[index]);
}

String weatherWindText() {
  if (!weatherState.valid) return "-";
  float kmh = weatherState.windSpeedMs * 3.6f;
  String text = String(kmh, kmh < 10.0f ? 1 : 0) + " km/h";
  String dir = weatherCompassDirectionText(weatherState.windDeg);
  if (dir.length()) text += " " + dir;
  return text;
}

String weatherVisibilityText() {
  if (!weatherState.valid || weatherState.visibilityM <= 0) return "-";
  if (weatherState.visibilityM >= 1000) return String(weatherState.visibilityM / 1000.0f, 1) + " km";
  return String(weatherState.visibilityM) + " m";
}

String weatherLastUpdatedText() {
  if (weatherState.fetchInProgress) return "Fetching...";
  if (weatherState.lastSuccessMillis) return formatMillisAgoBrief(weatherState.lastSuccessMillis);
  if (weatherState.lastAttemptMillis) return String("HTTP ") + String(weatherState.lastHttpCode);
  return "Waiting";
}

void clearHamqslData() {
  hamqslState = HamqslState();
}

bool hamqslConfigured() {
  return cfg.hamqslEnabled && trimSafe(cfg.hamqslUrl).length() > 0;
}

String hamqslRequestUrl() {
  if (!hamqslConfigured()) return "";
  String url = trimSafe(cfg.hamqslUrl);
  if (!url.length()) url = HAMQSL_SOLAR_XML_URL_DEFAULT;
  return url;
}

String hamqslLastUpdatedText() {
  if (hamqslState.fetchInProgress) return "Fetching...";
  if (hamqslState.lastSuccessMillis) return formatMillisAgoBrief(hamqslState.lastSuccessMillis);
  if (hamqslState.lastAttemptMillis) return hamqslState.lastHttpCode ? (String("HTTP ") + String(hamqslState.lastHttpCode)) : String("Failed");
  return "Waiting";
}

bool detailPopupOpen = false;
int selectedHeardIndex = -1;
bool modeConfirmPopupOpen = false;
String modeConfirmTargetLabel = "";
bool modeConfirmEnableRequested = false;
bool modeConfirmIsDvswitch = false;
String piStarControlUrl;
bool modeConfirmMcp = false;
bool quickActionPopupOpen = false;
bool activeQuickActionIsSvxlink = false;
bool activeQuickActionIsDvswitch = false;
bool parsingSvxlinkData = false;

bool aprsCommentPopupOpen = false;
int selectedAprsNearbyIndex = -1;
int aprsInfoPopupScrollLines = 0;
int aprsInfoPopupMaxScrollLines = 0;
int aprsInfoPopupPageStepLines = 1;

int detailInfoPopupScrollLines = 0;
int detailInfoPopupMaxScrollLines = 0;
int detailInfoPopupPageStepLines = 1;

bool adsbInfoPopupOpen = false;
int selectedAdsbAircraftIndex = -1;
int adsbInfoPopupScrollLines = 0;
int adsbInfoPopupMaxScrollLines = 0;
int adsbInfoPopupPageStepLines = 1;

TaskHandle_t modeToggleTaskHandle = nullptr;
volatile bool modeToggleTaskRunning = false;
volatile bool modeToggleTaskDone = false;
volatile bool modeToggleTaskOk = false;
volatile bool modeToggleTaskEnable = false;
volatile bool modeToggleTaskIsDvswitch = false;
char modeToggleTaskLabel[16] = {0};
char modeToggleTaskMessage[192] = {0};

struct ModeToggleTaskArgs {
  String label;
  bool enable;
  bool dvswitch;
  bool mcp;
};

TaskHandle_t quickActionTaskHandle = nullptr;
volatile bool quickActionTaskRunning = false;
volatile bool quickActionTaskDone = false;
volatile bool quickActionTaskOk = false;
char quickActionTaskLabel[32] = {0};
char quickActionTaskMessage[192] = {0};

struct QuickActionTaskArgs {
  uint8_t slot;
  bool svxlinkAction;
  bool dvswitchAction;
};

const int BRIGHT_SLIDER_X = UX(108);
const int BRIGHT_SLIDER_Y = UY(193);
const int BRIGHT_SLIDER_W = UW(150);
const int BRIGHT_SLIDER_H = UH(8);

static const uint8_t FRN_MAX_CLIENTS = MMDVM_ESP32_DRAM_SAVER ? 10 : 18;
static const uint16_t FRN_MAX_LIST_ITEMS = 512;
static const uint16_t FRN_MAX_LINE_LEN = 640;
static const unsigned long FRN_POLL_INTERVAL_MS = 35UL;
static const unsigned long FRN_RESPONSE_TIMEOUT_MS = 6000UL;
static const unsigned long FRN_LOGIN_RETRY_MS = 30UL * 60UL * 1000UL;
static const char* FRN_SYSMAN_HOST = "sysman.freeradionetwork.de";
static const uint16_t FRN_SYSMAN_PORT = 10025;
static const unsigned long FRN_SYSMAN_TIMEOUT_MS = 3000UL;
static const unsigned long FRN_RECONNECT_RETRY_MS = 10000UL;
static const unsigned long FRN_FIRST_POLL_DELAY_MS = 750UL;

#ifndef FRN_VERBOSE_LOG
#define FRN_VERBOSE_LOG 0
#endif

struct FrnClientInfo {
  String callsignUser;
  String country;
  String city;
  String bandChannel;
  String description;
  String id;
  int status = 0;
  bool muted = false;
  uint8_t clientType = 2;
};

enum FrnParserState : uint8_t {
  FRN_DISCONNECTED = 0,
  FRN_LOGIN_VERSION,
  FRN_LOGIN_ACCESS,
  FRN_READY,
  FRN_CLIENT_HEADER,
  FRN_CLIENT_LIST,
  FRN_OTHER_LIST,
  FRN_VOICE_PACKET,
  FRN_DO_TX_INDEX
};

struct FrnRuntimeState {
  bool connected = false;
  bool loggedIn = false;
  bool awaitingResponse = false;
  FrnParserState parser = FRN_DISCONNECTED;
  String statusText = "Disabled";
  String accessLevel = "";
  String serverVersion = "";
  String authMode = "configured";
  String loginPassword = "";
  String lastDisconnectPhase = "";
  String lastLoginReply = "";
  String lastPacketInfo = "";
  String lineBuffer = "";
  uint16_t activeIndex = 0;
  int listLinesRemaining = -1;
  uint16_t incomingClientCount = 0;
  uint16_t storedClientCount = 0;
  uint16_t totalClientCount = 0;
  uint16_t voiceBytesRemaining = 0;
  uint8_t voiceIndexBytes[2] = {0, 0};
  uint8_t voiceIndexCount = 0;
  unsigned long nextConnectAt = 0;
  unsigned long reconnectDelayMs = 10000UL;
  unsigned long lastIoMillis = 0;
  unsigned long lastPollMillis = 0;
  unsigned long firstPollAt = 0;
  unsigned long responseStartedMillis = 0;
  unsigned long lastVoiceMillis = 0;
  String configSignature = "";
  FrnClientInfo activeClient;
  bool activeClientValid = false;
  FrnClientInfo clients[FRN_MAX_CLIENTS];
};

FrnRuntimeState frnState;
WiFiClient frnTcp;

struct HeardRecord {
  String timeUtc;
  String mode;
  String callsign;
  String name;
  String country;
  String grid;
  String target;
  String targetName;
  String timeslot;
  String src;
  String duration;
  String loss;
  String ber;
  String rssi;
  String rxFreq;
  String txFreq;
  bool valid = false;
};

void setModeStatusIfPresent(ModeStatus& st, JsonVariantConst v);
bool modeStatusEqual(const ModeStatus& a, const ModeStatus& b);
bool allModeStatusesEqual(const ModeStatus& dmr, const ModeStatus& dstar, const ModeStatus& ysf,
                          const ModeStatus& p25, const ModeStatus& nxdn, const ModeStatus& pocsag);
void inferModeStatusesFromHeard(const HeardRecord* list, int count);
uint16_t modeColor(const ModeStatus& st, bool active);
bool sameRecord(const HeardRecord& a, const HeardRecord& b);
String liveStatusText(bool active, const HeardRecord& rec);
String normalizeDmrTimeslot(String raw);
String dmrTimeslotLabel(const HeardRecord& rec);
const HeardRecord& dmrTimeslotRecord(uint8_t slot);
bool isDmrTimeslotLiveActive(uint8_t slot);
bool shouldShowDmrTimeslotLivePanel(bool active, const HeardRecord& rec);
void clearDmrTimeslotLiveRecords();
void updateDmrTimeslotLiveRecordsFromList(const HeardRecord* list, int count);
void clearHeard();
String normalizeHeardTimeDisplay(const String& raw);
String extractDmrTimeslotFromText(const String& text);
void drawModeButton(int x, int y, int w, int h, const String& label, const ModeStatus& st, bool active);
ModeStatus* modeStatusFromTouchLabel(const String& label);
bool startModeToggleTask(const String& label, bool enable);
void processModeToggleTaskResult();
uint8_t quickActionSlotLimit(bool svxlinkAction = false, bool dvswitchAction = false);
bool hasConfiguredQuickActions(bool svxlinkAction = false, bool dvswitchAction = false);
bool isQuickActionSlotConfigured(uint8_t slot, bool svxlinkAction = false, bool dvswitchAction = false);
String quickActionSlotLabel(uint8_t slot, bool svxlinkAction = false, bool dvswitchAction = false);
bool startQuickActionTask(uint8_t slot, bool svxlinkAction = false);
void processQuickActionTaskResult();
void readSvxlinkActionRowsFromForm();
void drawSignalMeter(int x, int y, int w, int h, bool active, const HeardRecord* rec);
void drawDetailPopup(const HeardRecord& r);
void drawAdsbInfoPopup();
void drawQuickActionsPopup();
void drawWatchSourcePopup();
void changeDetailInfoPopupScroll(int deltaLines);
void changeAdsbInfoPopupScroll(int deltaLines);
bool tryOpenAdsbRadarAircraftPopup(int x, int y);
void alertPopupContentBoxRect(int& x, int& y, int& w, int& h);
void alertPopupPrevButtonRect(int& x, int& y, int& w, int& h);
void alertPopupCloseButtonRect(int& x, int& y, int& w, int& h);
void alertPopupNextButtonRect(int& x, int& y, int& w, int& h);
String adsbAltitudeText(const AdsbAircraftRecord& r);
String adsbSpeedText(const AdsbAircraftRecord& r);
String currentSvxlinkUserCallsign();
bool svxlinkAprsAlertVisible();
void openSvxlinkAprsCommentPopup();
void drawAprsCommentPopup();
bool handleAprsCommentPopupTap(int x, int y);
bool tryOpenAprsRadarStationPopup(int x, int y);
void changeAprsInfoPopupScroll(int deltaLines);
int alertPopupLineHeightForFont(uint8_t font);
uint8_t alertPopupLabelFont();
uint8_t alertPopupValueFont();
int alertPopupRichLineHeight();
int countAlertPopupRichLines(const String& input, int maxWidth);
void drawAlertPopupRichTextWindow(const String& input, int x, int y, int maxWidth, int firstLine, int visibleLines, int lineHeight, uint16_t labelColor, uint16_t valueColor, uint16_t bgColor);
void clearSvxlinkAprsCommentAlert();
void updateSvxlinkAprsCommentAlertFromState();
bool heardListsEqual(const HeardRecord* a, int aCount, const HeardRecord* b, int bCount);
bool extractWpsdStatusPill(const String& html, const String& label, ModeStatus& st);
void parseModeCellWPSD(const String& html, const String& label, ModeStatus& st);
void parseModeCellPiStar(const String& html, const String& label, ModeStatus& st);
uint16_t bmpRead16(fs::File &f);
uint32_t bmpRead32(fs::File &f);

struct SessionInfo {
  uint32_t totalQsos = 0;
  uint32_t totalLiveHits = 0;
  uint32_t modeDMR = 0;
  uint32_t modeDSTAR = 0;
  uint32_t modeYSF = 0;
  uint32_t modeP25 = 0;
  uint32_t modeNXDN = 0;
  uint32_t modePOCSAG = 0;
  int32_t bestRssi = -999;
  int32_t worstRssi = 0;
  bool hasRssi = false;
} sessionInfo;

static const int32_t DIAG_NULL_INT = -32768;

struct DiagnosticsState {
  uint32_t fetchOk = 0;
  uint32_t fetchFail = 0;
  uint32_t consecutiveFetchFailures = 0;
  uint32_t lastApiLatencyMs = 0;
  int32_t lastApiStatusCode = 0;
  unsigned long lastFetchMillis = 0;
  unsigned long lastFetchSuccessMillis = 0;
  uint32_t weatherOk = 0;
  uint32_t weatherFail = 0;
  int32_t lastWeatherHttpCode = 0;
  unsigned long lastWeatherAttemptMillis = 0;
  unsigned long lastWeatherSuccessMillis = 0;
} diagnosticsState;

bool otaUpdateSuccessful = false;
unsigned long otaRestartAt = 0;
String otaLastError = "";
bool otaHeaderChecked = false;
size_t otaBytesWritten = 0;
size_t otaExpectedSize = 0;

const int MAX_HEARD = MMDVM_ESP32_DRAM_SAVER ? 8 : 12;

/*
  CYD / ESP32-2432S028R DRAM fix while keeping SSH enabled.
  HeardRecord contains many Arduino String members. Three global HeardRecord
  arrays are enough to push Arduino-ESP32 3.x/GCC 14 CYD builds over the
  .dram0.bss linker limit when libssh is also linked. For DRAM-saver builds,
  keep the same features and MAX_HEARD depth, but allocate these arrays from
  heap at boot instead of reserving them permanently in .bss.

  This is written without a HeardRecord*& helper because Arduino's .ino
  prototype generator can misparse that signature before HeardRecord is seen.
*/
#if MMDVM_ESP32_DRAM_SAVER && !DISPLAY_BACKEND_IS_DESKTOP
HeardRecord* heardList = nullptr;
HeardRecord* mmdvmHeardList = nullptr;
HeardRecord* svxlinkHeardList = nullptr;

static bool initDramSaverHeapStorage() {
  if (!heardList) heardList = new (std::nothrow) HeardRecord[MAX_HEARD];
  if (!mmdvmHeardList) mmdvmHeardList = new (std::nothrow) HeardRecord[MAX_HEARD];
  if (!svxlinkHeardList) svxlinkHeardList = new (std::nothrow) HeardRecord[MAX_HEARD];

  bool ok = heardList && mmdvmHeardList && svxlinkHeardList;
  if (!ok) {
    Serial.printf("[ERROR][RAM] Failed to allocate heard storage: heard=%p mmdvm=%p svxlink=%p entries=%d.\n",
                  (void*)heardList, (void*)mmdvmHeardList, (void*)svxlinkHeardList, MAX_HEARD);
  }
  return ok;
}
#else
HeardRecord heardList[MAX_HEARD];
HeardRecord mmdvmHeardList[MAX_HEARD];
HeardRecord svxlinkHeardList[MAX_HEARD];
static bool initDramSaverHeapStorage() { return true; }
#endif

int heardCount = 0;

HeardRecord liveRecord;
unsigned long liveRecordMillis = 0;

HeardRecord dmrTs1LiveRecord;
unsigned long dmrTs1LiveRecordMillis = 0;
HeardRecord dmrTs2LiveRecord;
unsigned long dmrTs2LiveRecordMillis = 0;

int mmdvmHeardCount = 0;
HeardRecord mmdvmLiveRecord;
unsigned long mmdvmLiveRecordMillis = 0;
int svxlinkHeardCount = 0;
HeardRecord svxlinkLiveRecord;
unsigned long svxlinkLiveRecordMillis = 0;

String currentRxFreq = "438.8000";
String currentTxFreq = "430.8000";
String hotspotRxFreq = "";
String hotspotTxFreq = "";
String hotspotStatusText = "";

String trimSafe(const String& s) {
  String out = s;
  out.trim();
  return out;
}

String shellSingleQuote(const String& s) {
  String out = "'";
  for (size_t i = 0; i < s.length(); ++i) {
    char c = s.charAt(i);
    if (c == '\'') out += "'\\''";
    else out += c;
  }
  out += "'";
  return out;
}

String buildOperatorName(const String& firstName, const String& lastName) {
  String full = trimSafe(firstName);
  String last = trimSafe(lastName);
  if (last.length()) {
    if (full.length()) full += " ";
    full += last;
  }
  return trimSafe(full);
}

String clipWithTilde(const String& input, size_t maxChars) {
  String value = trimSafe(input);
  if (!maxChars || value.length() <= maxChars) return value;
  if (maxChars == 1) return String("~");
  return value.substring(0, maxChars - 1) + "~";
}

String formatCallsignName(const String& callsign, const String& name, size_t maxNameChars, size_t maxCallsignChars) {
  String shownCallsign = normalizeHamCallsign(callsign);
  if (!shownCallsign.length()) shownCallsign = "-";
  if (maxCallsignChars) shownCallsign = clipWithTilde(shownCallsign, maxCallsignChars);

  String shownName = trimSafe(name);
  if (!shownName.length()) return shownCallsign;
  if (maxNameChars) shownName = clipWithTilde(shownName, maxNameChars);

  return shownCallsign + " - " + shownName;
}

String fitLivePanelPrimaryText(const String& input, int availableWidth, int& font) {
  String value = trimSafe(input);
  if (!value.length()) value = "-";

  const uint8_t candidateFonts[] = {4, 2, 1};
  for (size_t i = 0; i < sizeof(candidateFonts) / sizeof(candidateFonts[0]); ++i) {
    font = candidateFonts[i];
    tft.setTextFont(font);
    if (tft.textWidth(value) <= availableWidth) return value;
  }

  font = 1;
  tft.setTextFont(font);
  if (tft.textWidth(value) <= availableWidth) return value;

  String clipped = value;
  while (clipped.length() > 1) {
    clipped.remove(clipped.length() - 1);
    String trial = clipped + "~";
    if (tft.textWidth(trial) <= availableWidth) return trial;
  }

  return String("~");
}

String getDeviceCallsign() {
  String callsign = trimSafe(cfg.deviceCallsign);
  return callsign.length() ? callsign : String(DEVICE_CALLSIGN);
}
String normalizeModeName(String s) {
  s = trimSafe(s);
  s.toUpperCase();
  s.replace("_", "-");
  while (s.indexOf("  ") >= 0) s.replace("  ", " ");

  if (s.startsWith("DMR")) return "DMR";
  if (s.startsWith("D-STAR") || s.startsWith("DSTAR")) return "DSTAR";
  if (s.startsWith("YSF") || s.indexOf("FUSION") >= 0 || s.startsWith("C4FM")) return "YSF";
  if (s.startsWith("P25")) return "P25";
  if (s.startsWith("NXDN")) return "NXDN";
  if (s.startsWith("POCSAG")) return "POCSAG";
  if (s.startsWith("SVXLINK") || s.startsWith("SVX-LINK") || s.startsWith("SVX")) return "SVXLINK";

  return s;
}

String extractFreqString(JsonVariantConst v) {
  if (v.isNull()) return "";

  String out;
  if (v.is<const char*>()) out = String(v.as<const char*>());
  else if (v.is<String>()) out = v.as<String>();
  else if (v.is<float>() || v.is<double>()) {
    double raw = v.as<double>();
    if (raw > 1000000.0) raw /= 1000000.0;
    out = String(raw, 6);
  } else if (v.is<int>() || v.is<long>() || v.is<unsigned int>() || v.is<unsigned long>()) {
    double raw = v.as<double>();
    if (raw > 1000000.0) raw /= 1000000.0;
    out = String(raw, 6);
  } else {
    return "";
  }

  out = trimSafe(out);
  out.replace(" MHz", "");
  out.replace("MHz", "");
  out.trim();
  return out;
}

void setFreqIfPresent(String& dst, JsonVariantConst v) {
  String parsed = extractFreqString(v);
  if (parsed.length()) dst = parsed;
}

void parseFrequencyFieldsFromObject(JsonObjectConst obj) {
  setFreqIfPresent(hotspotRxFreq, obj["rxFreq"]);
  setFreqIfPresent(hotspotRxFreq, obj["rx_freq"]);
  setFreqIfPresent(hotspotRxFreq, obj["RXFrequency"]);
  setFreqIfPresent(hotspotRxFreq, obj["rx_frequency"]);
  setFreqIfPresent(hotspotRxFreq, obj["rxfrequency"]);
  setFreqIfPresent(hotspotRxFreq, obj["RX Freq"]);
  setFreqIfPresent(hotspotRxFreq, obj["rx_mhz"]);

  setFreqIfPresent(hotspotTxFreq, obj["txFreq"]);
  setFreqIfPresent(hotspotTxFreq, obj["tx_freq"]);
  setFreqIfPresent(hotspotTxFreq, obj["TXFrequency"]);
  setFreqIfPresent(hotspotTxFreq, obj["tx_frequency"]);
  setFreqIfPresent(hotspotTxFreq, obj["txfrequency"]);
  setFreqIfPresent(hotspotTxFreq, obj["TX Freq"]);
  setFreqIfPresent(hotspotTxFreq, obj["tx_mhz"]);

  JsonVariantConst modem = obj["modem"];
  if (!modem.isNull() && modem.is<JsonObjectConst>()) {
    JsonObjectConst mo = modem.as<JsonObjectConst>();
    setFreqIfPresent(hotspotRxFreq, mo["rxFreq"]);
    setFreqIfPresent(hotspotRxFreq, mo["rx_freq"]);
    setFreqIfPresent(hotspotRxFreq, mo["RXFrequency"]);
    setFreqIfPresent(hotspotRxFreq, mo["rx_frequency"]);
    setFreqIfPresent(hotspotTxFreq, mo["txFreq"]);
    setFreqIfPresent(hotspotTxFreq, mo["tx_freq"]);
    setFreqIfPresent(hotspotTxFreq, mo["TXFrequency"]);
    setFreqIfPresent(hotspotTxFreq, mo["tx_frequency"]);
  }

  JsonVariantConst frequencies = obj["frequencies"];
  if (!frequencies.isNull() && frequencies.is<JsonObjectConst>()) {
    JsonObjectConst fq = frequencies.as<JsonObjectConst>();
    setFreqIfPresent(hotspotRxFreq, fq["rx"]);
    setFreqIfPresent(hotspotRxFreq, fq["RX"]);
    setFreqIfPresent(hotspotTxFreq, fq["tx"]);
    setFreqIfPresent(hotspotTxFreq, fq["TX"]);
  }

  JsonVariantConst status = obj["status"];
  if (!status.isNull() && status.is<JsonObjectConst>()) {
    JsonObjectConst st = status.as<JsonObjectConst>();
    setFreqIfPresent(hotspotRxFreq, st["rxFreq"]);
    setFreqIfPresent(hotspotRxFreq, st["rx_frequency"]);
    setFreqIfPresent(hotspotTxFreq, st["txFreq"]);
    setFreqIfPresent(hotspotTxFreq, st["tx_frequency"]);
  }
}

bool strToBoolLoose(String v, bool &out) {
  v = trimSafe(v);
  v.toLowerCase();
  if (v == "1" || v == "true" || v == "on" || v == "yes" || v == "enabled") { out = true; return true; }
  if (v == "0" || v == "false" || v == "off" || v == "no" || v == "disabled") { out = false; return true; }
  return false;
}

bool jsonValueToBoolLoose(JsonVariantConst v, bool &out) {
  if (v.is<bool>()) { out = v.as<bool>(); return true; }
  if (v.is<int>() || v.is<long>() || v.is<unsigned int>() || v.is<unsigned long>()) { out = v.as<long>() != 0; return true; }
  if (v.is<const char*>()) return strToBoolLoose(String(v.as<const char*>()), out);
  if (v.is<String>()) return strToBoolLoose(v.as<String>(), out);
  return false;
}

void setModeStatusIfPresent(ModeStatus& st, JsonVariantConst v) {
  bool parsed = false;
  if (jsonValueToBoolLoose(v, parsed)) {
    st.known = true;
    st.enabled = parsed;
  }
}

void resetModeStatuses() {
  modeDMR = ModeStatus();
  modeDSTAR = ModeStatus();
  modeYSF = ModeStatus();
  modeP25 = ModeStatus();
  modeNXDN = ModeStatus();
  modePOCSAG = ModeStatus();
}

bool modeStatusEqual(const ModeStatus& a, const ModeStatus& b) {
  return a.known == b.known && a.enabled == b.enabled;
}

bool allModeStatusesEqual(const ModeStatus& dmr, const ModeStatus& dstar, const ModeStatus& ysf,
                          const ModeStatus& p25, const ModeStatus& nxdn, const ModeStatus& pocsag) {
  return modeStatusEqual(modeDMR, dmr) &&
         modeStatusEqual(modeDSTAR, dstar) &&
         modeStatusEqual(modeYSF, ysf) &&
         modeStatusEqual(modeP25, p25) &&
         modeStatusEqual(modeNXDN, nxdn) &&
         modeStatusEqual(modePOCSAG, pocsag);
}

void inferModeStatusesFromHeard(const HeardRecord* list, int count) {
  for (int i = 0; i < count; i++) {
    String m = normalizeModeName(list[i].mode);
    if (m == "DMR")   { modeDMR.known = true; modeDMR.enabled = true; }
    if (m == "DSTAR" || m == "D-STAR") { modeDSTAR.known = true; modeDSTAR.enabled = true; }
    if (m == "YSF" || m == "FUSION") { modeYSF.known = true; modeYSF.enabled = true; }
    if (m == "P25")   { modeP25.known = true; modeP25.enabled = true; }
    if (m == "NXDN")  { modeNXDN.known = true; modeNXDN.enabled = true; }
    if (m == "POCSAG") { modePOCSAG.known = true; modePOCSAG.enabled = true; }
  }
}

void parseModeStatusesFromObject(JsonObjectConst obj) {
  parseFrequencyFieldsFromObject(obj);

  JsonVariantConst modes = obj["modes"];
  if (!modes.isNull() && modes.is<JsonObjectConst>()) {
    JsonObjectConst mo = modes.as<JsonObjectConst>();
    setModeStatusIfPresent(modeDMR, mo["DMR"]);
    setModeStatusIfPresent(modeDMR, mo["dmr"]);
    setModeStatusIfPresent(modeDSTAR, mo["DSTAR"]);
    setModeStatusIfPresent(modeDSTAR, mo["dstar"]);
    setModeStatusIfPresent(modeDSTAR, mo["d_star"]);
    setModeStatusIfPresent(modeYSF, mo["YSF"]);
    setModeStatusIfPresent(modeYSF, mo["ysf"]);
    setModeStatusIfPresent(modeP25, mo["P25"]);
    setModeStatusIfPresent(modeP25, mo["p25"]);
    setModeStatusIfPresent(modeNXDN, mo["NXDN"]);
    setModeStatusIfPresent(modeNXDN, mo["nxdn"]);
    setModeStatusIfPresent(modePOCSAG, mo["POCSAG"]);
    setModeStatusIfPresent(modePOCSAG, mo["pocsag"]);
  }

  setModeStatusIfPresent(modeDMR, obj["dmr_enabled"]);
  setModeStatusIfPresent(modeDMR, obj["DMREnabled"]);
  setModeStatusIfPresent(modeDMR, obj["dmrEnabled"]);
  setModeStatusIfPresent(modeDMR, obj["DMR"]);

  setModeStatusIfPresent(modeDSTAR, obj["dstar_enabled"]);
  setModeStatusIfPresent(modeDSTAR, obj["DSTAREnabled"]);
  setModeStatusIfPresent(modeDSTAR, obj["dstarEnabled"]);
  setModeStatusIfPresent(modeDSTAR, obj["DSTAR"]);
  setModeStatusIfPresent(modeDSTAR, obj["D-Star"]);

  setModeStatusIfPresent(modeYSF, obj["ysf_enabled"]);
  setModeStatusIfPresent(modeYSF, obj["YSFEnabled"]);
  setModeStatusIfPresent(modeYSF, obj["ysfEnabled"]);
  setModeStatusIfPresent(modeYSF, obj["YSF"]);
  setModeStatusIfPresent(modeYSF, obj["fusion_enabled"]);

  setModeStatusIfPresent(modeP25, obj["p25_enabled"]);
  setModeStatusIfPresent(modeP25, obj["P25Enabled"]);
  setModeStatusIfPresent(modeP25, obj["p25Enabled"]);
  setModeStatusIfPresent(modeP25, obj["P25"]);

  setModeStatusIfPresent(modeNXDN, obj["nxdn_enabled"]);
  setModeStatusIfPresent(modeNXDN, obj["NXDNEnabled"]);
  setModeStatusIfPresent(modeNXDN, obj["nxdnEnabled"]);
  setModeStatusIfPresent(modeNXDN, obj["NXDN"]);

  setModeStatusIfPresent(modePOCSAG, obj["pocsag_enabled"]);
  setModeStatusIfPresent(modePOCSAG, obj["POCSAGEnabled"]);
  setModeStatusIfPresent(modePOCSAG, obj["pocsagEnabled"]);
  setModeStatusIfPresent(modePOCSAG, obj["POCSAG"]);
}

uint16_t modeColor(const ModeStatus& st, bool active) {
  if (active) return theme.warn;
  if (st.known) return st.enabled ? theme.good : theme.bad;
  return theme.border;
}

bool sameRecord(const HeardRecord& a, const HeardRecord& b) {
  return a.callsign == b.callsign &&
         a.timeUtc   == b.timeUtc &&
         a.mode      == b.mode &&
         a.target    == b.target &&
         a.timeslot  == b.timeslot &&
         a.src       == b.src &&
         a.rxFreq    == b.rxFreq &&
         a.txFreq    == b.txFreq;
}

String canonicalBackendValue(const String& rawBackend) {
  String l = trimSafe(rawBackend);
  l.toLowerCase();
  l.replace("_", "-");
  while (l.indexOf("  ") >= 0) l.replace("  ", " ");

  if (l == "pi-star os" || l == "pistar os" || l == "pi-star-os" ||
      l == "pistar-os" || l == "pistaros" || l == "pi star os") return "Pi-Star OS";
  if (l == "wpsd") return "WPSD";
  if (l == "pi-star" || l == "pistar" || l == "pi star") return "Pi-Star";
  return "";
}

String canonicalSvxlinkSourceValue(const String& rawSource) {
  String l = trimSafe(rawSource);
  l.toLowerCase();
  l.replace("_", "-");
  while (l.indexOf("  ") >= 0) l.replace("  ", " ");
  if (l == "api" || l == "svxlink-api" || l == "svxlink api" || l == "json") return "api";
  if (l == "url" || l == "html" || l == "dashboard" || l == "svxlink-url" || l == "svxlink url") return "url";
  return "";
}

String canonicalStartPageAfterBootValue(const String& rawValue) {
  String l = trimSafe(rawValue);
  l.toLowerCase();
  l.replace("_", "-");
  while (l.indexOf("  ") >= 0) l.replace("  ", " ");

  if (!l.length() || l == "mmdvm" || l == "mmdvm-live" || l == "mmdvm-watch" || l == "live" || l == "watch") return "mmdvm_live";
  if (l == "mmdvm-last" || l == "mmdvm-heard" || l == "heard" || l == "last" || l == "last-heard") return "mmdvm_last";
  if (l == "dvswitch" || l == "dvswitch-live" || l == "dvswitch-watch" || l == "dv-switch") return "dvswitch_live";
  if (l == "dvswitch-last" || l == "dvswitch-heard") return "dvswitch_last";
  if (l == "svx" || l == "svx-live" || l == "svxlink" || l == "svxlink-live" || l == "svxlink-watch") return "svxlink_live";
  if (l == "svx-last" || l == "svx-heard" || l == "svxlink-last" || l == "svxlink-heard") return "svxlink_last";
  if (l == "frn" || l == "frn-live" || l == "frn-watch") return "frn_live";
  if (l == "frn-last" || l == "frn-clients" || l == "frn-users") return "frn_clients";
  if (l == "aprs" || l == "aprs-live" || l == "aprs-watch") return "aprs_live";
  if (l == "wx" || l == "weather" || l == "weather-live" || l == "weather-watch") return "weather_live";
  if (l == "hamqsl" || l == "ham-qsl" || l == "hamqsl-live" || l == "hamqsl-watch" || l == "solar" || l == "propagation") return "hamqsl_live";
  if (l == "screen" || l == "screen-mirror" || l == "screenmirror" || l == "mirror" || l == "desktop-mirror" || l == "pc-mirror") return "screen_mirror";
  if (l == "adsb" || l == "ads-b" || l == "adsb-live" || l == "adsb-watch" || l == "aircraft" || l == "dump1090") return "adsb_live";

  return "mmdvm_live";
}

bool isValidBackendValue(const String& rawBackend) {
  return canonicalBackendValue(rawBackend).length() > 0;
}

String normalizedBackend() {
  String canonical = canonicalBackendValue(cfg.backend);
  if (canonical == "Pi-Star OS") return "pistaros";
  if (canonical == "WPSD") return "wpsd";
  return "pistar";
}

String normalizedSvxlinkSource() {
  String canonical = canonicalSvxlinkSourceValue(cfg.svxlinkSource);
  return canonical.length() ? canonical : String("url");
}

bool dvswitchFeatureEnabled() {
  return cfg.dvswitchEnabled && trimSafe(cfg.dvswitchHost).length() > 0;
}

bool isCurrentWatchDvswitch() {
  return currentWatchSource == WATCH_DVSWITCH && dvswitchFeatureEnabled();
}

bool isDvswitchBackend() {
  return isCurrentWatchDvswitch();
}

String dvswitchUrl(const String& rawPath) {
  String host = trimSafe(cfg.dvswitchHost);
  if (!host.length()) return "";
  String path = ensureLeadingSlash(rawPath);
  String lower = host; lower.toLowerCase();
  if (lower.startsWith("http://") || lower.startsWith("https://")) return stripTrailingSlash(host) + path;
  return "http://" + stripTrailingSlash(host) + path;
}

String canonicalSvxlinkDashboard(String value) {
  value.trim();
  value.toLowerCase();
  if (value == "dc9vq" || value == "svxalpine" || value == "dashboard (dc9vq)") return "dc9vq";
  if (value == "dl3el" || value == "2.5" || value == "dashboard (dl3el)" ||
      value == "dashboard 2.5 (dc9vq)") return "dl3el";
  return "legacy";
}

void migrateSvxlinkProfiles() {
  cfg.svxlinkDl3elHost = cfg.svxlinkDc9vqHost;
  cfg.svxlinkDc9vqHost = "";
  if (canonicalSvxlinkDashboard(cfg.svxlinkDashboard) == "dc9vq")
    cfg.svxlinkDashboard = "dl3el";
}

bool usingDisplayJson() {
  return cfg.svxlinkDashboard == "dl3el" || cfg.svxlinkDashboard == "dc9vq";
}

String selectedSvxlinkHost() {
  if (cfg.svxlinkDashboard == "dc9vq") return trimSafe(cfg.svxlinkDc9vqHost);
  if (cfg.svxlinkDashboard == "dl3el" && cfg.svxlinkDl3elHost.length()) return cfg.svxlinkDl3elHost;
  return trimSafe(cfg.svxlinkHost);
}

bool svxlinkFeatureEnabled() {
  return cfg.svxlinkEnabled && selectedSvxlinkHost().length() > 0;
}

bool isCurrentWatchSvxlink() {
  return currentWatchSource == WATCH_SVXLINK && svxlinkFeatureEnabled();
}

bool isSvxlinkBackend() {
  return isCurrentWatchSvxlink();
}

bool frnFeatureEnabled() {
  return cfg.frnEnabled && trimSafe(cfg.frnServer).length() > 0 && cfg.frnPort > 0 &&
         trimSafe(cfg.frnNet).length() > 0 && trimSafe(cfg.frnEmail).length() > 0 &&
         cfg.frnPassword.length() > 0 && trimSafe(cfg.frnCallsignUser).length() > 0;
}

bool isCurrentWatchFrn() {
  return currentWatchSource == WATCH_FRN && frnFeatureEnabled();
}

bool isFrnBackend() {
  return isCurrentWatchFrn();
}

bool aprsFeatureEnabled() {
  return cfg.aprsEnabled && trimSafe(cfg.aprsApiKey).length() > 0;
}

bool isCurrentWatchAprs() {
  return currentWatchSource == WATCH_APRS && aprsFeatureEnabled();
}

bool isAprsBackend() {
  return isCurrentWatchAprs();
}

bool weatherFeatureEnabled() {
  return cfg.weatherEnabled;
}

bool isCurrentWatchWeather() {
  return currentWatchSource == WATCH_WEATHER && weatherFeatureEnabled();
}

bool isWeatherBackend() {
  return isCurrentWatchWeather();
}

bool hamqslFeatureEnabled() {
  return cfg.hamqslEnabled;
}

bool isCurrentWatchHamqsl() {
  return currentWatchSource == WATCH_HAMQSL && hamqslFeatureEnabled();
}

bool isHamqslBackend() {
  return isCurrentWatchHamqsl();
}

bool screenMirrorFeatureEnabled() {
  return cfg.screenMirrorEnabled;
}

bool isCurrentWatchScreenMirror() {
  return currentWatchSource == WATCH_SCREEN_MIRROR && screenMirrorFeatureEnabled();
}

bool isScreenMirrorBackend() {
  return isCurrentWatchScreenMirror();
}

bool adsbFeatureEnabled() {
  return cfg.adsbEnabled && trimSafe(cfg.adsbHost).length() > 0;
}

bool isCurrentWatchAdsb() {
  return currentWatchSource == WATCH_ADSB && adsbFeatureEnabled();
}

bool isAdsbBackend() {
  return isCurrentWatchAdsb();
}

bool alertFeatureEnabled() {
  return (cfg.katwarnEnabled && trimSafe(cfg.katwarnLocationId).length() > 0) ||
         (cfg.meteoalarmEnabled && (trimSafe(cfg.meteoalarmFeed).length() > 0 || trimSafe(cfg.meteoalarmCountryCode).length() > 0)) ||
         (cfg.noaaEnabled && trimSafe(cfg.noaaZone).length() > 0);
}

bool startPageAfterBootOptionsAvailable() {
  return cfg.dvswitchEnabled || cfg.svxlinkEnabled || cfg.frnEnabled || cfg.aprsEnabled || cfg.weatherEnabled || cfg.hamqslEnabled || cfg.adsbEnabled || cfg.screenMirrorEnabled;
}

bool startPageAfterBootChoiceAvailable(const String& value, bool requireRuntimeReady) {
  String canonical = canonicalStartPageAfterBootValue(value);
  if (canonical == "mmdvm_live" || canonical == "mmdvm_last") return true;
  if (canonical == "dvswitch_live" || canonical == "dvswitch_last") return requireRuntimeReady ? dvswitchFeatureEnabled() : cfg.dvswitchEnabled;
  if (canonical == "svxlink_live" || canonical == "svxlink_last") return requireRuntimeReady ? svxlinkFeatureEnabled() : cfg.svxlinkEnabled;
  if (canonical == "frn_live" || canonical == "frn_clients") return requireRuntimeReady ? frnFeatureEnabled() : cfg.frnEnabled;
  if (canonical == "aprs_live") return requireRuntimeReady ? aprsFeatureEnabled() : cfg.aprsEnabled;
  if (canonical == "weather_live") return requireRuntimeReady ? weatherConfigured() : cfg.weatherEnabled;
  if (canonical == "hamqsl_live") return requireRuntimeReady ? hamqslConfigured() : cfg.hamqslEnabled;
  if (canonical == "adsb_live") return requireRuntimeReady ? adsbFeatureEnabled() : cfg.adsbEnabled;
  if (canonical == "screen_mirror") return requireRuntimeReady ? screenMirrorFeatureEnabled() : cfg.screenMirrorEnabled;
  return false;
}

String normalizedStartPageAfterBoot(bool requireRuntimeReady) {
  String canonical = canonicalStartPageAfterBootValue(cfg.startPageAfterBoot);
  if (!startPageAfterBootChoiceAvailable(canonical, requireRuntimeReady)) canonical = "mmdvm_live";
  return canonical;
}

String startPageAfterBootLabel(const String& value) {
  String canonical = canonicalStartPageAfterBootValue(value);
  if (canonical == "mmdvm_last") return "MMDVM HEARD";
  if (canonical == "dvswitch_live") return "DVSwitch LIVE";
  if (canonical == "dvswitch_last") return "DVSwitch HEARD";
  if (canonical == "svxlink_live") return "SVXLink LIVE";
  if (canonical == "svxlink_last") return "SVXLink HEARD";
  if (canonical == "frn_live") return "FRN LIVE";
  if (canonical == "frn_clients") return "FRN CLIENTS";
  if (canonical == "aprs_live") return "APRS WATCH";
  if (canonical == "weather_live") return "Weather WATCH";
  if (canonical == "hamqsl_live") return "HAMQSL WATCH";
  if (canonical == "adsb_live") return "ADSB WATCH";
  if (canonical == "screen_mirror") return "Screen Mirror";
  return "MMDVM LIVE";
}

bool isSvxlinkApiBackend() {
  return normalizedSvxlinkSource() == "api";
}

bool isSvxlinkUrlBackend() {
  return normalizedSvxlinkSource() == "url";
}

String defaultSvxlinkPathForBackend() {
  return isSvxlinkApiBackend() ? String("/api/display-json.php") : String("/index.php");
}

String normalizedSvxlinkPathForBackend(const String& rawPath) {
  String path = trimSafe(rawPath);
  if (!path.length()) path = defaultSvxlinkPathForBackend();
  if (!path.startsWith("/")) path = "/" + path;
  if (isSvxlinkApiBackend() && path == "/index.php") path = "/api/display-json.php";
  if (isSvxlinkUrlBackend() && (path == "/api/display-json.php" || path == "/display-json.php")) path = "/index.php";
  return path;
}

String activeBackendHost() {
  if (isCurrentWatchDvswitch()) return trimSafe(cfg.dvswitchHost);
  if (isCurrentWatchSvxlink()) return selectedSvxlinkHost();
  return trimSafe(cfg.pistarHost);
}

String displayBackendHost() {
  String host = trimSafe(activeBackendHost());
  String lower = host;
  lower.toLowerCase();
  if (lower.startsWith("http://")) {
    host = host.substring(7);
  } else if (lower.startsWith("https://")) {
    host = host.substring(8);
  }
  while (host.endsWith("/") && host.length() > 1) host.remove(host.length() - 1);
  return host;
}

String piStarOsOrigin() {
  String host = trimSafe(cfg.pistarHost);
  while (host.endsWith("/")) host.remove(host.length() - 1);
  if (!host.length()) return "";
  String lower = host;
  lower.toLowerCase();
  if (!lower.startsWith("http://") && !lower.startsWith("https://")) host = "https://" + host;
  return host;
}

String heardUrl() {
  if (normalizedBackend() == "pistaros") {
    String host = piStarOsOrigin();
    if (!host.length()) return "";
    return host + "/api/activity?limit=" + String(MAX_HEARD);
  }
  if (normalizedBackend() == "wpsd") {
    return "http://" + cfg.pistarHost + "/api/?limit=12&names=true&country=true";
  }
  return "http://" + cfg.pistarHost + "/api/last_heard.php";
}


String dashboardStatusUrl() {
  return "http://" + cfg.pistarHost + "/mmdvmhost/repeaterinfo.php";
}

String dashboardFreqUrl() {
  if (normalizedBackend() == "wpsd") {
    return "http://" + cfg.pistarHost + "/mmdvmhost/radioinfo.php";
  }
  return "http://" + cfg.pistarHost + "/mmdvmhost/repeaterinfo.php";
}

bool isAbsoluteHttpUrl(const String& rawUrl) {
  String u = trimSafe(rawUrl);
  u.toLowerCase();
  return u.startsWith("http://") || u.startsWith("https://");
}

String ensureLeadingSlash(const String& rawPath) {
  String path = trimSafe(rawPath);
  if (!path.length()) return "/";
  if (!path.startsWith("/")) path = "/" + path;
  return path;
}

String stripTrailingSlash(const String& rawUrl) {
  String u = trimSafe(rawUrl);
  while (u.endsWith("/") && u.length() > 8) u.remove(u.length() - 1);
  return u;
}

String svxlinkApiUrl() {
  String hostOrUrl = selectedSvxlinkHost();
  if (!hostOrUrl.length()) return "";

  if (usingDisplayJson()) {
    String base = hostOrUrl;
    if (!isAbsoluteHttpUrl(base)) base = "http://" + base;
    int start = base.indexOf("://") + 3;
    int slash = base.indexOf('/', start);
    if (cfg.svxlinkDashboard == "dl3el" && !cfg.svxlinkDl3elHost.length() && slash >= 0) base = base.substring(0, slash);
    int query = base.indexOf('?');
    if (query >= 0) base = base.substring(0, query);
    int hash = base.indexOf('#');
    if (hash >= 0) base = base.substring(0, hash);
    while (base.endsWith("/") && (int)base.length() > start) base.remove(base.length() - 1);
    if ((int)base.length() <= start) return "";
    if (cfg.svxlinkDashboard == "dc9vq") {
      if (base.endsWith("/api.php")) return base;
      if (base.endsWith("/display-json.php")) base = base.substring(0, slash);
      if (base.endsWith("/index.php")) base.remove(base.length() - 10);
      if (base.indexOf('/', start) < 0) base += "/dashboard";
      return base + "/api.php";
    }
    if (base.endsWith("/display-json.php")) return base;
    if (base.endsWith("/index.php")) base.remove(base.length() - 10);
    if (!base.endsWith("/display")) base += "/display";
    return base + "/display-json.php";
  }
  String path = normalizedSvxlinkPathForBackend(cfg.svxlinkApiPath);

  if (isAbsoluteHttpUrl(hostOrUrl)) {
    String full = trimSafe(hostOrUrl);
    int schemeEnd = full.indexOf("://");
    int pathStart = (schemeEnd >= 0) ? full.indexOf('/', schemeEnd + 3) : -1;

    if (pathStart < 0) {
      return stripTrailingSlash(full) + path;
    }

    if (isSvxlinkApiBackend() && (path == "/api/display-json.php")) {
      String base = full.substring(0, pathStart);
      return stripTrailingSlash(base) + path;
    }

    return full;
  }

  return "http://" + hostOrUrl + path;
}


String aprsApiUrl(const String& callsign) {
  String call = normalizeHamCallsign(callsign);
  String key = trimSafe(cfg.aprsApiKey);
  if (!call.length() || !key.length()) return "";
  return String("https://api.aprs.fi/api/get?name=") + urlEncodeComponent(call) +
         "&what=loc&apikey=" + urlEncodeComponent(key) + "&format=json";
}

String aprsLookupCallsign() {
  String call = normalizeHamCallsign(liveRecord.callsign);
  if (call.length()) return call;
  if (heardCount > 0) {
    call = normalizeHamCallsign(heardList[0].callsign);
    if (call.length()) return call;
  }
  return normalizeHamCallsign(getDeviceCallsign());
}

bool aprsCsvContainsCallsign(const String& csv, const String& call) {
  String wanted = normalizeHamCallsign(call);
  if (!wanted.length()) return true;

  int start = 0;
  while (start < (int)csv.length()) {
    int comma = csv.indexOf(',', start);
    String item = comma >= 0 ? csv.substring(start, comma) : csv.substring(start);
    if (normalizeHamCallsign(item) == wanted) return true;
    if (comma < 0) break;
    start = comma + 1;
  }
  return false;
}

void aprsAppendBatchCallsign(String& csv, const String& rawCall) {
  String call = normalizeHamCallsign(rawCall);
  if (!call.length() || aprsCsvContainsCallsign(csv, call)) return;
  if (csv.length()) csv += ",";
  csv += call;
}

String aprsBuildBatchCallsigns() {
  String calls;
  calls.reserve(128);
  aprsAppendBatchCallsign(calls, aprsLookupCallsign());
  for (int i = 0; i < heardCount && i < 20; ++i) {
    aprsAppendBatchCallsign(calls, heardList[i].callsign);
  }
  aprsAppendBatchCallsign(calls, getDeviceCallsign());
  return calls;
}

bool aprsParseCoordinate(const String& raw, float& out) {
  String text = trimSafe(raw);
  if (!text.length()) return false;
  char* endPtr = nullptr;
  float value = strtof(text.c_str(), &endPtr);
  if (endPtr == text.c_str()) return false;
  out = value;
  return true;
}

bool aprsLatLonValid(float lat, float lng) {
  return lat >= -90.0f && lat <= 90.0f && lng >= -180.0f && lng <= 180.0f && !(fabs(lat) < 0.00001f && fabs(lng) < 0.00001f);
}

bool aprsConfiguredAreaCenter(float& lat, float& lng) {
  float cLat = 0.0f;
  float cLng = 0.0f;
  if (aprsParseCoordinate(cfg.aprsCenterLat, cLat) && aprsParseCoordinate(cfg.aprsCenterLon, cLng) && aprsLatLonValid(cLat, cLng)) {
    lat = cLat;
    lng = cLng;
    return true;
  }
  if (aprsParseCoordinate(cfg.weatherLat, cLat) && aprsParseCoordinate(cfg.weatherLon, cLng) && aprsLatLonValid(cLat, cLng)) {
    lat = cLat;
    lng = cLng;
    return true;
  }
  if (aprsState.valid && aprsLatLonValid(aprsState.lat, aprsState.lng)) {
    lat = aprsState.lat;
    lng = aprsState.lng;
    return true;
  }
  return false;
}

String aprsAreaCenterLabel() {
  float cLat = 0.0f;
  float cLng = 0.0f;
  if (aprsParseCoordinate(cfg.aprsCenterLat, cLat) && aprsParseCoordinate(cfg.aprsCenterLon, cLng) && aprsLatLonValid(cLat, cLng)) return "configured";
  if (aprsParseCoordinate(cfg.weatherLat, cLat) && aprsParseCoordinate(cfg.weatherLon, cLng) && aprsLatLonValid(cLat, cLng)) return "weather";
  if (aprsState.valid && aprsLatLonValid(aprsState.lat, aprsState.lng)) return "current";
  return "unset";
}

float aprsDistanceKm(float lat1, float lon1, float lat2, float lon2) {
  const float degToRad = 0.017453292519943295f;
  const float earthRadiusKm = 6371.0f;
  float dLat = (lat2 - lat1) * degToRad;
  float dLon = (lon2 - lon1) * degToRad;
  float rLat1 = lat1 * degToRad;
  float rLat2 = lat2 * degToRad;
  float a = sinf(dLat * 0.5f) * sinf(dLat * 0.5f) + cosf(rLat1) * cosf(rLat2) * sinf(dLon * 0.5f) * sinf(dLon * 0.5f);
  float oneMinusA = 1.0f - a;
  if (oneMinusA < 0.0f) oneMinusA = 0.0f;
  float c = 2.0f * atan2f(sqrtf(a), sqrtf(oneMinusA));
  return earthRadiusKm * c;
}

#if MMDVM_ENABLE_AUTOBAHN_TRAFFIC
String canonicalTrafficLocationSource(String value) {
  value = trimSafe(value);
  value.toLowerCase();
  if (value == "svx" || value == "svxlink-live") value = "svxlink";
  if (value == "wx") value = "weather";
  if (value == "manual") value = "static";
  if (value != "auto" && value != "svxlink" && value != "weather" && value != "aprs" && value != "static") value = "auto";
  return value;
}

#if DISPLAY_BACKEND_IS_DESKTOP
static size_t desktopDataJsonSkipWs(const std::string& s, size_t i);
static bool desktopDataJsonReadStringAt(const std::string& s, size_t i, String& out, size_t* endOut);
static bool desktopDataJsonGetValue(const std::string& json, const char* key, String& out);
static bool desktopDataJsonGetArray(const std::string& json, const char* key, std::string& out);
static bool desktopDataJsonGetObject(const std::string& json, const char* key, std::string& out);
static bool desktopDataJsonNextObject(const std::string& json, size_t& pos, std::string& objOut);
#endif

bool trafficFeatureEnabled() {
  return cfg.trafficEnabled;
}

static void ensureTrafficMutex() {
  if (!trafficMutex) trafficMutex = xSemaphoreCreateRecursiveMutex();
}

void resetTrafficState(unsigned long delayMs) {
#ifndef USE_DESKTOP
  if (cfg.trafficEnabled) trafficTlsReserveAcquire("traffic enabled/reset");
  else trafficTlsReserveRelease("traffic disabled");
#endif
  trafficState.generation++;
  if (!trafficState.generation) trafficState.generation = 1;
  trafficState.valid = false;
  trafficState.fetchInProgress = false;
  trafficState.text = "";
  trafficState.error = "";
  trafficState.locationSource = "";
  trafficState.lastHttpCode = 0;
  trafficState.nextAttemptMillis = millis() + delayMs;
  footerDirty = true;

  ensureTrafficMutex();
  if (trafficMutex && xSemaphoreTakeRecursive(trafficMutex, portMAX_DELAY) == pdTRUE) {
    trafficResultReady = false;
    trafficPendingText = "";
    trafficPendingError = "";
    xSemaphoreGiveRecursive(trafficMutex);
  }
}

String trafficFooterDisplayText() {
  if (!cfg.trafficEnabled) return footerText;
  if (trafficState.valid && trafficState.text.length()) return trafficState.text;
  if (trafficState.fetchInProgress) return "TRAFFIC: updating German Autobahn information...";
  if (trafficState.error.length()) return String("TRAFFIC: ") + trafficState.error;
  return String("TRAFFIC: waiting for ") + cfg.trafficRoads;
}

#ifndef USE_DESKTOP
static bool trafficNetworkReadyForOtherClients(uint32_t timeoutMs) {
  const unsigned long started = millis();
  while (true) {
    const unsigned long now = millis();
    const bool cooldownActive = (long)(trafficNetworkCooldownUntil - now) > 0;
    if (!trafficTaskActive && !cooldownActive) return true;
    if ((unsigned long)(now - started) >= timeoutMs) return false;
    delay(10);
  }
}
#endif

static bool trafficParseCoordinate(const String& raw, float minValue, float maxValue, float& out) {
  String value = trimSafe(raw);
  if (!value.length()) return false;
  value.replace(',', '.');
  char* end = nullptr;
  float parsed = strtof(value.c_str(), &end);
  if (!end || end == value.c_str()) return false;
  while (*end && isspace((unsigned char)*end)) ++end;
  if (*end || !std::isfinite(parsed) || parsed < minValue || parsed > maxValue) return false;
  out = parsed;
  return true;
}

static bool trafficTryCoordinates(const String& latText, const String& lonText, float& lat, float& lon) {
  return trafficParseCoordinate(latText, -90.0f, 90.0f, lat) &&
         trafficParseCoordinate(lonText, -180.0f, 180.0f, lon) &&
         !(fabsf(lat) < 0.00001f && fabsf(lon) < 0.00001f);
}

static bool trafficResolveLocation(float& lat, float& lon, String& source) {
  const String wanted = canonicalTrafficLocationSource(cfg.trafficLocationSource);
  auto trySource = [&](const char* name, const String& latText, const String& lonText) -> bool {
    if (!trafficTryCoordinates(latText, lonText, lat, lon)) return false;
    source = name;
    return true;
  };

  if (wanted == "svxlink") return trySource("SVXLink", svxlinkLat, svxlinkLon);
  if (wanted == "weather") return trySource("Weather", cfg.weatherLat, cfg.weatherLon);
  if (wanted == "static") return trySource("Static", cfg.trafficLat, cfg.trafficLon);
  if (wanted == "aprs") {
    if (trySource("APRS center", cfg.aprsCenterLat, cfg.aprsCenterLon)) return true;
    if (aprsState.valid && std::isfinite(aprsState.lat) && std::isfinite(aprsState.lng)) {
      lat = aprsState.lat;
      lon = aprsState.lng;
      if (!(fabsf(lat) < 0.00001f && fabsf(lon) < 0.00001f)) {
        source = "APRS current";
        return true;
      }
    }
    return false;
  }

  if (trySource("SVXLink", svxlinkLat, svxlinkLon)) return true;
  if (trySource("Weather", cfg.weatherLat, cfg.weatherLon)) return true;
  if (trySource("APRS center", cfg.aprsCenterLat, cfg.aprsCenterLon)) return true;
  if (aprsState.valid && std::isfinite(aprsState.lat) && std::isfinite(aprsState.lng)) {
    lat = aprsState.lat;
    lon = aprsState.lng;
    if (!(fabsf(lat) < 0.00001f && fabsf(lon) < 0.00001f)) {
      source = "APRS current";
      return true;
    }
  }
  return trySource("Static", cfg.trafficLat, cfg.trafficLon);
}

struct TrafficCandidate {
  bool valid = false;
  bool blocked = false;
  bool hasCoordinate = false;
  int priority = 0;
  float lat = 0.0f;
  float lon = 0.0f;
  float distanceKm = 0.0f;
  String road;
  String service;
  String identifier;
  String title;
  String subtitle;
  String detail;
  String timestamp;
};

static uint8_t parseTrafficRoadList(const String& configured, String roads[TRAFFIC_MAX_ROADS]);
static String trafficRoadSummary(const String roads[TRAFFIC_MAX_ROADS], uint8_t count);
static bool trafficCandidateBetter(const TrafficCandidate& a, const TrafficCandidate& b, bool useLocation);
static void insertTrafficCandidate(TrafficCandidate slots[TRAFFIC_CANDIDATE_SLOTS], const TrafficCandidate& candidate, bool useLocation);
static bool fetchAutobahnTrafficService(const TrafficTaskRequest& request, const String& road, const char* serviceName, const char* arrayKey, int basePriority, TrafficCandidate slots[TRAFFIC_CANDIDATE_SLOTS], int& lastHttpCode, String& serviceError);
static String formatTrafficCandidate(const TrafficCandidate& candidate, bool includeDistance);
static bool fetchAutobahnTraffic(const TrafficTaskRequest& request, String& resultText, String& errorText, int& lastHttpCode);
static void publishTrafficTaskResult(const TrafficTaskRequest& request, bool success, const String& text, const String& error, int httpCode);

static String cleanTrafficText(String value) {
  value.replace("\r", " ");
  value.replace("\n", " ");
  value.replace("\t", " ");
  while (value.indexOf("  ") >= 0) value.replace("  ", " ");
  value.trim();
  return value;
}

static String normalizeTrafficRoad(String road) {
  road = trimSafe(road);
  road.replace(" ", "");
  if (road.length() < 2 || road.length() > 8) return "";
  if (road[0] == 'a') road.setCharAt(0, 'A');
  if (road[0] != 'A') return "";
  bool digit = false;
  for (size_t i = 1; i < road.length(); ++i) {
    char c = road[i];
    if (c >= '0' && c <= '9') { digit = true; continue; }
    if (i == road.length() - 1 && c >= 'A' && c <= 'Z') { road.setCharAt(i, (char)(c - 'A' + 'a')); continue; }
    if (i == road.length() - 1 && c >= 'a' && c <= 'z') continue;
    return "";
  }
  return digit ? road : String();
}

static uint8_t parseTrafficRoadList(const String& configured, String roads[TRAFFIC_MAX_ROADS]) {
  uint8_t count = 0;
  String token;
  for (size_t i = 0; i <= configured.length(); ++i) {
    char c = i < configured.length() ? configured[i] : ';';
    bool delimiter = c == ';' || c == ',' || c == '|' || c == '/' || c == ' ' || c == '\t';
    if (!delimiter) { token += c; continue; }
    if (!token.length()) continue;
    String road = normalizeTrafficRoad(token);
    token = "";
    if (!road.length()) continue;
    bool duplicate = false;
    for (uint8_t r = 0; r < count; ++r) if (roads[r] == road) duplicate = true;
    if (!duplicate && count < TRAFFIC_MAX_ROADS) roads[count++] = road;
  }
  return count;
}

static String trafficRoadSummary(const String roads[TRAFFIC_MAX_ROADS], uint8_t count) {
  String result;
  for (uint8_t i = 0; i < count; ++i) {
    if (result.length()) result += "/";
    result += roads[i];
  }
  return result;
}

static bool trafficTextStartsWithIgnoreCase(const String& value, const char* prefix) {
  String left = value;
  String right = prefix ? String(prefix) : String();
  left.toLowerCase();
  right.toLowerCase();
  return left.startsWith(right);
}

static int trafficDescriptionScore(const String& line) {
  String lower = line;
  lower.toLowerCase();
  static const char* keywords[] = {"stau", "unfall", "gesperrt", "sperrung", "fahrbahn", "fahrstreifen", "verkehr", "gefahr", "baustell", "stockend", "umleitung", "glätte", "nebel", "feuer", "rettung", "hindernis", "panne", "einschränkung"};
  int score = line.length() >= 20 ? 1 : 0;
  for (const char* keyword : keywords) if (lower.indexOf(keyword) >= 0) score += 10;
  return score;
}

[[maybe_unused]] static String selectTrafficDescription(JsonArray descriptions, const String& title, const String& subtitle) {
  String best;
  String fallback;
  int bestScore = -1;
  for (JsonVariant value : descriptions) {
    String line = cleanTrafficText(value.as<String>());
    if (!line.length() || line == title || line == subtitle) continue;
    if (trafficTextStartsWithIgnoreCase(line, "Beginn:") || trafficTextStartsWithIgnoreCase(line, "Ende:") || trafficTextStartsWithIgnoreCase(line, "ID:")) continue;
    fallback = line;
    int score = trafficDescriptionScore(line);
    if (score > bestScore) { bestScore = score; best = line; }
  }
  return best.length() ? best : fallback;
}

#if DISPLAY_BACKEND_IS_DESKTOP
static String desktopTrafficJsonValue(const std::string& json, const char* key) {
  String value;
  if (!desktopDataJsonGetValue(json, key, value)) return "";
  value = cleanTrafficText(value);
  if (value.equalsIgnoreCase("null")) return "";
  return value;
}

static bool desktopTrafficJsonBool(const std::string& json, const char* key) {
  String value = desktopTrafficJsonValue(json, key);
  return value.equalsIgnoreCase("true") || value == "1";
}

static String selectDesktopTrafficDescription(const std::string& descriptions, const String& title, const String& subtitle) {
  String best;
  String fallback;
  int bestScore = -1;
  size_t pos = desktopDataJsonSkipWs(descriptions, 0);
  if (pos >= descriptions.size() || descriptions[pos] != '[') return "";
  ++pos;
  while (pos < descriptions.size()) {
    pos = desktopDataJsonSkipWs(descriptions, pos);
    if (pos >= descriptions.size() || descriptions[pos] == ']') break;
    if (descriptions[pos] == ',') { ++pos; continue; }

    String line;
    size_t end = pos;
    if (descriptions[pos] == '"') {
      if (!desktopDataJsonReadStringAt(descriptions, pos, line, &end)) break;
      pos = end;
    } else {
      end = pos;
      while (end < descriptions.size() && descriptions[end] != ',' && descriptions[end] != ']') ++end;
      line = String(descriptions.substr(pos, end - pos));
      pos = end;
    }

    line = cleanTrafficText(line);
    if (!line.length() || line.equalsIgnoreCase("null") || line == title || line == subtitle) continue;
    if (trafficTextStartsWithIgnoreCase(line, "Beginn:") || trafficTextStartsWithIgnoreCase(line, "Ende:") || trafficTextStartsWithIgnoreCase(line, "ID:")) continue;
    fallback = line;
    int score = trafficDescriptionScore(line);
    if (score > bestScore) { bestScore = score; best = line; }
  }
  return best.length() ? best : fallback;
}
#endif

static bool trafficCandidateBetter(const TrafficCandidate& a, const TrafficCandidate& b, bool useLocation) {
  if (!a.valid) return false;
  if (!b.valid) return true;
  if (a.priority != b.priority) return a.priority > b.priority;
  if (useLocation && a.hasCoordinate != b.hasCoordinate) return a.hasCoordinate;
  if (useLocation && a.hasCoordinate && fabsf(a.distanceKm - b.distanceKm) > 0.1f) return a.distanceKm < b.distanceKm;
  return strcmp(a.timestamp.c_str(), b.timestamp.c_str()) > 0;
}

static void insertTrafficCandidate(TrafficCandidate slots[TRAFFIC_CANDIDATE_SLOTS], const TrafficCandidate& candidate, bool useLocation) {
  if (!candidate.valid) return;
  for (uint8_t i = 0; i < TRAFFIC_CANDIDATE_SLOTS; ++i) {
    if (slots[i].valid && candidate.identifier.length() && slots[i].identifier == candidate.identifier) return;
  }
  for (uint8_t i = 0; i < TRAFFIC_CANDIDATE_SLOTS; ++i) {
    if (trafficCandidateBetter(candidate, slots[i], useLocation)) {
      for (int j = TRAFFIC_CANDIDATE_SLOTS - 1; j > i; --j) slots[j] = slots[j - 1];
      slots[i] = candidate;
      return;
    }
  }
}

#ifndef USE_DESKTOP
static int trafficStreamRead(Stream& stream, uint32_t timeoutMs = TRAFFIC_HTTP_READ_TIMEOUT_MS) {
  const unsigned long started = millis();
  while ((unsigned long)(millis() - started) < timeoutMs) {
    int c = stream.read();
    if (c >= 0) return c;
    delay(1);
  }
  return -1;
}

static int trafficStreamPeek(Stream& stream, uint32_t timeoutMs = TRAFFIC_HTTP_READ_TIMEOUT_MS) {
  const unsigned long started = millis();
  while ((unsigned long)(millis() - started) < timeoutMs) {
    int c = stream.peek();
    if (c >= 0) return c;
    delay(1);
  }
  return -1;
}

static bool trafficSeekTopLevelArray(Stream& stream) {
  bool inString = false;
  bool escaped = false;
  while (true) {
    int ci = trafficStreamRead(stream);
    if (ci < 0) return false;
    char c = (char)ci;
    if (inString) {
      if (escaped) escaped = false;
      else if (c == '\\') escaped = true;
      else if (c == '"') inString = false;
      continue;
    }
    if (c == '"') { inString = true; continue; }
    if (c == '[') return true;
  }
}

static bool trafficReadNextArrayToken(Stream& stream, int& token) {
  while (true) {
    int c = trafficStreamPeek(stream);
    if (c < 0) return false;
    if (c == ' ' || c == '\r' || c == '\n' || c == '\t' || c == ',') {
      trafficStreamRead(stream);
      continue;
    }
    token = c;
    return true;
  }
}
#endif

#ifndef USE_DESKTOP
static bool prepareTrafficApiDns(IPAddress& resolvedIp, String& errorText) {
  resolvedIp = IPAddress();
  for (uint8_t attempt = 1; attempt <= 3; ++attempt) {
    const uint32_t started = millis();
    int resolved = WiFi.hostByName(TRAFFIC_API_HOST, resolvedIp);
    const uint32_t elapsed = millis() - started;
    if (resolved == 1) {
      Serial.printf("[TRAFFIC] DNS %s -> %s in %lu ms (attempt %u)\n",
                    TRAFFIC_API_HOST, resolvedIp.toString().c_str(),
                    (unsigned long)elapsed, (unsigned)attempt);
      return true;
    }
    Serial.printf("[TRAFFIC] DNS failed for %s after %lu ms (attempt %u/3); heap=%u largest=%u\n",
                  TRAFFIC_API_HOST, (unsigned long)elapsed, (unsigned)attempt,
                  (unsigned)ESP.getFreeHeap(),
                  (unsigned)heap_caps_get_largest_free_block(MALLOC_CAP_8BIT));
    delay(750UL * attempt);
  }
  errorText = "Traffic DNS failed";
  return false;
}
#endif

static bool fetchAutobahnTrafficService(const TrafficTaskRequest& request, const String& road, const char* serviceName, const char* arrayKey, int basePriority, TrafficCandidate slots[TRAFFIC_CANDIDATE_SLOTS], int& lastHttpCode, String& serviceError) {
  serviceError = "";
  NetworkGuard networkGuard(30000UL);
  if (!networkGuard) { serviceError = "network busy"; return false; }

#if DISPLAY_BACKEND_IS_DESKTOP
  WiFiClientSecure client;
  client.setInsecure();
  HTTPClient https;
  https.setConnectTimeout((int)TRAFFIC_HTTP_CONNECT_TIMEOUT_MS);
  https.setTimeout((int)TRAFFIC_HTTP_READ_TIMEOUT_MS);
  https.setReuse(false);
  https.setUserAgent(String("MMDVM-Display/") + DISPLAY_VERSION);
  const String url = String(TRAFFIC_API_BASE_URL) + road + "/services/" + serviceName;
  if (!https.begin(client, url)) { serviceError = "HTTPS begin failed"; client.stop(); return false; }
  https.addHeader("Accept", "application/json");
  int code = https.GET();
  lastHttpCode = code;
  if (code == HTTP_CODE_NO_CONTENT) { https.end(); client.stop(); return true; }
  if (code != HTTP_CODE_OK) {
    serviceError = code > 0 ? String("HTTP ") + String(code) : String("HTTPS error ") + String(code);
    https.end();
    client.stop();
    return false;
  }

  const String payload = https.getString();
  https.end();
  client.stop();
  std::string root = (std::string)payload;
  std::string itemsJson;
  if (!desktopDataJsonGetArray(root, arrayKey, itemsJson)) {
    desktopTrace("[DESKTOP][TRAFFIC] JSON array '%s' missing for %s. Snippet: %.220s\n", arrayKey, url.c_str(), root.c_str());
    serviceError = String("JSON array missing: ") + arrayKey;
    return false;
  }

  size_t pos = 0;
  std::string itemJson;
  while (desktopDataJsonNextObject(itemsJson, pos, itemJson)) {
    if (desktopTrafficJsonBool(itemJson, "future")) continue;

    TrafficCandidate candidate;
    candidate.valid = true;
    candidate.priority = basePriority;
    candidate.road = road;
    candidate.service = serviceName;
    candidate.identifier = desktopTrafficJsonValue(itemJson, "identifier");
    candidate.title = desktopTrafficJsonValue(itemJson, "title");
    candidate.subtitle = desktopTrafficJsonValue(itemJson, "subtitle");
    candidate.timestamp = desktopTrafficJsonValue(itemJson, "startTimestamp");
    candidate.blocked = desktopTrafficJsonBool(itemJson, "isBlocked");
    if (candidate.blocked) candidate.priority += 100;

    std::string descriptionsJson;
    if (desktopDataJsonGetArray(itemJson, "description", descriptionsJson)) {
      candidate.detail = selectDesktopTrafficDescription(descriptionsJson, candidate.title, candidate.subtitle);
    }

    std::string coordinateJson;
    if (desktopDataJsonGetObject(itemJson, "coordinate", coordinateJson)) {
      String latText = desktopTrafficJsonValue(coordinateJson, "lat");
      String lonText = desktopTrafficJsonValue(coordinateJson, "long");
      candidate.hasCoordinate = trafficTryCoordinates(latText, lonText, candidate.lat, candidate.lon);
    }
    if (request.hasLocation) {
      if (!candidate.hasCoordinate) continue;
      candidate.distanceKm = aprsDistanceKm(request.lat, request.lon, candidate.lat, candidate.lon);
      if (candidate.distanceKm > request.radiusKm) continue;
    }
    if (!candidate.title.length() && !candidate.subtitle.length() && !candidate.detail.length()) continue;
    insertTrafficCandidate(slots, candidate, request.hasLocation);
  }
  return true;
#else
  TrafficTlsMemoryLease tlsMemoryLease;

  WiFiClientSecure client;
  client.setInsecure();
  client.setTimeout(TRAFFIC_HTTP_READ_TIMEOUT_MS);
  client.setHandshakeTimeout(30);

  const String path = String("/o/autobahn/") + road + "/services/" + serviceName;
  const String url = String("https://") + TRAFFIC_API_HOST + path;
  const size_t tlsHeapBefore = ESP.getFreeHeap();
  const size_t tlsLargestBefore = heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
  Serial.printf("[TRAFFIC] TLS pre-connect %s %s: heap=%u largest=%u\n",
                road.c_str(), serviceName, (unsigned)tlsHeapBefore, (unsigned)tlsLargestBefore);
  if (tlsHeapBefore < 42000 || tlsLargestBefore < 24000) {
    serviceError = String("Traffic low TLS memory ") + String((unsigned)tlsLargestBefore / 1024U) + " KB";
    lastHttpCode = HTTPC_ERROR_TOO_LESS_RAM;
    client.stop();
    return false;
  }
  bool connected = false;
#if defined(ESP_ARDUINO_VERSION_MAJOR) && ESP_ARDUINO_VERSION_MAJOR >= 3
  connected = client.connect(request.apiIp, 443, TRAFFIC_API_HOST, nullptr, nullptr, nullptr) == 1;
#else
  connected = client.connect(TRAFFIC_API_HOST, 443) == 1;
#endif
  if (!connected) {
    char tlsText[160] = {0};
    const int tlsError = client.lastError(tlsText, sizeof(tlsText));
    Serial.printf("[TRAFFIC] TLS connect failed: host=%s ip=%s tls=%d (%s) heap=%u largest=%u\n",
                  TRAFFIC_API_HOST, request.apiIp.toString().c_str(), tlsError,
                  tlsText[0] ? tlsText : "no TLS detail",
                  (unsigned)ESP.getFreeHeap(),
                  (unsigned)heap_caps_get_largest_free_block(MALLOC_CAP_8BIT));

    WiFiClient tcpProbe;
    const bool tcpOk = tcpProbe.connect(request.apiIp, 443);
    tcpProbe.stop();
    if (tcpOk) {
      serviceError = tlsError < 0 ? String("Traffic TLS ") + String(tlsError) : String("Traffic TLS handshake failed");
    } else {
      serviceError = "Traffic TCP 443 failed";
    }
    lastHttpCode = HTTPC_ERROR_CONNECTION_REFUSED;
    client.stop();
    return false;
  }

  Serial.printf("[TRAFFIC] TLS connected: %s -> %s:443 heap=%u largest=%u\n",
                TRAFFIC_API_HOST, request.apiIp.toString().c_str(),
                (unsigned)ESP.getFreeHeap(),
                (unsigned)heap_caps_get_largest_free_block(MALLOC_CAP_8BIT));

  client.print("GET ");
  client.print(path);
  client.print(" HTTP/1.0\r\nHost: ");
  client.print(TRAFFIC_API_HOST);
  client.print("\r\nUser-Agent: MMDVM-Display/");
  client.print(DISPLAY_VERSION);
  client.print("\r\nAccept: application/json\r\nAccept-Encoding: identity\r\nConnection: close\r\n\r\n");

  String statusLine = client.readStringUntil('\n');
  statusLine.trim();
  if (!statusLine.startsWith("HTTP/")) {
    serviceError = statusLine.length() ? String("Traffic bad HTTP status") : String("Traffic HTTP timeout");
    lastHttpCode = HTTPC_ERROR_READ_TIMEOUT;
    Serial.printf("[TRAFFIC] bad/empty HTTP status from %s: '%s'\n", url.c_str(), statusLine.c_str());
    client.stop();
    return false;
  }
  const int firstSpace = statusLine.indexOf(' ');
  const int secondSpace = firstSpace >= 0 ? statusLine.indexOf(' ', firstSpace + 1) : -1;
  const int code = firstSpace >= 0 ? statusLine.substring(firstSpace + 1, secondSpace > firstSpace ? secondSpace : statusLine.length()).toInt() : 0;
  lastHttpCode = code;

  bool headerComplete = false;
  while (client.connected() || client.available()) {
    String headerLine = client.readStringUntil('\n');
    if (!headerLine.length() && !client.available()) break;
    headerLine.trim();
    if (!headerLine.length()) { headerComplete = true; break; }
  }
  if (!headerComplete) {
    serviceError = "Traffic HTTP header timeout";
    client.stop();
    return false;
  }
  if (code == HTTP_CODE_NO_CONTENT) { client.stop(); return true; }
  if (code != HTTP_CODE_OK) {
    serviceError = code > 0 ? String("HTTP ") + String(code) : String("Traffic HTTP status error");
    client.stop();
    return false;
  }

  Stream& stream = client;
  if (!trafficSeekTopLevelArray(stream)) {
    serviceError = "JSON array not found";
    client.stop();
    return false;
  }

  DynamicJsonDocument filter(768);
  filter["identifier"] = true;
  filter["title"] = true;
  filter["subtitle"] = true;
  filter["startTimestamp"] = true;
  filter["isBlocked"] = true;
  filter["future"] = true;
  filter["description"] = true;
  JsonObject filterCoordinate = filter.createNestedObject("coordinate");
  filterCoordinate["lat"] = true;
  filterCoordinate["long"] = true;

  DynamicJsonDocument itemDoc(4096);
  uint16_t parsedItems = 0;
  while (true) {
    int token = -1;
    if (!trafficReadNextArrayToken(stream, token)) {
      serviceError = "JSON stream timeout";
      client.stop();
      return false;
    }
    if (token == ']') {
      trafficStreamRead(stream);
      break;
    }
    if (token != '{') {
      serviceError = String("unexpected JSON token ") + String((char)token);
      client.stop();
      return false;
    }

    itemDoc.clear();
    DeserializationError error = deserializeJson(itemDoc, stream, DeserializationOption::Filter(filter));
    if (error) {
      serviceError = String("JSON ") + error.c_str();
      client.stop();
      return false;
    }
    ++parsedItems;

    JsonObject item = itemDoc.as<JsonObject>();
    if (item.isNull()) continue;
    JsonVariantConst futureValue = item["future"];
    String futureText = cleanTrafficText(futureValue.as<String>());
    bool isFuture = (futureValue.is<bool>() && futureValue.as<bool>()) || futureText.equalsIgnoreCase("true");
    if (isFuture) continue;

    TrafficCandidate candidate;
    candidate.valid = true;
    candidate.priority = basePriority;
    candidate.road = road;
    candidate.service = serviceName;
    candidate.identifier = cleanTrafficText(item["identifier"].as<String>());
    candidate.title = cleanTrafficText(item["title"].as<String>());
    candidate.subtitle = cleanTrafficText(item["subtitle"].as<String>());
    candidate.timestamp = cleanTrafficText(item["startTimestamp"].as<String>());
    candidate.detail = selectTrafficDescription(item["description"].as<JsonArray>(), candidate.title, candidate.subtitle);

    JsonVariantConst blockedValue = item["isBlocked"];
    String blockedText = cleanTrafficText(blockedValue.as<String>());
    candidate.blocked = (blockedValue.is<bool>() && blockedValue.as<bool>()) || blockedText.equalsIgnoreCase("true");
    if (candidate.blocked) candidate.priority += 100;

    JsonObject coordinate = item["coordinate"].as<JsonObject>();
    String latText = cleanTrafficText(coordinate["lat"].as<String>());
    String lonText = cleanTrafficText(coordinate["long"].as<String>());
    candidate.hasCoordinate = trafficTryCoordinates(latText, lonText, candidate.lat, candidate.lon);
    if (request.hasLocation) {
      if (!candidate.hasCoordinate) continue;
      candidate.distanceKm = aprsDistanceKm(request.lat, request.lon, candidate.lat, candidate.lon);
      if (candidate.distanceKm > request.radiusKm) continue;
    }
    if (!candidate.title.length() && !candidate.subtitle.length() && !candidate.detail.length()) continue;
    insertTrafficCandidate(slots, candidate, request.hasLocation);
    delay(0);
  }

  client.stop();
  delay(20);
  Serial.printf("[TRAFFIC] %s %s: parsed %u items, heap=%u, largest=%u\n",
                road.c_str(), serviceName, (unsigned)parsedItems,
                (unsigned)ESP.getFreeHeap(),
                (unsigned)heap_caps_get_largest_free_block(MALLOC_CAP_8BIT));
  return true;
#endif
}
static String formatTrafficCandidate(const TrafficCandidate& candidate, bool includeDistance) {
  String location = candidate.title;
  if (candidate.subtitle.length() && location.indexOf(candidate.subtitle) < 0) {
    if (location.length()) location += " / ";
    location += candidate.subtitle;
  }
  if (!location.length()) location = candidate.road;
  String result = candidate.road + ": " + location;
  if (includeDistance && candidate.hasCoordinate) result += " (" + String((int)lroundf(candidate.distanceKm)) + " km)";
  if (candidate.detail.length() && result.indexOf(candidate.detail) < 0) result += " - " + candidate.detail;
  result = cleanTrafficText(result);
  if (result.length() > 300) result = result.substring(0, 297) + "...";
  return result;
}

static bool fetchAutobahnTraffic(const TrafficTaskRequest& request, String& resultText, String& errorText, int& lastHttpCode) {
#ifndef USE_DESKTOP
  if (!request.apiIpValid) {
    errorText = "Traffic DNS address missing";
    lastHttpCode = HTTPC_ERROR_CONNECTION_REFUSED;
    return false;
  }
#endif
  String roads[TRAFFIC_MAX_ROADS];
  uint8_t roadCount = parseTrafficRoadList(request.roads, roads);
  if (!roadCount) { errorText = "no valid highways configured"; return false; }
  TrafficCandidate slots[TRAFFIC_CANDIDATE_SLOTS];
  bool anySuccessfulRequest = false;
  for (uint8_t i = 0; i < roadCount; ++i) {
#if DISPLAY_BACKEND_IS_DESKTOP
    if (!desktopRunning()) { errorText = "desktop closing"; return false; }
#endif
    String serviceError;
    if (fetchAutobahnTrafficService(request, roads[i], "warning", "warning", 20, slots, lastHttpCode, serviceError)) anySuccessfulRequest = true;
    else if (serviceError.length()) errorText = serviceError;
#if DISPLAY_BACKEND_IS_DESKTOP
    if (!desktopRunning()) { errorText = "desktop closing"; return false; }
#endif
    serviceError = "";
    if (fetchAutobahnTrafficService(request, roads[i], "closure", "closure", 30, slots, lastHttpCode, serviceError)) anySuccessfulRequest = true;
    else if (serviceError.length()) errorText = serviceError;
#if DISPLAY_BACKEND_IS_DESKTOP
    if (!desktopRunning()) { errorText = "desktop closing"; return false; }
#endif
    serviceError = "";
    if (fetchAutobahnTrafficService(request, roads[i], "roadworks", "roadworks", 10, slots, lastHttpCode, serviceError)) anySuccessfulRequest = true;
    else if (serviceError.length()) errorText = serviceError;
  }
  if (!anySuccessfulRequest) {
    if (!errorText.length()) errorText = lastHttpCode ? String("Autobahn API HTTP ") + String(lastHttpCode) : String("Autobahn API unavailable");
    return false;
  }

  resultText = "TRAFFIC: ";
  uint8_t added = 0;
  for (uint8_t i = 0; i < TRAFFIC_CANDIDATE_SLOTS && added < TRAFFIC_MAX_RESULTS; ++i) {
    if (!slots[i].valid) continue;
    if (added) resultText += "  |  ";
    resultText += formatTrafficCandidate(slots[i], request.hasLocation);
    ++added;
  }
  if (!added) {
    resultText += request.hasLocation ? String("No current incidents within ") + request.radiusKm + " km on " + trafficRoadSummary(roads, roadCount)
                                      : String("No current incidents on ") + trafficRoadSummary(roads, roadCount);
  }
  return true;
}

static void publishTrafficTaskResult(const TrafficTaskRequest& request, bool success, const String& text, const String& error, int httpCode) {
  ensureTrafficMutex();
  if (trafficMutex && xSemaphoreTakeRecursive(trafficMutex, portMAX_DELAY) == pdTRUE) {
    trafficPendingSuccess = success;
    trafficPendingText = text;
    trafficPendingError = error;
    trafficPendingHttpCode = httpCode;
    trafficPendingGeneration = request.generation;
    trafficPendingLocationSource = request.locationSource;
    trafficResultReady = true;
    trafficTaskActive = false;
    trafficTaskHandle = nullptr;
    xSemaphoreGiveRecursive(trafficMutex);
  } else {
    trafficTaskActive = false;
    trafficTaskHandle = nullptr;
  }
}

#ifndef USE_DESKTOP
static void trafficFetchTask(void* parameter) {
  TrafficTaskRequest* request = static_cast<TrafficTaskRequest*>(parameter);
  if (!request) {
    trafficTaskActive = false;
    trafficTaskHandle = nullptr;
    vTaskDelete(nullptr);
    return;
  }

  Serial.printf("[TRAFFIC][V13][ASYNC] worker start: heap=%u largest=%u stack=%u hwm=%u\n",
                (unsigned)ESP.getFreeHeap(),
                (unsigned)heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT),
                (unsigned)TRAFFIC_TASK_STACK_SIZE,
                (unsigned)uxTaskGetStackHighWaterMark(nullptr));

  String text;
  String error;
  int httpCode = 0;
  const bool success = WiFi.status() == WL_CONNECTED && fetchAutobahnTraffic(*request, text, error, httpCode);

  const unsigned stackHwm = (unsigned)uxTaskGetStackHighWaterMark(nullptr);
  Serial.printf("[TRAFFIC][V13][ASYNC] worker complete: ok=%d http=%d heap=%u largest=%u stack_hwm=%u\n",
                success ? 1 : 0, httpCode,
                (unsigned)ESP.getFreeHeap(),
                (unsigned)heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT),
                stackHwm);
  if (stackHwm < 1024U) {
    Serial.printf("[TRAFFIC][V13][WARN] worker stack margin low: %u bytes\n", stackHwm);
  }

  trafficNetworkCooldownUntil = millis() + 600UL;
  publishTrafficTaskResult(*request, success, text, error, httpCode);
  delete request;
  vTaskDelete(nullptr);
}
#else
static void desktopTrafficFetchTask(TrafficTaskRequest* request) {
  if (!request) { trafficTaskActive = false; return; }
  String text;
  String error;
  int httpCode = 0;
  bool success = fetchAutobahnTraffic(*request, text, error, httpCode);
  publishTrafficTaskResult(*request, success, text, error, httpCode);
  delete request;
}
#endif

static void processTrafficTaskResult() {
  ensureTrafficMutex();
  if (!trafficMutex || xSemaphoreTakeRecursive(trafficMutex, 0) != pdTRUE) return;
  if (!trafficResultReady) { xSemaphoreGiveRecursive(trafficMutex); return; }
  bool success = trafficPendingSuccess;
  String text = trafficPendingText;
  String error = trafficPendingError;
  String source = trafficPendingLocationSource;
  int httpCode = trafficPendingHttpCode;
  uint32_t generation = trafficPendingGeneration;
  trafficResultReady = false;
  trafficPendingText = "";
  trafficPendingError = "";
  xSemaphoreGiveRecursive(trafficMutex);

  if (generation != trafficState.generation) return;
  trafficState.fetchInProgress = false;
  trafficState.lastHttpCode = httpCode;
  trafficState.locationSource = source;
  if (success) {
    trafficState.valid = true;
    trafficState.text = text;
    trafficState.error = "";
    trafficState.lastSuccessMillis = millis();
    trafficState.nextAttemptMillis = millis() + max(60000UL, (unsigned long)cfg.trafficRefreshMinutes * 60000UL);
  } else {
    trafficState.valid = false;
    trafficState.error = error.length() ? error : String("update failed");
    trafficState.nextAttemptMillis = millis() + TRAFFIC_RETRY_INTERVAL_MS;
  }
  footerDirty = true;
}

static bool startTrafficFetch() {
  if (!cfg.trafficEnabled || trafficTaskActive || trafficState.fetchInProgress) return false;
#ifndef USE_DESKTOP
  const size_t freeHeap = ESP.getFreeHeap();
  const size_t largestBlock = heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
  if (!trafficTlsReserve) {
    if (trafficTlsReserveAcquire("prepare first fetch")) {
      trafficState.error = "preparing TLS memory";
      trafficState.nextAttemptMillis = millis() + 500UL;
      footerDirty = true;
      return false;
    }
  }
  if (freeHeap < 28000 || largestBlock < 9000) {
    trafficState.error = String("low base memory largest ") + String((unsigned)largestBlock / 1024U) + " KB";
    trafficState.nextAttemptMillis = millis() + TRAFFIC_RETRY_INTERVAL_MS;
    Serial.printf("[TRAFFIC] fetch skipped before reserve release: free heap=%u largest=%u reserve=%d\n",
                  (unsigned)freeHeap, (unsigned)largestBlock, trafficTlsReserve ? 1 : 0);
    return false;
  }
#endif
  TrafficTaskRequest* request = new (std::nothrow) TrafficTaskRequest();
  if (!request) { trafficState.error = "not enough memory"; trafficState.nextAttemptMillis = millis() + TRAFFIC_RETRY_INTERVAL_MS; return false; }
  request->roads = cfg.trafficRoads;
  request->radiusKm = cfg.trafficRadiusKm;
  request->generation = trafficState.generation;
  request->hasLocation = trafficResolveLocation(request->lat, request->lon, request->locationSource);
  if (!request->hasLocation) request->locationSource = "Highway list only";
#ifndef USE_DESKTOP
  String dnsError;
  if (!prepareTrafficApiDns(request->apiIp, dnsError)) {
    trafficState.error = dnsError.length() ? dnsError : String("Traffic DNS failed");
    trafficState.lastHttpCode = HTTPC_ERROR_CONNECTION_REFUSED;
    trafficState.nextAttemptMillis = millis() + TRAFFIC_RETRY_INTERVAL_MS;
    delete request;
    footerDirty = true;
    return false;
  }
  request->apiIpValid = true;
#endif

  trafficState.fetchInProgress = true;
  trafficState.lastAttemptMillis = millis();
  trafficState.locationSource = request->locationSource;
  trafficTaskActive = true;
  footerDirty = true;
#ifndef USE_DESKTOP
  BaseType_t rc = xTaskCreatePinnedToCore(trafficFetchTask, "autobahnTraffic",
                                          TRAFFIC_TASK_STACK_SIZE, request,
                                          TRAFFIC_TASK_PRIORITY, &trafficTaskHandle,
                                          TRAFFIC_TASK_CORE);
  if (rc != pdPASS) {
    delete request;
    trafficTaskActive = false;
    trafficState.fetchInProgress = false;
    trafficState.error = "could not start traffic task";
    trafficState.nextAttemptMillis = millis() + TRAFFIC_RETRY_INTERVAL_MS;
    Serial.printf("[TRAFFIC][V13] worker create failed: heap=%u largest=%u stack=%u\n",
                  (unsigned)ESP.getFreeHeap(),
                  (unsigned)heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT),
                  (unsigned)TRAFFIC_TASK_STACK_SIZE);
    return false;
  }
  Serial.printf("[TRAFFIC][V13][ASYNC] task started: heap=%u largest=%u stack=%u\n",
                (unsigned)ESP.getFreeHeap(),
                (unsigned)heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT),
                (unsigned)TRAFFIC_TASK_STACK_SIZE);
  return true;
#else
  try {
    if (trafficDesktopThread.joinable()) trafficDesktopThread.join();
    desktopTrace("[DESKTOP][TRAFFIC] background fetch started for %s (%s).\n", request->roads.c_str(), request->locationSource.c_str());
    trafficDesktopThread = std::thread(desktopTrafficFetchTask, request);
    return true;
  } catch (const std::exception& ex) {
    delete request;
    trafficTaskActive = false;
    trafficState.fetchInProgress = false;
    trafficState.error = String("could not start desktop traffic thread: ") + ex.what();
    trafficState.nextAttemptMillis = millis() + TRAFFIC_RETRY_INTERVAL_MS;
    return false;
  } catch (...) {
    delete request;
    trafficTaskActive = false;
    trafficState.fetchInProgress = false;
    trafficState.error = "could not start desktop traffic thread";
    trafficState.nextAttemptMillis = millis() + TRAFFIC_RETRY_INTERVAL_MS;
    return false;
  }
#endif
}

void pollTrafficDataIfDue() {
  processTrafficTaskResult();
  if (!cfg.trafficEnabled) return;
  if (!wifiOk || setupRequired || apModeActive || wifiConnectInProgress) return;
  if (!trafficState.nextAttemptMillis || (long)(millis() - trafficState.nextAttemptMillis) >= 0) startTrafficFetch();
}

#if DISPLAY_BACKEND_IS_DESKTOP
void shutdownDesktopTrafficTask() {
  gDesktopRunning = false;
  if (trafficDesktopThread.joinable()) {
    desktopTrace("[DESKTOP][TRAFFIC] waiting for background fetch to stop.\n");
    trafficDesktopThread.join();
  }
  processTrafficTaskResult();
}
#endif
#endif

float aprsBearingDeg(float lat1, float lon1, float lat2, float lon2) {
  const float degToRad = 0.017453292519943295f;
  const float radToDeg = 57.29577951308232f;
  float rLat1 = lat1 * degToRad;
  float rLat2 = lat2 * degToRad;
  float dLon = (lon2 - lon1) * degToRad;
  float y = sinf(dLon) * cosf(rLat2);
  float x = cosf(rLat1) * sinf(rLat2) - sinf(rLat1) * cosf(rLat2) * cosf(dLon);
  float bearing = atan2f(y, x) * radToDeg;
  while (bearing < 0.0f) bearing += 360.0f;
  while (bearing >= 360.0f) bearing -= 360.0f;
  return bearing;
}

String aprsCompassPoint(float deg) {
  static const char* points[] = {"N", "NE", "E", "SE", "S", "SW", "W", "NW"};
  int idx = (int)floorf((deg + 22.5f) / 45.0f);
  idx &= 7;
  return String(points[idx]);
}

void aprsClearNearby() {
  for (uint8_t i = 0; i < APRS_NEARBY_MAX; ++i) aprsState.nearby[i] = AprsNearbyRecord();
  aprsState.nearbyCount = 0;
  aprsState.nearbyValid = false;
  aprsState.nearbyError = "";
}

void aprsInsertNearbySorted(const AprsNearbyRecord& rec) {
  if (!rec.valid) return;
  uint8_t pos = aprsState.nearbyCount;
  if (pos < APRS_NEARBY_MAX) {
    aprsState.nearbyCount++;
  } else if (rec.distanceKm >= aprsState.nearby[APRS_NEARBY_MAX - 1].distanceKm) {
    return;
  } else {
    pos = APRS_NEARBY_MAX - 1;
  }

  while (pos > 0 && rec.distanceKm < aprsState.nearby[pos - 1].distanceKm) {
    aprsState.nearby[pos] = aprsState.nearby[pos - 1];
    pos--;
  }
  aprsState.nearby[pos] = rec;
}

String aprsFormatEpoch(const String& epochText) {
  String raw = trimSafe(epochText);
  if (!raw.length()) return "";
  unsigned long epochValue = strtoul(raw.c_str(), nullptr, 10);
  if (!epochValue) return raw;

  time_t t = (time_t)epochValue;
  struct tm tmValue;
  if (cfg.apiUtcToLocalTime) localtime_r(&t, &tmValue);
  else gmtime_r(&t, &tmValue);
  return formatApiDateTime(tmValue);
}

String aprsIconPath(const String& symbol) {
  String raw = trimSafe(symbol);
  if (raw.length() < 2) return "";

  char tableChar = raw.charAt(0);
  char symbolChar = raw.charAt(1);
  const char* rows[] = {
    "!\"#$%&'()*+,-./0",
    "123456789:;<=>?@",
    "ABCDEFGHIJKLMNOP",
    "QRSTUVWXYZ[\\]^_`",
    "abcdefghijklmnop",
    "qrstuvwxyz{|}~"
  };

  int row = -1;
  int col = -1;
  for (uint8_t r = 0; r < 6 && row < 0; ++r) {
    const char* found = strchr(rows[r], symbolChar);
    if (found) {
      row = r;
      col = (int)(found - rows[r]);
    }
  }
  if (row < 0 || col < 0) return "";

  if (tableChar != '/') row += 6;

  String path = "/aprs/" + String(col) + String(row) + ".png";
  return storageExists(path.c_str()) ? path : "";
}

bool drawAprsIcon(const String& symbol, int x, int y, uint16_t bg565) {
  String icon = aprsIconPath(symbol);
  if (icon.length()) return drawPngFromSD(icon.c_str(), x, y, 32, 32, bg565);

  tft.fillCircle(x + 16, y + 16, 10, bg565);
  tft.drawCircle(x + 16, y + 16, 10, theme.border);
  tft.fillCircle(x + 16, y + 16, 4, theme.accent);
  return false;
}

bool isLiveActive() {
  if (!liveRecord.valid) return false;
  return (millis() - liveRecordMillis) <= cfg.callsignHoldMs;
}

String liveStatusText(bool active, const HeardRecord& rec) {
  String status = trimSafe(hotspotStatusText);
  if (status.length()) {
    if (status.equalsIgnoreCase("Listening")) {
      String mode = normalizeModeName(rec.mode);
      if (active && mode.length()) {
        String ts = dmrTimeslotLabel(rec);
        return "Mode: " + mode + (ts.length() ? String(" ") + ts : String(""));
      }
      return "Listening";
    }
    return status;
  }

  String mode = normalizeModeName(rec.mode);
  if (active && mode.length()) {
    String ts = dmrTimeslotLabel(rec);
    return "Mode: " + mode + (ts.length() ? String(" ") + ts : String(""));
  }
  return active ? "RX ACTIVE" : "MMDVM IDLE";
}

void setDefaultTheme() {
  theme.bg        = TFT_BLACK;
  theme.panel     = 0x18C3;
  theme.panel2    = 0x2104;
  theme.border    = TFT_DARKGREY;
  theme.text      = TFT_WHITE;
  theme.subtext   = TFT_LIGHTGREY;
  theme.accent    = TFT_CYAN;
  theme.good      = TFT_GREEN;
  theme.warn      = TFT_YELLOW;
  theme.bad       = TFT_RED;
  theme.live      = 0xFBE0;
  theme.rx        = TFT_GREEN;
  theme.tx        = TFT_BLUE;
  theme.tabIdle   = 0x39C7;
  theme.tabActive = 0x059F;
}

uint16_t mix565(uint16_t a, uint16_t b, float t) {
  t = constrain(t, 0.0f, 1.0f);

  uint8_t ar = (a >> 11) & 0x1F;
  uint8_t ag = (a >> 5)  & 0x3F;
  uint8_t ab = a & 0x1F;

  uint8_t br = (b >> 11) & 0x1F;
  uint8_t bg = (b >> 5)  & 0x3F;
  uint8_t bb = b & 0x1F;

  uint8_t rr = ar + (int)((br - ar) * t);
  uint8_t rg = ag + (int)((bg - ag) * t);
  uint8_t rb = ab + (int)((bb - ab) * t);

  return (rr << 11) | (rg << 5) | rb;
}

void applyBaseThemeColor(const String& baseColorHex) {
  uint16_t base;
  if (!parseHexColor(baseColorHex, base)) return;

  theme.accent    = base;
  theme.tabActive = base;
  theme.warn      = mix565(base, TFT_YELLOW, 0.35f);
  theme.good      = mix565(base, TFT_GREEN, 0.60f);
  theme.bad       = mix565(base, TFT_RED, 0.65f);
  theme.live      = mix565(base, TFT_WHITE, 0.40f);
  theme.tx        = mix565(base, TFT_BLUE, 0.55f);
  theme.rx        = mix565(base, TFT_GREEN, 0.45f);
  theme.panel     = mix565(TFT_BLACK, base, 0.16f);
  theme.panel2    = mix565(TFT_BLACK, base, 0.10f);
  theme.border    = mix565(base, TFT_WHITE, 0.22f);
  theme.tabIdle   = mix565(TFT_BLACK, base, 0.24f);
  theme.subtext   = mix565(TFT_LIGHTGREY, base, 0.08f);
}

void fillSoftPanel(int x, int y, int w, int h, uint16_t fill, uint16_t border, int radius = 10) {
  int rr = max(1, UR(radius));
  tft.fillRoundRect(x, y, w, h, rr, fill);
  tft.drawRoundRect(x, y, w, h, rr, border);
  if (w > 2 && h > 2) {
    tft.drawRoundRect(x + 1, y + 1, w - 2, h - 2, rr, mix565(fill, TFT_WHITE, 0.10f));
  }
}

void drawInfoRow(int x, int y, int w, const String& label, const String& value,
                 uint16_t labelBg, uint16_t valueBg, uint16_t labelColor, uint16_t valueColor) {
  const int labelW = UW(76);
  const int rowH = UH(22);
  const int gap = UW(4);
  const int valueX = x + labelW + gap;

  fillSoftPanel(x, y, labelW, rowH, labelBg, theme.border, 5);
  fillSoftPanel(valueX, y, w - labelW - gap, rowH, valueBg, theme.border, 5);

  tft.setTextDatum(ML_DATUM);
  tft.setTextFont(2);

  tft.setTextColor(labelColor, labelBg);
  tft.drawString(label, x + UW(8), y + rowH / 2);

  tft.setTextColor(valueColor, valueBg);
  String clipped = value;
  int maxChars = max(4, (w - labelW - UW(16)) / 6);
  if (maxChars > 4 && (int)clipped.length() > maxChars) clipped = clipped.substring(0, maxChars - 1) + "~";
  tft.drawString(clipped, valueX + UW(8), y + rowH / 2);
}

String fitTextInCurrentFont(const String& input, int maxWidth);
String fitTextSliceInCurrentFont(const String& input, int maxWidth);
void drawWrappedTextWindowCurrentFont(const String& input, int x, int y, int maxWidth, int firstLine, int visibleLines, int lineHeight);

void drawInfoRowSized(int x, int y, int w, int labelW, const String& label, const String& value,
                      uint16_t labelBg, uint16_t valueBg, uint16_t labelColor, uint16_t valueColor) {
  const int rowH = UH(22);
  const int gap = UW(4);
  labelW = constrain(labelW, UW(28), max(UW(28), w - gap - UW(36)));
  const int valueX = x + labelW + gap;
  const int valueW = max(UW(24), w - labelW - gap);

  fillSoftPanel(x, y, labelW, rowH, labelBg, theme.border, 5);
  fillSoftPanel(valueX, y, valueW, rowH, valueBg, theme.border, 5);

  tft.setTextDatum(ML_DATUM);
  tft.setTextFont(2);

  tft.setTextColor(labelColor, labelBg);
  tft.drawString(fitTextInCurrentFont(label, max(UW(8), labelW - UW(12))), x + UW(6), y + rowH / 2);

  tft.setTextColor(valueColor, valueBg);
  tft.drawString(fitTextInCurrentFont(value.length() ? value : String("-"), max(UW(8), valueW - UW(14))), valueX + UW(7), y + rowH / 2);
}

String normalizeSingleLineText(const String& input) {
  String value = trimSafe(input);
  value.replace("\r", " ");
  value.replace("\n", " ");
  while (value.indexOf("  ") >= 0) value.replace("  ", " ");
  return trimSafe(value);
}

void drawWrappedTextInCurrentFont(const String& input, int x, int y, int maxWidth, int maxLines, int lineHeight) {
  String text = normalizeSingleLineText(input);
  if (!text.length()) text = "-";
  if (maxWidth <= 0 || maxLines <= 0) return;

  int pos = 0;
  const int len = text.length();

  for (int line = 0; line < maxLines; line++) {
    while (pos < len && text.charAt(pos) == ' ') pos++;
    if (pos >= len) return;

    if (line == maxLines - 1) {
      tft.drawString(fitTextInCurrentFont(text.substring(pos), maxWidth), x, y + line * lineHeight);
      return;
    }

    String out = "";
    while (pos < len) {
      while (pos < len && text.charAt(pos) == ' ') pos++;
      if (pos >= len) break;

      int nextSpace = text.indexOf(' ', pos);
      if (nextSpace < 0) nextSpace = len;
      String word = text.substring(pos, nextSpace);
      String candidate = out.length() ? (out + " " + word) : word;

      if (tft.textWidth(candidate) <= maxWidth) {
        out = candidate;
        pos = nextSpace + 1;
        continue;
      }

      if (!out.length()) {
        out = fitTextSliceInCurrentFont(word, maxWidth);
        pos += out.length();
      }
      break;
    }

    if (!out.length()) return;
    tft.drawString(out, x, y + line * lineHeight);
  }
}

String fitTextInCurrentFont(const String& input, int maxWidth) {
  String value = trimSafe(input);
  if (!value.length()) value = "-";
  if (maxWidth <= 0 || tft.textWidth(value) <= maxWidth) return value;

  while (value.length() > 1) {
    value.remove(value.length() - 1);
    String trial = value + "~";
    if (tft.textWidth(trial) <= maxWidth) return trial;
  }

  return String("~");
}

String fitTextSliceInCurrentFont(const String& input, int maxWidth) {
  String out = "";
  if (maxWidth <= 0) return out;

  for (size_t i = 0; i < input.length(); i++) {
    String trial = out + input.charAt(i);
    if (trial.length() && tft.textWidth(trial) > maxWidth) break;
    out = trial;
  }

  while (out.length() && tft.textWidth(out) > maxWidth) {
    out.remove(out.length() - 1);
  }

  return out;
}

String scrollingTextFrameInCurrentFont(const String& input, int maxWidth) {
  String value = trimSafe(input);
  if (!value.length()) value = "-";
  if (maxWidth <= 0) return "";
  if (tft.textWidth(value) <= maxWidth) return value;
  if (!cfg.scrollingTextEnabled) return fitTextInCurrentFont(value, maxWidth);

  scrollingTextActiveFrame = true;

  const String gap = "   ";
  String loopText = value + gap;
  unsigned long cycle = (unsigned long)loopText.length();
  if (!cycle) return "";

  int offset = (int)((millis() / SCROLL_TEXT_STEP_MS) % cycle);
  String rotated = loopText.substring(offset) + loopText.substring(0, offset) + value + gap;
  return fitTextSliceInCurrentFont(rotated, maxWidth);
}

String forcedScrollingTextFrameInCurrentFont(const String& input, int maxWidth) {
  String value = trimSafe(input);
  if (!value.length()) value = "-";
  if (maxWidth <= 0) return "";
  if (tft.textWidth(value) <= maxWidth) return value;

  const String gap = "   ";
  String loopText = value + gap;
  unsigned long cycle = (unsigned long)loopText.length();
  if (!cycle) return "";

  int offset = (int)((millis() / SCROLL_TEXT_STEP_MS) % cycle);
  String rotated = loopText.substring(offset) + loopText.substring(0, offset) + value + gap;
  return fitTextSliceInCurrentFont(rotated, maxWidth);
}

void drawScrollingTextInCurrentFont(const String& value, int x, int y, int maxWidth) {
  tft.drawString(scrollingTextFrameInCurrentFont(value, maxWidth), x, y);
}

void drawCompactValueBox(int x, int y, int w, int h,
                         const String& label, const String& value,
                         int labelFont, int valueFont, int valueXOffset,
                         uint16_t labelColor, uint16_t valueColor,
                         bool scrollValue = false) {
  fillSoftPanel(x, y, w, h, theme.panel2, theme.border, 6);

  const int centerY = y + h / 2;
  tft.setTextDatum(ML_DATUM);

  String boxLabel = trimSafe(label);
  int valueX = x + valueXOffset;
  int valueW = max(UW(12), w - valueXOffset - UW(6));

  if (boxLabel.length()) {
    tft.setTextFont(labelFont);
    tft.setTextColor(labelColor, theme.panel2);
    tft.drawString(boxLabel, x + UW(8), centerY);
  } else {
    valueX = x + UW(8);
    valueW = max(UW(12), w - UW(16));
  }

  tft.setTextFont(valueFont);
  tft.setTextColor(valueColor, theme.panel2);
  String shownValue = scrollValue ? scrollingTextFrameInCurrentFont(value, valueW) : fitTextInCurrentFont(value, valueW);
  tft.drawString(shownValue, valueX, centerY);
}

void drawLiveInfoPanel(int x, int y, int w, int h,
                       const String& callsign, const String& status, const String& target,
                       bool active) {
  fillSoftPanel(x, y, w, h, theme.panel2, theme.border, 10);

  const int flagW = responsiveFlagIconSize();
  const int flagH = flagW;
  const int rowY = y + UH(30);

  String caller = trimSafe(callsign);
  if (!caller.length()) caller = "-";

  String flagCallsign = caller;
  int callerSeparator = flagCallsign.indexOf(" - ");
  if (callerSeparator > 0) flagCallsign = flagCallsign.substring(0, callerSeparator);

  int flagX = x + UW(14);
  int textX = flagX + flagW + UW(10);
  int availableTextW = max(UW(36), w - (textX - x) - UW(10));
  int callerFont = 4;
  caller = fitLivePanelPrimaryText(caller, availableTextW, callerFont);

  int flagY = rowY - flagH / 2 - max(2, UH(4));
#if DISPLAY_BACKEND_IS_GFX_COMPAT
  flagY -= 2;
#endif
  flagY = constrain(flagY, y + UH(4), y + h - flagH - UH(4));
  drawFlagForCallsign(flagX, flagY, flagW, flagH, flagCallsign, theme.panel2);

  tft.setTextFont(callerFont);
  tft.setTextDatum(ML_DATUM);
  tft.setTextColor(active ? theme.warn : theme.text, theme.panel2);
#if DISPLAY_BACKEND_IS_GFX_COMPAT
  int callerTextY = rowY - (callerFont >= 4 ? UH(10) : (callerFont == 2 ? UH(9) : UH(7)));
#else
  int callerTextY = rowY - (callerFont >= 4 ? UH(8) : (callerFont == 2 ? UH(7) : UH(5)));
#endif
  tft.drawString(caller, textX, callerTextY);

  int metaY = y + h - UH(28);
  int statusW = (w - UW(22)) / 2;
  int targetW = w - UW(22) - statusW;
  int statusX = x + UW(8);
  int targetX = statusX + statusW + UW(6);
  int metaH = UH(24);

  String statusText = status.length() ? status : "-";
  String targetText = target.length() ? target : "-";

  drawCompactValueBox(statusX, metaY, statusW, metaH, "", statusText,
                      1, 2, UW(8), theme.warn, active ? theme.good : theme.text, true);
  drawCompactValueBox(targetX, metaY, targetW, metaH, "", targetText,
                      1, 2, UW(8), theme.warn, theme.text, true);

  tft.setTextDatum(TL_DATUM);
}

void drawDmrTimeslotRow(int x, int y, int w, int h, uint8_t slot) {
  const HeardRecord& rec = dmrTimeslotRecord(slot);
  bool slotActive = isDmrTimeslotLiveActive(slot);
  uint16_t rowFill = slotActive ? mix565(theme.panel2, theme.live, 0.12f) : theme.panel2;
  uint16_t rowBorder = slotActive ? theme.warn : theme.border;

  fillSoftPanel(x, y, w, h, rowFill, rowBorder, 8);

  tft.setTextDatum(ML_DATUM);
  tft.setTextFont(2);
  tft.setTextColor(slotActive ? theme.warn : theme.subtext, rowFill);
  tft.drawString(String("TS") + String(slot), x + UW(8), y + h / 2);

  String caller = slotActive ? normalizeHamCallsign(rec.callsign) : String("Idle");
  String target = slotActive ? resolveTargetDisplay(rec) : String("-");
  if (!caller.length()) caller = "-";
  if (!target.length()) target = "-";

  tft.setTextColor(slotActive ? theme.text : theme.subtext, rowFill);
  tft.drawString(clipWithTilde(caller, 11), x + UW(46), y + h / 2);

  tft.setTextColor(slotActive ? theme.good : theme.subtext, rowFill);
  tft.drawString(clipWithTilde(target, 15), x + UW(142), y + h / 2);

  tft.setTextDatum(TL_DATUM);
}

void drawDmrTimeslotLivePanel(int x, int y, int w, int h) {
  fillSoftPanel(x, y, w, h, theme.panel2, theme.border, 10);

  const int gap = UH(4);
  const int rowH = (h - gap - UH(8)) / 2;
  const int rowX = x + UW(6);
  const int rowW = w - UW(12);
  const int rowY1 = y + UH(4);
  const int rowY2 = rowY1 + rowH + gap;

  drawDmrTimeslotRow(rowX, rowY1, rowW, rowH, 1);
  drawDmrTimeslotRow(rowX, rowY2, rowW, rowH, 2);
}

void drawModeButton(int x, int y, int w, int h, const String& label, const ModeStatus& st, bool active) {
  uint16_t textColor = modeColor(st, active);
  uint16_t fill = theme.panel2;
  uint16_t border = active ? mix565(textColor, TFT_WHITE, 0.20f) : theme.border;
  fillSoftPanel(x, y, w, h, fill, border, 8);
  tft.setTextDatum(MC_DATUM);
  tft.setTextColor(textColor, fill);
  tft.setTextFont(2);
  tft.drawString(label, x + w / 2, y + h / 2);
  tft.setTextDatum(TL_DATUM);
}

bool pointInRect(int px, int py, int x, int y, int w, int h) {
  return px >= x && px < (x + w) && py >= y && py < (y + h);
}

ModeStatus* modeStatusFromTouchLabel(const String& label) {
  if (label == "DMR") return &modeDMR;
  if (label == "DSTAR") return &modeDSTAR;
  if (label == "YSF") return &modeYSF;
  if (label == "P25") return &modeP25;
  if (label == "NXDN") return &modeNXDN;
  return nullptr;
}

uint8_t quickActionSlotLimit(bool svxlinkAction, bool dvswitchAction) {
  if (dvswitchAction) return DVSWITCH_ACTION_SLOT_COUNT;
  return svxlinkAction ? SVXLINK_ACTION_SLOT_COUNT : QUICK_ACTION_SLOT_COUNT;
}

bool isQuickActionSlotConfigured(uint8_t slot, bool svxlinkAction, bool dvswitchAction) {
  if (slot >= quickActionSlotLimit(svxlinkAction, dvswitchAction)) return false;
  const QuickActionSlotConfig& qa = dvswitchAction ? cfg.dvswitchActions[slot] : (svxlinkAction ? cfg.svxlinkActions[slot] : cfg.quickActions[slot]);
  return qa.enabled && trimSafe(qa.label).length() && trimSafe(qa.command).length();
}

bool hasConfiguredQuickActions(bool svxlinkAction, bool dvswitchAction) {
  uint8_t limit = quickActionSlotLimit(svxlinkAction, dvswitchAction);
  for (uint8_t i = 0; i < limit; i++) {
    if (isQuickActionSlotConfigured(i, svxlinkAction, dvswitchAction)) return true;
  }
  return false;
}

String quickActionSlotLabel(uint8_t slot, bool svxlinkAction, bool dvswitchAction) {
  if (slot >= quickActionSlotLimit(svxlinkAction, dvswitchAction)) return String("");
  const QuickActionSlotConfig& qa = dvswitchAction ? cfg.dvswitchActions[slot] : (svxlinkAction ? cfg.svxlinkActions[slot] : cfg.quickActions[slot]);
  String label = trimSafe(qa.label);
  if (!label.length()) label = (svxlinkAction || dvswitchAction) ? (String("Preset ") + String(slot + 1)) : (String("Action ") + String(slot + 1));
  return label;
}

String buildWrappedRemoteShellCommand(const String& rawCommand, bool useSudo, const String& sshUser, bool& sendSudoPassword) {
  sendSudoPassword = false;
  String wrapped = "/bin/sh -c " + shellSingleQuote(rawCommand);
  if (useSudo && trimSafe(sshUser) != "root") {
    sendSudoPassword = true;
    return "sudo -S -p '' " + wrapped;
  }
  return wrapped;
}

String buildQuickActionRemoteCommand(uint8_t slot, bool svxlinkAction, bool dvswitchAction, bool& sendSudoPassword, String* errMsg = nullptr) {
  sendSudoPassword = false;
  if (slot >= quickActionSlotLimit(svxlinkAction, dvswitchAction)) {
    if (errMsg) *errMsg = "Invalid quick action slot.";
    return String("");
  }

  const QuickActionSlotConfig& qa = dvswitchAction ? cfg.dvswitchActions[slot] : (svxlinkAction ? cfg.svxlinkActions[slot] : cfg.quickActions[slot]);
  if (!qa.enabled) {
    if (errMsg) *errMsg = "Quick action is disabled.";
    return String("");
  }

  String command = trimSafe(qa.command);
  if (!command.length()) {
    if (errMsg) *errMsg = "Quick action command is empty.";
    return String("");
  }

  return buildWrappedRemoteShellCommand(command, qa.useSudo, dvswitchAction ? cfg.dvswitchSshUser : (svxlinkAction ? cfg.svxlinkSshUser : cfg.pistarSshUser), sendSudoPassword);
}

String hostModeManagerModuleNameFromTouchLabel(const String& label) {
  if (label == "DSTAR") return "D-Star";
  return label;
}

String hostModeManagerPath() {
  return "/usr/local/sbin/pistar-mmdvmhost-module";
}

String hostModeManagerAction(bool enable) {
  return enable ? "Enable" : "Disable";
}

String wpsdGatewayServiceNameFromModuleName(const String& moduleName) {
  String m = normalizeModeName(moduleName);
  if (m == "DSTAR") return "ircddb";
  if (m == "DMR") return "dmr";
  if (m == "YSF") return "ysf";
  if (m == "P25") return "p25";
  if (m == "NXDN") return "nxdn";
  if (m == "POCSAG") return "dapnet";
  return String("");
}

String buildWpsdModeManagerShellCommand(const String& moduleName, const String& action, bool enable) {
  String moduleArg = shellSingleQuote(moduleName);
  String actionArg = shellSingleQuote(action);
  String primaryTool = "/usr/local/sbin/pistar-mmdvmhost-module";
  String fallbackTool = "/usr/local/sbin/wpsd-mode-manager";
  String service = wpsdGatewayServiceNameFromModuleName(moduleName);

  String toolCmd = "if [ -x " + primaryTool + " ]; then " + primaryTool + " " + moduleArg + " " + actionArg + "; ";
  toolCmd += "elif [ -x " + fallbackTool + " ]; then " + fallbackTool + " " + moduleArg + " " + actionArg + "; ";
  toolCmd += "else echo 'No WPSD/Pi-Star mode manager tool found'; exit 127; fi";

  String script;
  if (service.length() && !enable) {
    script += "systemctl stop " + service + "gateway.timer " + service + "gateway.service pistar-watchdog.timer pistar-watchdog.service >/dev/null 2>&1 || true; ";
  }

  script += toolCmd;

  if (service.length() && enable) {
    script += "; systemctl start " + service + "gateway.timer " + service + "gateway.service >/dev/null 2>&1 || true";
    script += "; if ! ls /etc/*_paused >/dev/null 2>&1; then systemctl start pistar-watchdog.timer pistar-watchdog.service >/dev/null 2>&1 || true; fi";
  }

  return "/bin/sh -c " + shellSingleQuote(script);
}

String buildHostModeManagerCommand(const String& label, bool enable) {
  String moduleName = hostModeManagerModuleNameFromTouchLabel(label);
  String action = hostModeManagerAction(enable);
  String baseCmd;

  if (normalizedBackend() == "wpsd") {
    baseCmd = buildWpsdModeManagerShellCommand(moduleName, action, enable);
  } else {
    baseCmd = hostModeManagerPath() + " " + shellSingleQuote(moduleName) + " " + shellSingleQuote(action);
  }

  String sshUser = trimSafe(cfg.pistarSshUser);
  if (!sshUser.length() || sshUser == "root") {
    return baseCmd;
  }

  return "sudo -S -p '' " + baseCmd;
}

bool liveModeButtonTouchHit(int x, int y, String& label) {
  struct Btn { const char* label; int x; int y; int w; int h; };
  const Btn buttons[] = {
    {"DMR",   UX(10), UY(38), UW(70), UH(20)},
    {"DSTAR", UX(86), UY(38), UW(70), UH(20)},
    {"YSF",   UX(10), UY(62), UW(70), UH(20)},
    {"P25",   UX(86), UY(62), UW(70), UH(20)},
    {"NXDN",  UX(10), UY(86), UW(70), UH(20)}
  };

  for (const auto& b : buttons) {
    if (pointInRect(x, y, b.x, b.y, b.w, b.h)) {
      label = b.label;
      return true;
    }
  }
  return false;
}

void getModeConfirmPopupLayout(int& popupX, int& popupY, int& popupW, int& popupH,
                               int& noX, int& noY, int& noW, int& noH,
                               int& yesX, int& yesY, int& yesW, int& yesH) {
  popupW = UW(240);
  popupH = UH(112);
  popupX = (SCREEN_W - popupW) / 2;
  popupY = (SCREEN_H - popupH) / 2;
  noW = UW(84);
  noH = UH(28);
  yesW = UW(84);
  yesH = UH(28);
  noX = popupX + UW(22);
  yesX = popupX + popupW - yesW - UW(22);
  noY = popupY + popupH - noH - UH(18);
  yesY = noY;
}

#if DISPLAY_BACKEND_IS_DESKTOP
static bool desktopDataJsonReadValueAt(const std::string&,size_t,String&,size_t*);
static bool desktopDataJsonExtractContainerAt(const std::string&,size_t,char,char,std::string&);
#endif
#include "PiStarAdmin.h"

void showPiStarControls(bool links) {
  String origin = piStarOsOrigin();
  if (!origin.length() || origin.indexOf('@') >= 0 || origin.indexOf(' ') >= 0 ||
      origin.indexOf('?') >= 0 || origin.indexOf('#') >= 0 ||
      origin.indexOf('/', origin.indexOf("://") + 3) >= 0) {
    setFooterText("Check the Pi-Star OS host in WebUI");
    return;
  }
  piStarControlUrl = origin + (links ? "/links" : "/admin#modes");
  modeConfirmIsDvswitch = false;
  modeConfirmPopupOpen = true;
  requestRedraw();
}

void openModeConfirmPopup(const String& label, bool dvswitch = false) {
  if (dvswitch) {
    if (!cfg.dvswitchSshEnabled) {
      setFooterText("Enable DVSwitch SSH control in the DVSwitch page first.");
      return;
    }
    if (!trimSafe(cfg.dvswitchSwitchScript).length()) {
      setFooterText("Configure the DVSwitch switch script first.");
      return;
    }
  } else if (normalizedBackend() == "pistaros") {
    if (!PiStarAdmin::ready()) { showPiStarControls(false); return; }
  } else if (!cfg.touchModeSshEnabled) {
    setFooterText("Enable touch SSH mode control in the config page first.");
    return;
  }

  ModeStatus* st = modeStatusFromTouchLabel(label);
  if (!st || !st->known) {
    setFooterText("Cannot change " + label + " because its current state is unknown.");
    return;
  }

  if (dvswitch && st->enabled) {
    setFooterText(label + " is already the active DVSwitch mode.");
    return;
  }

  piStarControlUrl = "";
  modeConfirmMcp = !dvswitch && normalizedBackend()=="pistaros";
  modeConfirmTargetLabel = label;
  modeConfirmEnableRequested = dvswitch ? true : !st->enabled;
  modeConfirmIsDvswitch = dvswitch;
  modeConfirmPopupOpen = true;
  requestRedraw();
}

#if ENABLE_PISTAR_TOUCH_SSH
static bool sshWriteAll(void* channelHandle, const char* data, size_t len) {
  ssh_channel channel = (ssh_channel)channelHandle;
  size_t sent = 0;
  while (sent < len) {
    int rc = ssh_channel_write(channel, data + sent, len - sent);
    if (rc <= 0) return false;
    sent += (size_t)rc;
    yield();
  }
  return true;
}

String sshHostFromHostOrUrl(const String& rawHost) {
  String host = trimSafe(rawHost);
  if (!host.length()) return "";
  int schemeEnd = host.indexOf("://");
  if (schemeEnd >= 0) host = host.substring(schemeEnd + 3);
  int slash = host.indexOf('/');
  if (slash >= 0) host = host.substring(0, slash);
  int colon = host.indexOf(':');
  if (colon > 0) host = host.substring(0, colon);
  return trimSafe(host);
}

bool runSshCommandWithLogin(const String& rawHost, const String& sshUser, const String& sshPass, uint16_t sshPort,
                            const String& command, bool sendSudoPassword, String* output, String* errMsg) {
  String cleanHost = sshHostFromHostOrUrl(rawHost);
  if (!cleanHost.length()) {
    if (errMsg) *errMsg = "Missing SSH host.";
    return false;
  }
  if (!trimSafe(sshUser).length()) {
    if (errMsg) *errMsg = "Missing SSH username.";
    return false;
  }
  if (!sshPass.length()) {
    if (errMsg) *errMsg = "Missing SSH password.";
    return false;
  }

  NetworkGuard net(NETWORK_LOCK_TIMEOUT_MS);
  if (!net) {
    if (errMsg) *errMsg = "Network is busy; try again.";
    return false;
  }

  ssh_session session = ssh_new();
  if (session == nullptr) {
    if (errMsg) *errMsg = "ssh_new failed.";
    return false;
  }

  const char* host = cleanHost.c_str();
  const char* user = sshUser.c_str();
  const char* pass = sshPass.c_str();
  int port = (sshPort > 0) ? sshPort : 22;
  long timeoutSec = 6;
  int strictHostKey = 0;
  int verbosity = SSH_LOG_NOLOG;
  bool needSudoPassword = sendSudoPassword && trimSafe(sshUser) != "root";

  ssh_options_set(session, SSH_OPTIONS_HOST, host);
  ssh_options_set(session, SSH_OPTIONS_USER, user);
  ssh_options_set(session, SSH_OPTIONS_PORT, &port);
  ssh_options_set(session, SSH_OPTIONS_TIMEOUT, &timeoutSec);
  ssh_options_set(session, SSH_OPTIONS_STRICTHOSTKEYCHECK, &strictHostKey);
  ssh_options_set(session, SSH_OPTIONS_LOG_VERBOSITY, &verbosity);

  int rc = ssh_connect(session);
  if (rc != SSH_OK) {
    if (errMsg) *errMsg = String("SSH connect failed: ") + ssh_get_error(session);
    ssh_free(session);
    return false;
  }

  rc = ssh_userauth_password(session, nullptr, pass);
  if (rc != SSH_AUTH_SUCCESS) {
    if (errMsg) *errMsg = String("SSH auth failed: ") + ssh_get_error(session);
    ssh_disconnect(session);
    ssh_free(session);
    return false;
  }

  ssh_channel channel = ssh_channel_new(session);
  if (channel == nullptr) {
    if (errMsg) *errMsg = "SSH channel allocation failed.";
    ssh_disconnect(session);
    ssh_free(session);
    return false;
  }

  rc = ssh_channel_open_session(channel);
  if (rc != SSH_OK) {
    if (errMsg) *errMsg = String("SSH channel open failed: ") + ssh_get_error(session);
    ssh_channel_free(channel);
    ssh_disconnect(session);
    ssh_free(session);
    return false;
  }

  rc = ssh_channel_request_exec(channel, command.c_str());
  if (rc != SSH_OK) {
    if (errMsg) *errMsg = String("SSH exec failed: ") + ssh_get_error(session);
    ssh_channel_close(channel);
    ssh_channel_free(channel);
    ssh_disconnect(session);
    ssh_free(session);
    return false;
  }

  if (needSudoPassword) {
    String passLine = sshPass + "\n";
    sshWriteAll(channel, passLine.c_str(), passLine.length());
  }
  ssh_channel_send_eof(channel);

  String out;
  char buffer[160];
  int n = 0;
  do {
    n = ssh_channel_read(channel, buffer, sizeof(buffer) - 1, 0);
    if (n > 0) {
      buffer[n] = 0;
      if (out.length() < 512) out += String(buffer);
    }
    yield();
  } while (n > 0);

  do {
    n = ssh_channel_read(channel, buffer, sizeof(buffer) - 1, 1);
    if (n > 0) {
      buffer[n] = 0;
      if (out.length() < 512) out += String(buffer);
    }
    yield();
  } while (n > 0);

  unsigned long waitStartMs = millis();
  while (!ssh_channel_is_eof(channel) && millis() - waitStartMs < 10000UL) {
    delay(5);
    yield();
  }

  int exitStatus = ssh_channel_get_exit_status(channel);
  ssh_channel_close(channel);
  ssh_channel_free(channel);
  ssh_disconnect(session);
  ssh_free(session);

  if (output) *output = out;
  if (exitStatus != 0) {
    if (errMsg) *errMsg = "Remote command exit status " + String(exitStatus) + ".";
    return false;
  }
  return true;
}

bool runHotspotSshCommand(const String& command, bool sendSudoPassword, String* output, String* errMsg) {
  if (normalizedBackend() == "pistaros") {
    if (errMsg) *errMsg = "Pi-Star OS monitoring is read-only";
    return false;
  }
  return runSshCommandWithLogin(cfg.pistarHost, cfg.pistarSshUser, cfg.pistarSshPass, cfg.pistarSshPort,
                                command, sendSudoPassword, output, errMsg);
}

bool runSvxlinkSshCommand(const String& command, bool sendSudoPassword, String* output, String* errMsg) {
  return runSshCommandWithLogin(selectedSvxlinkHost(), cfg.svxlinkSshUser, cfg.svxlinkSshPass, cfg.svxlinkSshPort,
                                command, sendSudoPassword, output, errMsg);
}

bool runDvswitchSshCommand(const String& command, bool sendSudoPassword, String* output, String* errMsg) {
  return runSshCommandWithLogin(cfg.dvswitchHost, cfg.dvswitchSshUser, cfg.dvswitchSshPass, cfg.dvswitchSshPort,
                                command, sendSudoPassword, output, errMsg);
}

#endif


String buildDvswitchModeCommand(const String& label, bool& sendSudoPassword) {
  String mode = trimSafe(label);
  mode.toUpperCase();
  if (mode == "D-STAR") mode = "DSTAR";
  String script = trimSafe(cfg.dvswitchSwitchScript);
  if (!script.length()) script = "/opt/MMDVM_Bridge/dvswitch.sh";
  String command = shellSingleQuote(script) + " mode " + shellSingleQuote(mode);
  sendSudoPassword = trimSafe(cfg.dvswitchSshUser) != "root";
  if (sendSudoPassword) command = "sudo -S -p '' " + command;
  return command;
}

void modeToggleTaskEntry(void* pv) {
  ModeToggleTaskArgs* args = static_cast<ModeToggleTaskArgs*>(pv);
  String label = args ? args->label : String("");
  bool enable = args ? args->enable : false;
  bool dvswitch = args ? args->dvswitch : false;
  bool mcp = args && args->mcp;
  delete args;
  bool ok=false;
  String msg;
  if (mcp) {
    ok=PiStarAdmin::change(label,enable,msg);
  } else {
    bool sendSudoPassword = false;
    String command = dvswitch ? buildDvswitchModeCommand(label, sendSudoPassword)
                              : buildHostModeManagerCommand(label, enable);
    String output;
    String err;
  
  #if ENABLE_PISTAR_TOUCH_SSH
    ok = dvswitch ? runDvswitchSshCommand(command, sendSudoPassword, &output, &err)
                       : runHotspotSshCommand(command, trimSafe(cfg.pistarSshUser) != "root", &output, &err);
  #else
    ok = false;
    err = "SSH mode control is not compiled into this build.";
  #endif
  
  
    if (!ok) {
      msg = trimSafe(err);
      if (!msg.length()) msg = "SSH command failed.";
    } else if (dvswitch) {
      msg = "DVSwitch changed to " + label + ".";
    } else {
      msg = label + String(enable ? " enabled via SSH." : " disabled via SSH.");
    }
  }

  strlcpy(modeToggleTaskLabel, label.c_str(), sizeof(modeToggleTaskLabel));
  strlcpy(modeToggleTaskMessage, msg.c_str(), sizeof(modeToggleTaskMessage));
  modeToggleTaskEnable = enable;
  modeToggleTaskIsDvswitch = dvswitch;
  modeToggleTaskOk = ok;
  modeToggleTaskDone = true;
  modeToggleTaskRunning = false;
  modeToggleTaskHandle = nullptr;
  vTaskDelete(nullptr);
}

bool startModeToggleTask(const String& label, bool enable, bool dvswitch = false) {
  if (modeToggleTaskRunning) {
    setFooterText("Wait for the current action to finish.");
    return false;
  }

  bool mcp = !dvswitch && normalizedBackend()=="pistaros";
  if (!dvswitch && mcp!=modeConfirmMcp) {
    setFooterText("Backend changed. Select mode again.");
    return false;
  }
#if DISPLAY_BACKEND_IS_DESKTOP
  if (mcp) {
    String message;
    bool ok=PiStarAdmin::change(label,enable,message);
    setFooterText(message);
    nextFetchHeard=true;
    lastPoll=0;
    requestRedraw();
    return ok;
  }
#endif
  ModeToggleTaskArgs* args = new ModeToggleTaskArgs{label, enable, dvswitch, mcp};
  if (!args) {
    setFooterText("Could not allocate task memory.");
    return false;
  }

  modeToggleTaskDone = false;
  modeToggleTaskOk = false;
  modeToggleTaskEnable = enable;
  modeToggleTaskIsDvswitch = dvswitch;
  strlcpy(modeToggleTaskLabel, label.c_str(), sizeof(modeToggleTaskLabel));
  modeToggleTaskMessage[0] = 0;
  modeToggleTaskRunning = true;

  BaseType_t rc = xTaskCreatePinnedToCore(
    modeToggleTaskEntry,
    "modeToggle",
    mcp ? 24576 : 16384,
    args,
    1,
    &modeToggleTaskHandle,
    1
  );

  if (rc != pdPASS) {
    modeToggleTaskRunning = false;
    delete args;
    setFooterText("Could not start task.");
    return false;
  }

  setFooterText(dvswitch ? (String("DVSwitch: switching to ") + label + "...") : (label + String(enable ? ": enabling..." : ": disabling...")));
  return true;
}

void processModeToggleTaskResult() {
  if (!modeToggleTaskDone) return;

  String label = String(modeToggleTaskLabel);
  bool enable = modeToggleTaskEnable;
  bool dvswitch = modeToggleTaskIsDvswitch;
  bool ok = modeToggleTaskOk;
  String msg = String(modeToggleTaskMessage);
  modeToggleTaskDone = false;
  if (!dvswitch && normalizedBackend()=="pistaros") {
    setFooterText(msg);
    nextFetchHeard=true;
    lastPoll=0;
    requestRedraw();
    return;
  }

  if (ok) {
    if (dvswitch) {
      ModeStatus* all[] = {&modeDMR, &modeDSTAR, &modeYSF, &modeP25, &modeNXDN, &modePOCSAG};
      for (ModeStatus* item : all) { item->known = true; item->enabled = false; }
      ModeStatus* selected = modeStatusFromTouchLabel(label);
      if (selected) selected->enabled = true;
      lastPoll = 0;
    } else {
      ModeStatus* st = modeStatusFromTouchLabel(label);
      if (st) {
        st->known = true;
        st->enabled = enable;
      }
    }
    nextFetchHeard = false;
    setFooterText(msg);
  } else {
    setFooterText(label + " " + (enable ? "enable" : "disable") + " failed: " + clipWithTilde(msg, 40));
  }

  requestRedraw();
}

#include "DashboardActions.h"

bool runQuickActionSlotNow(uint8_t slot, String* userMsg = nullptr, bool svxlinkAction = false, bool dvswitchAction = false) {
  if (dvswitchAction) {
    if (!dvswitchFeatureEnabled()) { if (userMsg) *userMsg = "Enable DVSwitch and set its host first."; return false; }
    if (!cfg.dvswitchSshEnabled) { if (userMsg) *userMsg = "Enable DVSwitch SSH in the DVSwitch page first."; return false; }
    if (!cfg.dvswitchHost.length()) { if (userMsg) *userMsg = "Missing DVSwitch host."; return false; }
  } else if (svxlinkAction) {
    if (!svxlinkFeatureEnabled()) {
      String msg = "Enable SVXLink and set its host first.";
      if (userMsg) *userMsg = msg;
      return false;
    }
    if (usingDisplayJson()) {
      if (!isQuickActionSlotConfigured(slot, true, false)) {
        if (userMsg) *userMsg = "SVXLink action disabled or incomplete.";
        return false;
      }
      String result;
      bool ok = DashboardActions::send(cfg.svxlinkActions[slot].command, result);
      if (userMsg) *userMsg = result;
      return ok;
    }
    if (!cfg.svxlinkSshEnabled) {
      String msg = "Enable SVXLink SSH in the SVXLink page first.";
      if (userMsg) *userMsg = msg;
      return false;
    }
    if (!selectedSvxlinkHost().length()) {
      String msg = "Missing SVXLink host.";
      if (userMsg) *userMsg = msg;
      return false;
    }
  } else {
    if (normalizedBackend() == "pistaros") {
      if (userMsg) *userMsg = "Use Pi-Star OS Links for network actions.";
      return false;
    }
    if (!cfg.touchModeSshEnabled) {
      String msg = "Enable SSH remote control in the config page first.";
      if (userMsg) *userMsg = msg;
      return false;
    }
    if (!cfg.pistarHost.length()) {
      String msg = "Missing hotspot host.";
      if (userMsg) *userMsg = msg;
      return false;
    }
  }

  String buildErr;
  bool sendSudoPassword = false;
  String command = buildQuickActionRemoteCommand(slot, svxlinkAction, dvswitchAction, sendSudoPassword, &buildErr);
  String label = quickActionSlotLabel(slot, svxlinkAction, dvswitchAction);
  if (!command.length()) {
    String msg = buildErr.length() ? buildErr : String("Quick action is not configured.");
    if (userMsg) *userMsg = msg;
    return false;
  }

  String output;
  String sshErr;
#if ENABLE_PISTAR_TOUCH_SSH
  bool ok = dvswitchAction ? runDvswitchSshCommand(command, sendSudoPassword, &output, &sshErr)
                           : (svxlinkAction ? runSvxlinkSshCommand(command, sendSudoPassword, &output, &sshErr)
                                            : runHotspotSshCommand(command, sendSudoPassword, &output, &sshErr));
#else
  bool ok = false;
  sshErr = "SSH remote control is not compiled into this build.";
#endif

  if (!ok) {
    String msg = trimSafe(sshErr);
    if (!msg.length()) msg = "SSH command failed.";
    if (userMsg) *userMsg = label + " failed: " + msg;
    return false;
  }

  if (userMsg) *userMsg = label + " completed.";
  lastPoll = 0;
  nextFetchHeard = false;
  return true;
}

void quickActionTaskEntry(void* pv) {
  QuickActionTaskArgs* args = static_cast<QuickActionTaskArgs*>(pv);
  uint8_t slot = args ? args->slot : 255;
  bool svxlinkAction = args ? args->svxlinkAction : false;
  bool dvswitchAction = args ? args->dvswitchAction : false;
  delete args;

  String label = quickActionSlotLabel(slot, svxlinkAction, dvswitchAction);
  String msg;
  bool ok = runQuickActionSlotNow(slot, &msg, svxlinkAction, dvswitchAction);

  strlcpy(quickActionTaskLabel, label.c_str(), sizeof(quickActionTaskLabel));
  strlcpy(quickActionTaskMessage, msg.c_str(), sizeof(quickActionTaskMessage));
  quickActionTaskOk = ok;
  quickActionTaskDone = true;
  quickActionTaskRunning = false;
  quickActionTaskHandle = nullptr;
  vTaskDelete(nullptr);
}

bool startQuickActionTask(uint8_t slot, bool svxlinkAction, bool dvswitchAction = false) {
  if (quickActionTaskRunning || modeToggleTaskRunning) {
    setFooterText("Wait for the current action to finish.");
    return false;
  }

  if (!isQuickActionSlotConfigured(slot, svxlinkAction, dvswitchAction)) {
    setFooterText("Preset slot is empty.");
    return false;
  }

#if DISPLAY_BACKEND_IS_DESKTOP
  String result;
  bool completed = runQuickActionSlotNow(slot, &result, svxlinkAction, dvswitchAction);
  setFooterText(clipWithTilde(result, 44));
  requestRedraw();
  return completed;
#endif

  QuickActionTaskArgs* args = new QuickActionTaskArgs{slot, svxlinkAction, dvswitchAction};
  if (!args) {
    setFooterText("Could not allocate task memory.");
    return false;
  }

  quickActionTaskDone = false;
  quickActionTaskOk = false;
  strlcpy(quickActionTaskLabel, quickActionSlotLabel(slot, svxlinkAction, dvswitchAction).c_str(), sizeof(quickActionTaskLabel));
  quickActionTaskMessage[0] = 0;
  quickActionTaskRunning = true;

  BaseType_t rc = xTaskCreatePinnedToCore(
    quickActionTaskEntry,
    "quickActionSSH",
    16384,
    args,
    1,
    &quickActionTaskHandle,
    1
  );

  if (rc != pdPASS) {
    quickActionTaskRunning = false;
    delete args;
    setFooterText("Could not start task.");
    return false;
  }

  setFooterText(quickActionSlotLabel(slot, svxlinkAction, dvswitchAction) + ": running...");
  return true;
}


void processQuickActionTaskResult() {
  if (!quickActionTaskDone) return;

  String label = String(quickActionTaskLabel);
  bool ok = quickActionTaskOk;
  String msg = String(quickActionTaskMessage);
  quickActionTaskDone = false;

  if (!msg.length()) msg = ok ? (label + " completed.") : (label + " failed.");
  setFooterText(clipWithTilde(msg, 44));
  requestRedraw();
}

bool toggleHotspotModeOverSsh(const String& label, bool enable) {
  String command = buildHostModeManagerCommand(label, enable);
  String output;
  String err;

#if ENABLE_PISTAR_TOUCH_SSH
  bool ok = runHotspotSshCommand(command, trimSafe(cfg.pistarSshUser) != "root", &output, &err);
#else
  bool ok = false;
  err = "SSH mode control is not compiled into this build.";
#endif

  if (!ok) {
    String msg = trimSafe(err);
    if (!msg.length()) msg = "SSH command failed.";
    setFooterText(label + " " + (enable ? "enable" : "disable") + " failed: " + clipWithTilde(msg, 40));
    return false;
  }

  ModeStatus* st = modeStatusFromTouchLabel(label);
  if (st) {
    st->known = true;
    st->enabled = enable;
  }

  setFooterText(label + String(enable ? " enabled via SSH." : " disabled via SSH."));
  nextFetchHeard = false;
  requestRedraw();
  return true;
}

String compactRssiValue(const String& value) {
  String out = trimSafe(value);
  if (!out.length()) return "-";
  if (out.equalsIgnoreCase("n/a") || out.equalsIgnoreCase("nan") || out.equalsIgnoreCase("null")) return "-";

  int p1 = out.indexOf('(');
  int p2 = out.indexOf(')', p1 + 1);

  if (p1 >= 0 && p2 > p1) {
    String inside = trimSafe(out.substring(p1 + 1, p2));
    if (inside.indexOf("dBm") >= 0) return inside;
  }

  if (out.indexOf("dBm") >= 0) return out;

  return prettyMetricValue(out, " dBm", false);
}

void drawSignalMeter(int x, int y, int w, int h, bool active, const HeardRecord* rec) {
  fillSoftPanel(x, y, w, h, theme.panel2, theme.border, 8);

  int cx = x + UW(34);
  int cy = y + h - UH(14);
  int radius = UR(24);

  for (int i = 0; i <= 6; i++) {
    float frac = (float)i / 6.0f;
    float angle = PI - frac * (PI * 0.85f);
    int x1 = cx + cos(angle) * (radius - UR(6));
    int y1 = cy - sin(angle) * (radius - UR(6));
    int x2 = cx + cos(angle) * radius;
    int y2 = cy - sin(angle) * radius;
    uint16_t tickColor = (i >= 4) ? theme.warn : theme.subtext;
    tft.drawLine(x1, y1, x2, y2, tickColor);
  }

  int level = 1;
  if (active) {
    if (rec && rec->rssi.length()) {
      int raw = rec->rssi.toInt();
      if (raw != 0 || trimSafe(rec->rssi) == "0") level = constrain(map(raw, -130, -70, 0, 9), 0, 9);
      else level = 8;
    } else level = 8;
  }

  float needleAngle = PI - ((float)level / 9.0f) * (PI * 0.85f);
  int nx = cx + cos(needleAngle) * (radius - UR(8));
  int ny = cy - sin(needleAngle) * (radius - UR(8));
  tft.drawLine(cx, cy, nx, ny, theme.bad);
  tft.fillCircle(cx, cy, max(2, UR(3)), theme.bad);

  tft.setTextFont(smallFont);
  tft.setTextDatum(MC_DATUM);
  tft.setTextColor(theme.text, theme.panel2);
  tft.drawString("QUALITY", cx, y + UH(8));

  int infoX = x + UW(72);
  int infoW = w - UW(80);
  int rowY = y + UH(6);
  fillSoftPanel(infoX, rowY, infoW, UH(13), theme.panel, theme.border, 4);
  fillSoftPanel(infoX, rowY + UH(16), infoW, UH(13), theme.panel, theme.border, 4);
  fillSoftPanel(infoX, rowY + UH(32), infoW, UH(13), theme.panel, theme.border, 4);

  String rssiText = active && rec ? compactRssiValue(rec->rssi) : "-";
  String berText  = active && rec ? prettyMetricValue(rec->ber, "%", false) : "-";
  String lossText = active && rec ? prettyMetricValue(rec->loss, "%", true) : "-";

  tft.setTextDatum(ML_DATUM);
  tft.setTextFont(smallFont);
  tft.setTextColor(theme.warn, theme.panel);
  tft.drawString("RSSI", infoX + UW(5), rowY + UH(7));
  tft.drawString("BER",  infoX + UW(5), rowY + UH(23));
  tft.drawString("LOSS", infoX + UW(5), rowY + UH(39));

  tft.setTextDatum(MR_DATUM);
  tft.setTextColor(theme.text, theme.panel);
  tft.drawString(rssiText, infoX + infoW - UW(5), rowY + UH(7));
  tft.drawString(berText,  infoX + infoW - UW(5), rowY + UH(23));
  tft.drawString(lossText, infoX + infoW - UW(5), rowY + UH(39));

  tft.setTextDatum(TL_DATUM);
}

bool displayUsesLargeWatchUiFonts() {
  int shortSide = min(SCREEN_W, SCREEN_H);
  int longSide = max(SCREEN_W, SCREEN_H);
  return longSide >= 800 && shortSide >= 480;
}

uint8_t watchUiTitleFont() {
  return 2;
}

uint8_t watchUiHintFont() {
  return displayUsesLargeWatchUiFonts() ? 2 : smallFont;
}

uint8_t watchUiButtonFont() {
  return 2;
}

uint8_t popupTextFont() {
  return watchUiButtonFont();
}

void drawQuickActionLauncherBox(int x, int y, int w) {
  bool svx = isCurrentWatchSvxlink();
  bool dvs = isCurrentWatchDvswitch();
  bool links = !svx && !dvs && normalizedBackend() == "pistaros";
  bool ready = links || hasConfiguredQuickActions(svx, dvs);
  uint16_t border = ready ? theme.accent : theme.border;
  uint16_t textColor = ready ? theme.accent : theme.subtext;
  fillSoftPanel(x, y, w, UH(24), theme.panel2, border, 6);
  tft.setTextDatum(MC_DATUM);
  tft.setTextFont(watchUiButtonFont());
  tft.setTextColor(textColor, theme.panel2);
  tft.drawString(fitTextInCurrentFont(links ? "LINKS" : "ACTIONS", w - UW(12)), x + w / 2, y + UH(12));
  tft.setTextDatum(TL_DATUM);
}


bool displayCanShowFullFrequency() {
  int shortSide = min(SCREEN_W, SCREEN_H);
  int longSide = max(SCREEN_W, SCREEN_H);
  return longSide >= 800 && shortSide >= 480;
}

String frequencyDigitsHzForDisplay(const String& value) {
  String cleaned = trimSafe(value);
  cleaned.toLowerCase();
  cleaned.replace("mhz", "");
  cleaned.replace(" ", "");
  cleaned.replace(",", ".");
  cleaned.trim();

  if (!cleaned.length()) return "";

  int dotCount = 0;
  String digits = "";
  for (uint16_t i = 0; i < cleaned.length(); i++) {
    char c = cleaned[i];
    if (c >= '0' && c <= '9') {
      digits += c;
    } else if (c == '.') {
      dotCount++;
    } else {
      return "";
    }
  }

  if (digits.length() < 6) return "";

  if (dotCount > 0) {
    while (digits.length() < 9) digits += '0';
    if (digits.length() > 9) digits = digits.substring(0, 9);
    return digits;
  }

  if (digits.length() >= 9) return digits.substring(0, 9);

  while (digits.length() < 9) digits += '0';
  return digits;
}

String formatFrequencyForBox(const String& value, bool fullPrecision) {
  String original = trimSafe(value);
  String digits = frequencyDigitsHzForDisplay(original);

  if (!digits.length()) {
    if (!fullPrecision && original.length() > 8) original = original.substring(0, 8);
    return original;
  }

  if (fullPrecision) {
    return digits.substring(0, 3) + "." + digits.substring(3, 6) + "." + digits.substring(6, 9);
  }

  return digits.substring(0, 3) + "." + digits.substring(3, 7);
}

void drawFrequencyBox(int x, int y, int w, const String& label, const String& value) {
  String shownValue = formatFrequencyForBox(value, displayCanShowFullFrequency());
  drawCompactValueBox(x, y, w, UH(24), label, shownValue,
                      2, 2, UW(30), theme.warn, theme.good);
}

bool bootSplashReady = false;
int bootLastProgress = -1;
int bootLastScanX = -1;
String bootLastStatus = "";

void drawBootSplashFrame() {
  int cx = SCREEN_W / 2;

  tft.fillScreen(theme.bg);
  tft.drawRoundRect(UX(12), UY(16), SCREEN_W - UW(24), SCREEN_H - UH(32), UR(12), theme.border);
  tft.drawRoundRect(UX(16), UY(20), SCREEN_W - UW(32), SCREEN_H - UH(40), UR(10), theme.panel2);

  tft.fillCircle(cx, UY(72), UR(8), theme.accent);
  for (int r = UR(18); r <= UR(54); r += UR(12)) {
    tft.drawCircle(cx, UY(72), r, theme.border);
  }

  tft.setTextDatum(MC_DATUM);
  tft.setTextColor(theme.text, theme.bg);
  tft.setTextFont(4);
  tft.drawString("MMDVM", cx, UY(106));

  tft.setTextFont(2);
  tft.setTextColor(theme.subtext, theme.bg);
  tft.drawString("BOOT SEQUENCE", cx, UY(130));

  const int barX = UX(34);
  const int barY = UY(202);
  const int barW = UW(252);
  const int barH = UH(14);
  tft.drawRoundRect(barX, barY, barW, barH, UR(7), theme.border);

  bootSplashReady = true;
  bootLastProgress = -1;
  bootLastScanX = -1;
  bootLastStatus = "";
}

void drawBootSplash(const String& status, int progress, int frame = 0) {
  progress = constrain(progress, 0, 100);

  if (!bootSplashReady) {
    drawBootSplashFrame();
  }

  const int cx = SCREEN_W / 2;
  const int barX = UX(34);
  const int barY = UY(202);
  const int barW = UW(252);
  const int barH = UH(14);
  const int innerX = barX + max(1, UW(2));
  const int innerY = barY + max(1, UH(2));
  const int innerW = max(1, barW - max(2, UW(4)));
  const int innerH = max(1, barH - max(2, UH(4)));

  int pulse = frame % 16;
  for (int r = UR(18); r <= UR(54); r += UR(12)) {
    uint16_t c = ((pulse / 2) % 3 == ((r / max(1, UR(12))) % 3)) ? theme.warn : theme.border;
    tft.drawCircle(cx, UY(72), r, c);
  }

  if (status != bootLastStatus) {
    tft.fillRect(UX(34), UY(182), UW(220), UH(16), theme.bg);
    tft.setTextDatum(TL_DATUM);
    tft.setTextColor(theme.subtext, theme.bg);
    tft.setTextFont(2);
    tft.drawString(status, UX(34), UY(182));
    bootLastStatus = status;
  }

  if (progress != bootLastProgress) {
    int oldFillW = bootLastProgress < 0 ? 0 : map(bootLastProgress, 0, 100, 0, innerW);
    int newFillW = map(progress, 0, 100, 0, innerW);

    if (newFillW > oldFillW) {
      tft.fillRoundRect(innerX, innerY, newFillW, innerH, UR(5), theme.accent);
    } else if (newFillW < oldFillW) {
      tft.fillRect(innerX + newFillW, innerY, oldFillW - newFillW, innerH, theme.bg);
    }

    tft.fillRect(UX(258), UY(182), UW(28), UH(16), theme.bg);
    tft.setTextDatum(TR_DATUM);
    tft.setTextColor(theme.text, theme.bg);
    tft.setTextFont(2);
    tft.drawString(String(progress) + "%", UX(286), UY(182));

    bootLastProgress = progress;
  }

  int scanMinX = innerX;
  int progressFillW = (int)map(progress, 0, 100, 0, innerW);
  int scanWidth = progressFillW > 1 ? progressFillW : 1;
  int scanMaxX = innerX + scanWidth - max(1, UW(2));
  int scanX = scanMinX;
  if (scanMaxX > scanMinX) {
    int scanRange = scanMaxX - scanMinX + 1;
    if (scanRange < 1) scanRange = 1;
    scanX = scanMinX + ((frame * 7) % scanRange);
  }

  if (bootLastScanX >= scanMinX && bootLastScanX <= innerX + innerW - max(1, UW(2))) {
    uint16_t restore = (bootLastScanX - innerX) < progressFillW ? theme.accent : theme.bg;
    tft.drawFastVLine(bootLastScanX, innerY, innerH, restore);
    tft.drawFastVLine(bootLastScanX + 1, innerY, innerH, restore);
  }

  tft.drawFastVLine(scanX, innerY, innerH, theme.warn);
  tft.drawFastVLine(scanX + 1, innerY, innerH, theme.warn);
  bootLastScanX = scanX;
}

void animateBootProgress(const String& status, int fromProgress, int toProgress, int frameDelay = 20) {
  if (toProgress < fromProgress) toProgress = fromProgress;
#if DISPLAY_BACKEND_IS_DESKTOP
  desktopTrace("[BOOT] %s -> %d%%\n", status.c_str(), toProgress);
  if (!bootSplashReady) drawBootSplashFrame();
  drawBootSplash(status, toProgress, 0);
  tft.flush();
  return;
#endif
  int frame = 0;
  if (!bootSplashReady) drawBootSplashFrame();
  for (int p = fromProgress; p <= toProgress; p += 2) {
    drawBootSplash(status, p, frame++);
    delay(frameDelay);
  }
  drawBootSplash(status, toProgress, frame);
#if DISPLAY_BACKEND_IS_GFX_COMPAT
  tft.flush();
#endif
}
uint16_t rgb888To565(uint8_t r, uint8_t g, uint8_t b) {
  return ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3);
}

String color565ToHex(uint16_t c) {
  uint8_t r = ((c >> 11) & 0x1F) * 255 / 31;
  uint8_t g = ((c >> 5) & 0x3F) * 255 / 63;
  uint8_t b = (c & 0x1F) * 255 / 31;

  char buf[8];
  snprintf(buf, sizeof(buf), "#%02X%02X%02X", r, g, b);
  return String(buf);
}

bool parseHexColor(String s, uint16_t &out565) {
  s.trim();

  if (s.startsWith("#")) s.remove(0, 1);
  else if (s.startsWith("0x") || s.startsWith("0X")) s.remove(0, 2);

  if (s.length() != 6) return false;

  char buf[7];
  s.toCharArray(buf, sizeof(buf));
  char* endptr = nullptr;
  long value = strtol(buf, &endptr, 16);

  if (*endptr != '\0') return false;
  if (value < 0 || value > 0xFFFFFF) return false;

  uint8_t r = (value >> 16) & 0xFF;
  uint8_t g = (value >> 8) & 0xFF;
  uint8_t b = value & 0xFF;
  out565 = rgb888To565(r, g, b);
  return true;
}

void loadThemeColor(JsonObject themeObj, const char* key, uint16_t &target) {
  if (!themeObj.containsKey(key)) return;
  String s = String(themeObj[key] | "");
  uint16_t c;
  if (parseHexColor(s, c)) target = c;
}

void loadThemeFromJson(JsonObject themeObj) {
  loadThemeColor(themeObj, "bg", theme.bg);
  loadThemeColor(themeObj, "panel", theme.panel);
  loadThemeColor(themeObj, "panel2", theme.panel2);
  loadThemeColor(themeObj, "border", theme.border);
  loadThemeColor(themeObj, "text", theme.text);
  loadThemeColor(themeObj, "subtext", theme.subtext);
  loadThemeColor(themeObj, "accent", theme.accent);
  loadThemeColor(themeObj, "good", theme.good);
  loadThemeColor(themeObj, "warn", theme.warn);
  loadThemeColor(themeObj, "bad", theme.bad);
  loadThemeColor(themeObj, "live", theme.live);
  loadThemeColor(themeObj, "rx", theme.rx);
  loadThemeColor(themeObj, "tx", theme.tx);
  loadThemeColor(themeObj, "tabIdle", theme.tabIdle);
  loadThemeColor(themeObj, "tabActive", theme.tabActive);
}

void fillPanel(int x, int y, int w, int h, uint16_t fill, uint16_t border) {
  int rr = max(1, UR(8));
  tft.fillRoundRect(x, y, w, h, rr, fill);
  tft.drawRoundRect(x, y, w, h, rr, border);
}

void drawLabelValue(int x, int y, const String& label, const String& value,
                    uint16_t labelColor, uint16_t valueColor, uint16_t bg) {
  tft.setTextDatum(TL_DATUM);
  tft.setTextFont(2);
  tft.setTextColor(labelColor, bg);
  tft.drawString(label, x, y);
  tft.setTextColor(valueColor, bg);
  tft.drawString(value, x + UW(78), y);
}

String normalizeHamCallsign(const String& input) {
  String s = input;
  s.trim();
  s.toUpperCase();
  if (!s.length()) return s;

  int slash = s.indexOf('/');
  if (slash >= 0) {
    String left = s.substring(0, slash);
    String right = s.substring(slash + 1);
    bool leftHasDigit = false;
    bool rightHasDigit = false;
    for (size_t i = 0; i < left.length(); ++i) if (isDigit(left[i])) { leftHasDigit = true; break; }
    for (size_t i = 0; i < right.length(); ++i) if (isDigit(right[i])) { rightHasDigit = true; break; }
    if (leftHasDigit && !rightHasDigit) s = left;
    else if (!leftHasDigit && rightHasDigit) s = right;
    else s = left;
  }

  int dash = s.indexOf('-');
  if (dash > 0) {
    String base = s.substring(0, dash);
    bool baseHasDigit = false;
    bool baseHasLetter = false;
    for (size_t i = 0; i < base.length(); ++i) {
      if (isDigit(base[i])) baseHasDigit = true;
      if (isAlpha(base[i])) baseHasLetter = true;
    }
    if (baseHasDigit && baseHasLetter) s = base;
  }

  s.replace(" ", "");
  return s;
}

bool ensureLookupDirectory() {
  return storageMkdir("/lookup");
}

String urlEncodeComponent(const String& value) {
  static const char hex[] = "0123456789ABCDEF";
  String encoded;
  encoded.reserve(value.length() * 3);

  for (size_t i = 0; i < value.length(); ++i) {
    uint8_t c = (uint8_t)value[i];
    if ((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '-' || c == '_' || c == '.' || c == '~') {
      encoded += (char)c;
    } else {
      encoded += '%';
      encoded += hex[(c >> 4) & 0x0F];
      encoded += hex[c & 0x0F];
    }
  }

  return encoded;
}

String buildRadioIdUsersUrl(const String& callsign) {
  String normalized = normalizeHamCallsign(callsign);
  if (!normalized.length()) return "";

  String encodedCallsign = urlEncodeComponent(normalized);
  String base = trimSafe(cfg.radioIdUsersApiBase);
  if (!base.length()) base = String(RADIOID_USERS_API_BASE_DEFAULT);

  if (base.indexOf("%CALLSIGN%") >= 0) {
    base.replace("%CALLSIGN%", encodedCallsign);
    return base;
  }

  if (base.endsWith("=") || base.endsWith("/") || base.endsWith(":")) {
    return base + encodedCallsign;
  }

  if (base.indexOf('?') >= 0) {
    if (base.endsWith("?") || base.endsWith("&")) {
      return base + "callsign=" + encodedCallsign;
    }
    return base + "&callsign=" + encodedCallsign;
  }

  return base + encodedCallsign;
}

void clearRadioIdLookupCache() {
  for (int i = 0; i < RADIOID_LOOKUP_CACHE_SIZE; ++i) {
    radioIdLookupCache[i] = RadioIdLookupCacheEntry();
  }
  radioIdLookupCacheWriteIndex = 0;
}

int radioIdLookupCacheIndexForCallsign(const String& normalizedCallsign) {
  if (!normalizedCallsign.length()) return -1;
  for (int i = 0; i < RADIOID_LOOKUP_CACHE_SIZE; ++i) {
    if (radioIdLookupCache[i].valid && radioIdLookupCache[i].callsign == normalizedCallsign) return i;
  }
  return -1;
}

struct RadioIdLookupCacheEntry* radioIdLookupCacheSlotForCallsign(const String& normalizedCallsign, bool createIfMissing) {
  int existing = radioIdLookupCacheIndexForCallsign(normalizedCallsign);
  if (existing >= 0) return &radioIdLookupCache[existing];
  if (!createIfMissing) return nullptr;

  RadioIdLookupCacheEntry& slot = radioIdLookupCache[radioIdLookupCacheWriteIndex];
  slot = RadioIdLookupCacheEntry();
  slot.callsign = normalizedCallsign;
  slot.valid = true;
  radioIdLookupCacheWriteIndex = (radioIdLookupCacheWriteIndex + 1) % RADIOID_LOOKUP_CACHE_SIZE;
  return &slot;
}

bool radioIdLookupNeeded(const String& callsign, const String& name) {
  if (!trimSafe(callsign).length()) return false;

  String currentName = trimSafe(name);
  if (!currentName.length()) return true;

  String normalizedCurrent = normalizeHamCallsign(currentName);
  String normalizedCallsign = normalizeHamCallsign(callsign);
  if (normalizedCurrent == normalizedCallsign) return true;

  bool digitsOnly = currentName.length() > 0;
  for (size_t i = 0; i < currentName.length(); ++i) {
    if (!isDigit(currentName[i])) {
      digitsOnly = false;
      break;
    }
  }

  return digitsOnly;
}

String radioIdLookupSignatureForRecord(const HeardRecord& r) {
  String mode = trimSafe(r.mode);
  mode.toUpperCase();

  String callsign = normalizeHamCallsign(r.callsign);
  String target = trimSafe(r.target);
  target.toUpperCase();

  if (!callsign.length()) return "";
  return mode + "|" + callsign + "|" + target;
}

void queueRadioIdLookupForRecord(const HeardRecord& r) {
  if (!cfg.radioIdLookupEnabled) return;

  String normalized = normalizeHamCallsign(r.callsign);
  if (!normalized.length()) return;

  if (!radioIdLookupNeeded(r.callsign, r.name) && trimSafe(r.country).length()) return;

  String signature = radioIdLookupSignatureForRecord(r);
  if (!signature.length() || signature == lastRadioIdLookupSignature) return;

  lastRadioIdLookupSignature = signature;
  pendingRadioIdLookupCallsign = normalized;
}

String lookupPlainTextNameFromPayload(const String& payload, const String& normalizedCallsign) {
  String text = payload;
  text.replace("\r", "\n");

  int lineStart = 0;
  String firstLine = "";
  while (lineStart < (int)text.length()) {
    int lineEnd = text.indexOf('\n', lineStart);
    if (lineEnd < 0) lineEnd = text.length();
    String line = trimSafe(text.substring(lineStart, lineEnd));
    if (line.length()) {
      firstLine = line;
      break;
    }
    lineStart = lineEnd + 1;
  }
  if (firstLine.length()) text = firstLine;

  text = htmlEntityDecode(stripHtmlTags(text));
  text = normalizeSingleLineText(text);
  if (!text.length()) return "";

  String lower = text;
  lower.toLowerCase();
  if (lower == "null" || lower == "false" || lower == "none" || lower == "unknown" || lower == "not found" ||
      lower.indexOf("not found") >= 0 || lower.indexOf("no result") >= 0 || lower.indexOf("no match") >= 0) {
    return "";
  }

  String cs = normalizeHamCallsign(normalizedCallsign);
  String upper = text;
  upper.toUpperCase();
  if (cs.length() && upper == cs) return "";

  if (cs.length() && upper.startsWith(cs)) {
    int cut = cs.length();
    while (cut < (int)text.length()) {
      char c = text[cut];
      if (c == ' ' || c == '\t' || c == ':' || c == ';' || c == ',' || c == '-' || c == '=') cut++;
      else break;
    }
    if (cut > (int)cs.length() && cut < (int)text.length()) {
      text = trimSafe(text.substring(cut));
    }
  }

  text = readableAsciiText(text);
  if (text.length() > 80) text = clipWithTilde(text, 80);
  return text;
}

bool populateRadioIdEntryFromJsonObject(JsonObject obj, struct RadioIdLookupCacheEntry& entry) {
  if (obj.isNull()) return false;

  String apiName = firstNonEmpty(
    String(obj["name"] | ""),
    String(obj["display_name"] | ""),
    String(obj["full_name"] | ""),
    String(obj["fullname"] | ""),
    String(obj["label"] | ""),
    String(obj["username"] | "")
  );
  if (!apiName.length()) {
    apiName = buildOperatorName(
      firstNonEmpty(String(obj["fname"] | ""), String(obj["first_name"] | ""), String(obj["firstname"] | ""), String(obj["forename"] | "")),
      firstNonEmpty(String(obj["lname"] | ""), String(obj["last_name"] | ""), String(obj["lastname"] | ""), String(obj["surname"] | ""))
    );
  }

  entry.name = readableAsciiText(apiName);
  entry.country = readableAsciiText(firstNonEmpty(String(obj["country"] | ""), String(obj["country_name"] | "")));
  entry.city = readableAsciiText(String(obj["city"] | ""));
  entry.state = readableAsciiText(firstNonEmpty(String(obj["state"] | ""), String(obj["region"] | "")));
  entry.found = entry.name.length() || entry.country.length() || entry.city.length() || entry.state.length();
  return true;
}


#if DISPLAY_BACKEND_IS_DESKTOP
static int desktopJsonHexNibble(char c) {
  if (c >= '0' && c <= '9') return c - '0';
  if (c >= 'a' && c <= 'f') return c - 'a' + 10;
  if (c >= 'A' && c <= 'F') return c - 'A' + 10;
  return -1;
}

static bool desktopJsonReadHex4(const std::string& s, size_t pos, uint16_t& value) {
  if (pos + 4 > s.size()) return false;
  uint16_t parsed = 0;
  for (size_t offset = 0; offset < 4; ++offset) {
    const int nibble = desktopJsonHexNibble(s[pos + offset]);
    if (nibble < 0) return false;
    parsed = (uint16_t)((parsed << 4) | (uint16_t)nibble);
  }
  value = parsed;
  return true;
}

static void desktopJsonAppendUtf8(std::string& out, uint32_t codepoint) {
  if (codepoint <= 0x7F) {
    out.push_back((char)codepoint);
  } else if (codepoint <= 0x7FF) {
    out.push_back((char)(0xC0 | (codepoint >> 6)));
    out.push_back((char)(0x80 | (codepoint & 0x3F)));
  } else if (codepoint <= 0xFFFF) {
    out.push_back((char)(0xE0 | (codepoint >> 12)));
    out.push_back((char)(0x80 | ((codepoint >> 6) & 0x3F)));
    out.push_back((char)(0x80 | (codepoint & 0x3F)));
  } else if (codepoint <= 0x10FFFF) {
    out.push_back((char)(0xF0 | (codepoint >> 18)));
    out.push_back((char)(0x80 | ((codepoint >> 12) & 0x3F)));
    out.push_back((char)(0x80 | ((codepoint >> 6) & 0x3F)));
    out.push_back((char)(0x80 | (codepoint & 0x3F)));
  } else {
    out.push_back('?');
  }
}

static bool desktopJsonAppendUnicodeEscape(const std::string& s, size_t& position, std::string& out) {
  uint16_t first = 0;
  if (!desktopJsonReadHex4(s, position, first)) return false;
  position += 4;

  uint32_t codepoint = first;
  if (first >= 0xD800 && first <= 0xDBFF) {
    if (position + 6 > s.size() || s[position] != '\\' || s[position + 1] != 'u') return false;
    uint16_t second = 0;
    if (!desktopJsonReadHex4(s, position + 2, second) || second < 0xDC00 || second > 0xDFFF) return false;
    position += 6;
    codepoint = 0x10000UL + (((uint32_t)first - 0xD800UL) << 10) + ((uint32_t)second - 0xDC00UL);
  } else if (first >= 0xDC00 && first <= 0xDFFF) {
    return false;
  }

  desktopJsonAppendUtf8(out, codepoint);
  return true;
}

static size_t desktopDataJsonSkipWs(const std::string& s, size_t i) {
  while (i < s.size() && (s[i] == ' ' || s[i] == '\t' || s[i] == '\r' || s[i] == '\n')) ++i;
  return i;
}

static bool desktopDataJsonReadStringAt(const std::string& s, size_t i, String& out, size_t* endOut = nullptr) {
  if (i >= s.size() || s[i] != '"') return false;
  std::string v;
  ++i;
  while (i < s.size()) {
    char c = s[i++];
    if (c == '"') {
      out = String(v);
      if (endOut) *endOut = i;
      return true;
    }
    if (c == '\\' && i < s.size()) {
      char e = s[i++];
      switch (e) {
        case '"': v.push_back('"'); break;
        case '\\': v.push_back('\\'); break;
        case '/': v.push_back('/'); break;
        case 'b': v.push_back('\b'); break;
        case 'f': v.push_back('\f'); break;
        case 'n': v.push_back('\n'); break;
        case 'r': v.push_back('\r'); break;
        case 't': v.push_back('\t'); break;
        case 'u': if (!desktopJsonAppendUnicodeEscape(s, i, v)) v.push_back('?'); break;
        default: v.push_back(e); break;
      }
    } else {
      v.push_back(c);
    }
  }
  return false;
}

static bool desktopDataJsonReadValueAt(const std::string& s, size_t i, String& out, size_t* endOut = nullptr) {
  i = desktopDataJsonSkipWs(s, i);
  if (i >= s.size()) return false;
  if (s[i] == '"') return desktopDataJsonReadStringAt(s, i, out, endOut);
  if (s[i] == '{' || s[i] == '[') return false;
  size_t start = i;
  while (i < s.size() && s[i] != ',' && s[i] != '}' && s[i] != ']' && s[i] != '\r' && s[i] != '\n') ++i;
  std::string v = s.substr(start, i - start);
  while (!v.empty() && (v.back() == ' ' || v.back() == '\t')) v.pop_back();
  out = String(v);
  if (endOut) *endOut = i;
  return v.size() > 0;
}

static size_t desktopDataJsonFindValue(const std::string& json, const char* key, size_t from = 0) {
  std::string pat = std::string("\"") + key + "\"";
  size_t p = from;
  while ((p = json.find(pat, p)) != std::string::npos) {
    size_t colon = json.find(':', p + pat.size());
    if (colon != std::string::npos) return desktopDataJsonSkipWs(json, colon + 1);
    p += pat.size();
  }
  return std::string::npos;
}

static bool desktopDataJsonGetValue(const std::string& json, const char* key, String& out) {
  size_t p = desktopDataJsonFindValue(json, key);
  if (p == std::string::npos) return false;
  return desktopDataJsonReadValueAt(json, p, out);
}

static String desktopDataJsonFirstValue(const std::string& json, const char* const* keys, size_t count) {
  for (size_t i = 0; i < count; ++i) {
    String v;
    if (desktopDataJsonGetValue(json, keys[i], v)) {
      v = trimSafe(v);
      if (v.length() && v != "null") return v;
    }
  }
  return "";
}

static bool desktopDataJsonExtractContainerAt(const std::string& json, size_t p, char openCh, char closeCh, std::string& out) {
  if (p == std::string::npos || p >= json.size() || json[p] != openCh) return false;
  size_t start = p;
  int depth = 0;
  bool inStr = false;
  bool esc = false;
  for (; p < json.size(); ++p) {
    char c = json[p];
    if (inStr) {
      if (esc) esc = false;
      else if (c == '\\') esc = true;
      else if (c == '"') inStr = false;
      continue;
    }
    if (c == '"') inStr = true;
    else if (c == openCh) ++depth;
    else if (c == closeCh) {
      --depth;
      if (depth == 0) {
        out = json.substr(start, p - start + 1);
        return true;
      }
    }
  }
  return false;
}

static size_t desktopDataJsonFindContainerValue(const std::string& json, const char* key, char openCh, size_t from = 0) {
  std::string pat = std::string("\"") + key + "\"";
  size_t p = from;
  while ((p = json.find(pat, p)) != std::string::npos) {
    size_t colon = json.find(':', p + pat.size());
    if (colon == std::string::npos) return std::string::npos;
    size_t value = desktopDataJsonSkipWs(json, colon + 1);
    if (value != std::string::npos && value < json.size() && json[value] == openCh) return value;
    p += pat.size();
  }
  return std::string::npos;
}

static bool desktopDataJsonGetArray(const std::string& json, const char* key, std::string& out) {
  size_t p = desktopDataJsonFindContainerValue(json, key, '[');
  return desktopDataJsonExtractContainerAt(json, p, '[', ']', out);
}

static bool desktopDataJsonGetObject(const std::string& json, const char* key, std::string& out) {
  size_t p = desktopDataJsonFindContainerValue(json, key, '{');
  return desktopDataJsonExtractContainerAt(json, p, '{', '}', out);
}

static bool desktopDataJsonNextObject(const std::string& json, size_t& pos, std::string& objOut) {
  size_t start = json.find('{', pos);
  if (start == std::string::npos) return false;
  if (!desktopDataJsonExtractContainerAt(json, start, '{', '}', objOut)) return false;
  pos = start + objOut.size();
  return true;
}

static bool desktopDataJsonArrayForHeardPayload(const std::string& payload, std::string& arrOut) {
  size_t p = desktopDataJsonSkipWs(payload, 0);
  if (p < payload.size() && payload[p] == '[') return desktopDataJsonExtractContainerAt(payload, p, '[', ']', arrOut);
  const char* keys[] = { "last_heard", "traffic", "data", "results", "heard", "lastHeard" };
  for (const char* key : keys) {
    if (desktopDataJsonGetArray(payload, key, arrOut)) return true;
  }
  return false;
}

static bool desktopPopulateRadioIdEntryFromRawObject(const std::string& obj, struct RadioIdLookupCacheEntry& entry) {
  const char* nameKeys[] = { "name", "display_name", "full_name", "fullname", "label", "username" };
  String apiName = desktopDataJsonFirstValue(obj, nameKeys, sizeof(nameKeys) / sizeof(nameKeys[0]));
  if (!apiName.length()) {
    const char* firstKeys[] = { "fname", "first_name", "firstname", "forename" };
    const char* lastKeys[]  = { "lname", "last_name", "lastname", "surname" };
    apiName = buildOperatorName(desktopDataJsonFirstValue(obj, firstKeys, sizeof(firstKeys) / sizeof(firstKeys[0])),
                                desktopDataJsonFirstValue(obj, lastKeys, sizeof(lastKeys) / sizeof(lastKeys[0])));
  }
  const char* countryKeys[] = { "country", "country_name" };
  const char* stateKeys[] = { "state", "region" };
  entry.name = trimSafe(apiName);
  entry.country = desktopDataJsonFirstValue(obj, countryKeys, sizeof(countryKeys) / sizeof(countryKeys[0]));
  desktopDataJsonGetValue(obj, "city", entry.city);
  entry.city = trimSafe(entry.city);
  entry.state = desktopDataJsonFirstValue(obj, stateKeys, sizeof(stateKeys) / sizeof(stateKeys[0]));
  entry.found = entry.name.length() || entry.country.length() || entry.city.length() || entry.state.length();
  return true;
}

static bool desktopParseRadioIdUserResponseRaw(const String& payload, struct RadioIdLookupCacheEntry& entry) {
  std::string p = (std::string)payload;
  std::string obj;
  std::string arr;
  if (desktopDataJsonGetArray(p, "results", arr) || desktopDataJsonGetArray(p, "data", arr)) {
    size_t pos = 0;
    if (desktopDataJsonNextObject(arr, pos, obj)) return desktopPopulateRadioIdEntryFromRawObject(obj, entry);
    String text;
    if (desktopDataJsonReadValueAt(arr, desktopDataJsonSkipWs(arr, 1), text)) {
      entry.name = lookupPlainTextNameFromPayload(text, entry.callsign);
      entry.found = entry.name.length();
      return true;
    }
    return true;
  }
  if (desktopDataJsonGetObject(p, "user", obj) || desktopDataJsonGetObject(p, "data", obj)) {
    return desktopPopulateRadioIdEntryFromRawObject(obj, entry);
  }
  size_t root = desktopDataJsonSkipWs(p, 0);
  if (root < p.size() && p[root] == '[') {
    size_t pos = root;
    if (desktopDataJsonNextObject(p, pos, obj)) return desktopPopulateRadioIdEntryFromRawObject(obj, entry);
  } else if (root < p.size() && p[root] == '{') {
    if (desktopDataJsonExtractContainerAt(p, root, '{', '}', obj)) return desktopPopulateRadioIdEntryFromRawObject(obj, entry);
  }
  entry.name = lookupPlainTextNameFromPayload(payload, entry.callsign);
  entry.found = entry.name.length();
  return true;
}

static void desktopApplyParsedHeardList(HeardRecord* newList, int newCount) {
  applyRadioIdCacheToList(newList, newCount);
  inferModeStatusesFromHeard(newList, newCount);

  bool listChanged = !heardListsEqual(heardList, heardCount, newList, newCount);
  if (!parsingSvxlinkData) updateDmrTimeslotLiveRecordsFromList(newList, newCount);

  if (newCount == 0) {
    if (!parsingSvxlinkData) clearDmrTimeslotLiveRecords();
    if (heardCount != 0) {
      clearHeard();
      requestRedraw();
    }
    setFooterText(parsingSvxlinkData ? String("SVXLink API OK, no entries") : String("API OK, no entries"), !parsingSvxlinkData);
    return;
  }

  if (listChanged) {
    clearHeard();
    for (int i = 0; i < newCount; i++) heardList[i] = newList[i];
    heardCount = newCount;
    requestRedraw();
  }

  if (newCount > 0) {
    if (newList[0].rxFreq.length()) currentRxFreq = newList[0].rxFreq;
    if (newList[0].txFreq.length()) currentTxFreq = newList[0].txFreq;
    queueRadioIdLookupForRecord(newList[0]);
    if (!sameRecord(liveRecord, newList[0])) {
      notifyCydNewHeardStation(liveRecord.callsign, newList[0].callsign);
      liveRecord = newList[0];
      updateSessionInfoFromRecord(liveRecord);
      liveRecordMillis = millis();
      requestRedraw();
      noteScreenActivity(false);
    } else if (!parsingSvxlinkData) {
      liveRecordMillis = millis();
    }
  }

  String okFooter = parsingSvxlinkData ? (String("SVXLink API updated from ") + displayBackendHost()) : (String("Updated from ") + displayBackendHost());
  setFooterText(okFooter, !parsingSvxlinkData);
}

static bool desktopParseHeardArrayRaw(const String& payload) {
  std::string arr;
  if (!desktopDataJsonArrayForHeardPayload((std::string)payload, arr)) {
    lastError = "Desktop JSON object missing heard array";
    return false;
  }

  HeardRecord newList[MAX_HEARD];
  int newCount = 0;
  size_t pos = 0;
  std::string obj;
  while (newCount < MAX_HEARD && desktopDataJsonNextObject(arr, pos, obj)) {
    HeardRecord r;
    const char* timeKeys[] = { "time_utc", "timestamp", "time", "time_local", "datetime" };
    const char* modeKeys[] = { "mode", "module", "source_mode" };
    const char* callKeys[] = { "callsign", "callsign_long", "call", "station" };
    const char* nameKeys[] = { "name", "display_name", "full_name", "fullname" };
    const char* firstKeys[] = { "fname", "first_name", "firstname", "forename" };
    const char* lastKeys[] = { "lname", "last_name", "lastname", "surname" };
    const char* countryKeys[] = { "country", "country_name" };
    const char* gridKeys[] = { "grid", "locator", "maidenhead", "qth_locator" };
    const char* targetKeys[] = { "target", "talkgroup", "destination", "reflector", "dst", "dst_tg" };
    const char* targetNameKeys[] = { "target_name", "talkgroup_name", "room_name", "reflector_name", "tg_name" };
    const char* tsKeys1[] = { "timeslot", "time_slot", "timeSlot", "slot", "ts" };
    const char* tsKeys2[] = { "TS", "dmr_slot", "dmrSlot", "DMRSlot", "TimeSlot" };
    const char* srcKeys[] = { "src", "source", "source_system" };
    const char* durationKeys[] = { "duration", "length" };
    const char* lossKeys[] = { "loss", "packet_loss" };
    const char* berKeys[] = { "bit_error_rate", "ber" };
    const char* rssiKeys[] = { "rssi", "signal" };
    const char* rxKeys[] = { "rxFreq", "rx_freq", "RXFrequency", "rx_frequency" };
    const char* txKeys[] = { "txFreq", "tx_freq", "TXFrequency", "tx_frequency" };

    r.timeUtc = normalizeHeardTimeDisplay(desktopDataJsonFirstValue(obj, timeKeys, sizeof(timeKeys)/sizeof(timeKeys[0])));
    r.mode = desktopDataJsonFirstValue(obj, modeKeys, sizeof(modeKeys)/sizeof(modeKeys[0]));
    r.callsign = normalizeHamCallsign(desktopDataJsonFirstValue(obj, callKeys, sizeof(callKeys)/sizeof(callKeys[0])));
    String apiName = desktopDataJsonFirstValue(obj, nameKeys, sizeof(nameKeys)/sizeof(nameKeys[0]));
    r.name = trimSafe(apiName.length() ? apiName : buildOperatorName(desktopDataJsonFirstValue(obj, firstKeys, sizeof(firstKeys)/sizeof(firstKeys[0])),
                                                                      desktopDataJsonFirstValue(obj, lastKeys, sizeof(lastKeys)/sizeof(lastKeys[0]))));
    r.country = desktopDataJsonFirstValue(obj, countryKeys, sizeof(countryKeys)/sizeof(countryKeys[0]));
    r.grid = desktopDataJsonFirstValue(obj, gridKeys, sizeof(gridKeys)/sizeof(gridKeys[0]));
    r.target = desktopDataJsonFirstValue(obj, targetKeys, sizeof(targetKeys)/sizeof(targetKeys[0]));
    r.targetName = desktopDataJsonFirstValue(obj, targetNameKeys, sizeof(targetNameKeys)/sizeof(targetNameKeys[0]));
    r.timeslot = normalizeDmrTimeslot(desktopDataJsonFirstValue(obj, tsKeys1, sizeof(tsKeys1)/sizeof(tsKeys1[0])));
    if (!r.timeslot.length()) r.timeslot = normalizeDmrTimeslot(desktopDataJsonFirstValue(obj, tsKeys2, sizeof(tsKeys2)/sizeof(tsKeys2[0])));
    if (!r.timeslot.length()) r.timeslot = extractDmrTimeslotFromText(firstNonEmpty(r.mode, r.target, r.targetName, desktopDataJsonFirstValue(obj, srcKeys, sizeof(srcKeys)/sizeof(srcKeys[0]))));
    r.src = desktopDataJsonFirstValue(obj, srcKeys, sizeof(srcKeys)/sizeof(srcKeys[0]));
    r.duration = desktopDataJsonFirstValue(obj, durationKeys, sizeof(durationKeys)/sizeof(durationKeys[0]));
    r.loss = desktopDataJsonFirstValue(obj, lossKeys, sizeof(lossKeys)/sizeof(lossKeys[0]));
    r.ber = desktopDataJsonFirstValue(obj, berKeys, sizeof(berKeys)/sizeof(berKeys[0]));
    r.rssi = desktopDataJsonFirstValue(obj, rssiKeys, sizeof(rssiKeys)/sizeof(rssiKeys[0]));
    r.rxFreq = desktopDataJsonFirstValue(obj, rxKeys, sizeof(rxKeys)/sizeof(rxKeys[0]));
    r.txFreq = desktopDataJsonFirstValue(obj, txKeys, sizeof(txKeys)/sizeof(txKeys[0]));
    if (parsingSvxlinkData && !r.mode.length()) r.mode = "SVXLink";
    if (parsingSvxlinkData && !r.src.length()) r.src = "SVXRef";
    r.valid = r.callsign.length() > 0;
    if (r.valid) newList[newCount++] = r;
  }

  if (desktopVerboseTraceEnabled()) desktopTrace("[DESKTOP] parsed heard JSON: %d entries.\n", newCount);
  desktopApplyParsedHeardList(newList, newCount);

  return true;
}
#endif

bool parseRadioIdUserResponse(const String& payload, struct RadioIdLookupCacheEntry& entry) {
  entry.found = false;
  entry.name = "";
  entry.country = "";
  entry.city = "";
  entry.state = "";

#if DISPLAY_BACKEND_IS_DESKTOP
  return desktopParseRadioIdUserResponseRaw(payload, entry);
#endif

  DynamicJsonDocument doc(4096);
  DeserializationError err = deserializeJson(doc, payload);
  if (!err) {
    if (doc.is<JsonObject>()) {
      JsonObject root = doc.as<JsonObject>();

      JsonArray results = root["results"].as<JsonArray>();
      if (!results.isNull()) {
        if (results.size() == 0) return true;
        JsonVariant first = results[0];
        if (first.is<JsonObject>()) return populateRadioIdEntryFromJsonObject(first.as<JsonObject>(), entry);
        if (first.is<const char*>()) {
          entry.name = lookupPlainTextNameFromPayload(String(first.as<const char*>()), entry.callsign);
          entry.found = entry.name.length();
          return true;
        }
      }

      if (root["user"].is<JsonObject>()) return populateRadioIdEntryFromJsonObject(root["user"].as<JsonObject>(), entry);
      if (root["data"].is<JsonObject>()) return populateRadioIdEntryFromJsonObject(root["data"].as<JsonObject>(), entry);
      if (root["data"].is<JsonArray>()) {
        JsonArray data = root["data"].as<JsonArray>();
        if (data.size() == 0) return true;
        JsonVariant first = data[0];
        if (first.is<JsonObject>()) return populateRadioIdEntryFromJsonObject(first.as<JsonObject>(), entry);
        if (first.is<const char*>()) {
          entry.name = lookupPlainTextNameFromPayload(String(first.as<const char*>()), entry.callsign);
          entry.found = entry.name.length();
          return true;
        }
      }

      if (populateRadioIdEntryFromJsonObject(root, entry)) return true;
      return true;
    }

    if (doc.is<JsonArray>()) {
      JsonArray arr = doc.as<JsonArray>();
      if (arr.size() == 0) return true;
      JsonVariant first = arr[0];
      if (first.is<JsonObject>()) return populateRadioIdEntryFromJsonObject(first.as<JsonObject>(), entry);
      if (first.is<const char*>()) {
        entry.name = lookupPlainTextNameFromPayload(String(first.as<const char*>()), entry.callsign);
        entry.found = entry.name.length();
        return true;
      }
      return true;
    }

    if (doc.is<const char*>()) {
      entry.name = lookupPlainTextNameFromPayload(String(doc.as<const char*>()), entry.callsign);
      entry.found = entry.name.length();
      return true;
    }
  }

  entry.name = lookupPlainTextNameFromPayload(payload, entry.callsign);
  entry.found = entry.name.length();
  return true;
}

bool fetchRadioIdProfile(const String& normalizedCallsign, struct RadioIdLookupCacheEntry& outEntry) {
  String url = buildRadioIdUsersUrl(normalizedCallsign);
  if (!url.length()) return false;

  String payload;
  int code = 0;
  bool ok = httpGetString(url, payload, code, "application/json, text/plain;q=0.9, text/html;q=0.8", "");
  if (!ok) {
    return false;
  }

  outEntry = RadioIdLookupCacheEntry();
  outEntry.callsign = normalizedCallsign;
  outEntry.valid = true;
  outEntry.lastFetchMillis = millis();
  ok = parseRadioIdUserResponse(payload, outEntry);
  if (!ok) {
  } else if (outEntry.found) {
  }
  return ok;
}

void applyRadioIdCacheToRecord(struct HeardRecord& r, bool allowFetch) {
  if (!cfg.radioIdLookupEnabled) return;

  String normalized = normalizeHamCallsign(r.callsign);
  if (!normalized.length()) return;

  struct RadioIdLookupCacheEntry* entry = radioIdLookupCacheSlotForCallsign(normalized, false);
  if (!entry || !entry->valid || !entry->lastFetchMillis) {
    if (allowFetch && radioIdLookupNeeded(r.callsign, r.name)) { }
    return;
  }

  if (radioIdLookupNeeded(r.callsign, r.name) && entry->name.length()) r.name = entry->name;
  if (!trimSafe(r.country).length() && entry->country.length()) r.country = entry->country;
}

void applyRadioIdCacheToList(struct HeardRecord* list, int count) {
  if (count <= 0) return;
  for (int i = 0; i < count; ++i) applyRadioIdCacheToRecord(list[i], false);
}

bool applyRadioIdCacheToActiveData() {
  bool changed = false;

  for (int i = 0; i < heardCount; ++i) {
    HeardRecord before = heardList[i];
    applyRadioIdCacheToRecord(heardList[i], false);
    if (!sameRecord(before, heardList[i])) changed = true;
  }

  HeardRecord beforeLive = liveRecord;
  applyRadioIdCacheToRecord(liveRecord, false);
  if (!sameRecord(beforeLive, liveRecord)) changed = true;

  return changed;
}

String radioIdDisplayNameForRecord(const struct HeardRecord& r, bool allowFetch) {
  String displayName = trimSafe(r.name);
  if (normalizeModeName(r.mode) == "SVXLINK") displayName = cleanSvxlinkTargetValue(displayName);
  if (!radioIdLookupNeeded(r.callsign, displayName)) return displayName;

  String normalized = normalizeHamCallsign(r.callsign);
  if (!normalized.length()) return displayName;

  struct RadioIdLookupCacheEntry* entry = radioIdLookupCacheSlotForCallsign(normalized, false);
  if (entry && entry->valid && entry->name.length()) return trimSafe(entry->name);
  if (allowFetch) { }

  return displayName;
}

String radioIdDisplayCountryForRecord(const struct HeardRecord& r, bool allowFetch) {
  String currentCountry = trimSafe(r.country);
  if (currentCountry.length()) return currentCountry;

  String normalized = normalizeHamCallsign(r.callsign);
  if (!normalized.length()) return currentCountry;

  struct RadioIdLookupCacheEntry* entry = radioIdLookupCacheSlotForCallsign(normalized, false);
  if (entry && entry->valid && entry->country.length()) return trimSafe(entry->country);
  if (allowFetch) { }

  return currentCountry;
}

String nextRadioIdLookupCandidate() {
  if (!cfg.radioIdLookupEnabled || WiFi.status() != WL_CONNECTED) return "";

  auto pick = [&](const HeardRecord& rec) -> String {
    String normalized = normalizeHamCallsign(rec.callsign);
    if (!normalized.length()) return "";

    struct RadioIdLookupCacheEntry* entry = radioIdLookupCacheSlotForCallsign(normalized, false);
    unsigned long now = millis();
    if (entry && entry->valid && entry->lastFetchMillis) {
      unsigned long age = now - entry->lastFetchMillis;
      if (entry->found && age < RADIOID_LOOKUP_TTL_MS) return "";
      if (!entry->found && age < RADIOID_LOOKUP_RETRY_MS) return "";
    }

    if (!radioIdLookupNeeded(rec.callsign, rec.name) && trimSafe(rec.country).length()) return "";
    return normalized;
  };

  if (detailPopupOpen && selectedHeardIndex >= 0 && selectedHeardIndex < heardCount) {
    String candidate = pick(heardList[selectedHeardIndex]);
    if (candidate.length()) return candidate;
  }

  if (isLiveActive()) {
    String candidate = pick(liveRecord);
    if (candidate.length()) return candidate;
  }

  int rows = min(heardCount, 5);
  for (int i = 0; i < rows; ++i) {
    String candidate = pick(heardList[i]);
    if (candidate.length()) return candidate;
  }

  return "";
}

void processRadioIdLookups() {
  if (!cfg.radioIdLookupEnabled || WiFi.status() != WL_CONNECTED) return;
  if (!pendingRadioIdLookupCallsign.length()) return;

  unsigned long now = millis();
  if (now - lastRadioIdLookupMillis < RADIOID_LOOKUP_MIN_INTERVAL_MS) return;

  String normalized = pendingRadioIdLookupCallsign;
  pendingRadioIdLookupCallsign = "";

  struct RadioIdLookupCacheEntry* cached = radioIdLookupCacheSlotForCallsign(normalized, false);
  if (cached && cached->valid && cached->lastFetchMillis) {
    unsigned long age = now - cached->lastFetchMillis;
    if ((cached->found && age < RADIOID_LOOKUP_TTL_MS) || (!cached->found && age < RADIOID_LOOKUP_RETRY_MS)) {
      if (applyRadioIdCacheToActiveData()) { saveActiveHeardCache(); requestRedraw(); }
      return;
    }
  }

  lastRadioIdLookupMillis = now;

  struct RadioIdLookupCacheEntry fetched;
  if (!fetchRadioIdProfile(normalized, fetched)) {
    return;
  }

  struct RadioIdLookupCacheEntry* slot = radioIdLookupCacheSlotForCallsign(normalized, true);
  if (!slot) return;
  *slot = fetched;

  if (applyRadioIdCacheToActiveData()) { saveActiveHeardCache(); requestRedraw(); }
}

String flagExistingPathForCode(const String& cc, bool preferLarge) {
  if (!cc.length()) return "";

  String p;

  if (preferLarge) {
    p = String("/flags/") + cc + "_64.png";
    if (storageExists(p.c_str())) return p;
    p = String("/") + cc + "_64.png";
    if (storageExists(p.c_str())) return p;
  }

  p = String("/flags/") + cc + ".png";
  if (storageExists(p.c_str())) return p;
  p = String("/") + cc + ".png";
  if (storageExists(p.c_str())) return p;

  if (preferLarge) {
    p = String("/flags/") + cc + "_64.bmp";
    if (storageExists(p.c_str())) return p;
    p = String("/") + cc + "_64.bmp";
    if (storageExists(p.c_str())) return p;
  }

  p = String("/flags/") + cc + ".bmp";
  if (storageExists(p.c_str())) return p;
  p = String("/") + cc + ".bmp";
  if (storageExists(p.c_str())) return p;

  return "";
}

String flagFilePathFromCode(const String& code, bool preferLarge) {
  String cc = trimSafe(code);
  cc.toLowerCase();

  String p = flagExistingPathForCode(cc, preferLarge);
  if (p.length()) return p;

  if (cc != "de") {
    p = flagExistingPathForCode("de", preferLarge);
    if (p.length()) return p;
  }

  return preferLarge ? "/flags/de_64.png" : "/flags/de.png";
}

String flagBmpPathFromCode(const String& code) {
  return flagFilePathFromCode(code, false);
}

int responsiveFlagIconSize() {
  int size = min(UW(32), UH(32));
  size = constrain(size, 24, 64);
  return size;
}

bool flagPngDimensionsFromSD(const char *filename, int16_t &pngW, int16_t &pngH) {
  pngW = 0;
  pngH = 0;
  if (!filename) return false;

  int32_t rc = pngDecoder.open(filename, pngOpen, pngClose, pngRead, pngSeek, pngDraw);
  if (rc != PNG_SUCCESS) {
    pngClose(nullptr);
    return false;
  }

  int32_t w = pngDecoder.getWidth();
  int32_t h = pngDecoder.getHeight();
  pngDecoder.close();
  pngClose(nullptr);

  if (w <= 0 || h <= 0 || w > 512 || h > 512) return false;
  pngW = (int16_t)w;
  pngH = (int16_t)h;
  return true;
}

static bool flagPathIsPng(const String& path) {
  String p = path;
  p.toLowerCase();
  return p.endsWith(".png");
}

bool drawFlagFileCentered(const String& path, int x, int y, int w, int h, uint16_t bg565) {
  if (!path.length() || w <= 0 || h <= 0) return false;

  if (flagPathIsPng(path)) {
    int16_t pngW = 0;
    int16_t pngH = 0;
    if (!flagPngDimensionsFromSD(path.c_str(), pngW, pngH) || pngW <= 0 || pngH <= 0) return false;
    if (pngW > w || pngH > h) return false;

    int drawX = x + (w - pngW) / 2;
    int drawY = y + (h - pngH) / 2;
    return drawPngFromSD(path.c_str(), drawX, drawY, pngW, pngH, bg565);
  }

  int16_t bmpW = 0;
  int16_t bmpH = 0;
  if (!bmp24DimensionsFromSD(path.c_str(), bmpW, bmpH) || bmpW <= 0 || bmpH <= 0) return false;

  float scale = 1.0f;
  if (bmpW > w || bmpH > h) {
    float scaleW = (float)w / (float)bmpW;
    float scaleH = (float)h / (float)bmpH;
    scale = scaleW < scaleH ? scaleW : scaleH;
  }
  if (scale <= 0.0f) return false;

  int drawW = max(1, (int)((float)bmpW * scale + 0.5f));
  int drawH = max(1, (int)((float)bmpH * scale + 0.5f));
  int drawX = x + (w - drawW) / 2;
  int drawY = y + (h - drawH) / 2;

#if DISPLAY_BACKEND_IS_GFX_COMPAT
  drawX -= 8;
  drawY -= 8;
#endif

  if (drawW == bmpW && drawH == bmpH) return drawBmp24FromSD(path.c_str(), drawX, drawY, drawW, drawH);
  return drawBmp24ScaledFromSD(path.c_str(), drawX, drawY, drawW, drawH);
}

bool drawFlagForCountryCode(int x, int y, int w, int h, const String& code, uint16_t bg565) {
  if (w <= 0 || h <= 0) return false;
  bool preferLarge = min(w, h) >= 48;
  String path = flagFilePathFromCode(code, preferLarge);
  return drawFlagFileCentered(path, x, y, w, h, bg565);
}

bool drawFlagForCallsign(int x, int y, int w, int h, const String& callsign, uint16_t bg565) {
  return drawFlagForCountryCode(x, y, w, h, countryCodeFromCallsign(callsign), bg565);
}

String getHeaderTimeText();


String getLastHeardFilterLabel() {
  switch (lastHeardFilter) {
    case LAST_HEARD_FILTER_DMR: return "DMR";
    case LAST_HEARD_FILTER_DSTAR: return "DSTAR";
    case LAST_HEARD_FILTER_YSF: return "YSF";
    case LAST_HEARD_FILTER_P25: return "P25";
    case LAST_HEARD_FILTER_NXDN: return "NXDN";
    case LAST_HEARD_FILTER_POCSAG: return "POCSAG";
    case LAST_HEARD_FILTER_ALL:
    default: return "ALL";
  }
}

String getLastHeardSortLabel() {
  switch (lastHeardSort) {
    case LAST_HEARD_SORT_CALLSIGN: return "CALL";
    case LAST_HEARD_SORT_MODE: return "MODE";
    case LAST_HEARD_SORT_NEWEST:
    default: return "NEWEST";
  }
}

bool heardRecordMatchesLastHeardFilter(const HeardRecord& rec) {
  if (lastHeardFilter == LAST_HEARD_FILTER_ALL) return true;
  String mode = normalizeModeName(rec.mode);
  if (lastHeardFilter == LAST_HEARD_FILTER_DMR) return mode == "DMR";
  if (lastHeardFilter == LAST_HEARD_FILTER_DSTAR) return mode == "DSTAR";
  if (lastHeardFilter == LAST_HEARD_FILTER_YSF) return mode == "YSF";
  if (lastHeardFilter == LAST_HEARD_FILTER_P25) return mode == "P25";
  if (lastHeardFilter == LAST_HEARD_FILTER_NXDN) return mode == "NXDN";
  if (lastHeardFilter == LAST_HEARD_FILTER_POCSAG) return mode == "POCSAG";
  return true;
}

static int compareLastHeardField(const String& a, const String& b) {
  String aa = a;
  String bb = b;
  aa.toUpperCase();
  bb.toUpperCase();
  return aa.compareTo(bb);
}

int buildLastHeardVisibleIndices(int* outIndices, int maxCount) {
  if (!outIndices || maxCount <= 0) return 0;
  int count = 0;
  for (int i = 0; i < heardCount && count < maxCount; i++) {
    if (heardRecordMatchesLastHeardFilter(heardList[i])) outIndices[count++] = i;
  }

  if (lastHeardSort == LAST_HEARD_SORT_NEWEST || count <= 1) return count;

  for (int i = 0; i < count - 1; i++) {
    for (int j = i + 1; j < count; j++) {
      bool swapNeeded = false;
      const HeardRecord& a = heardList[outIndices[i]];
      const HeardRecord& b = heardList[outIndices[j]];

      if (lastHeardSort == LAST_HEARD_SORT_CALLSIGN) {
        int cmp = compareLastHeardField(a.callsign, b.callsign);
        if (cmp == 0) cmp = compareLastHeardField(a.timeUtc, b.timeUtc);
        swapNeeded = cmp > 0;
      } else if (lastHeardSort == LAST_HEARD_SORT_MODE) {
        int cmp = compareLastHeardField(normalizeModeName(a.mode), normalizeModeName(b.mode));
        if (cmp == 0) cmp = compareLastHeardField(a.callsign, b.callsign);
        if (cmp == 0) cmp = compareLastHeardField(a.timeUtc, b.timeUtc);
        swapNeeded = cmp > 0;
      }

      if (swapNeeded) {
        int tmp = outIndices[i];
        outIndices[i] = outIndices[j];
        outIndices[j] = tmp;
      }
    }
  }

  return count;
}

void normalizeLastHeardBrowseState() {
  int indices[MAX_HEARD];
  int visibleCount = buildLastHeardVisibleIndices(indices, MAX_HEARD);
  int maxPage = visibleCount > 0 ? ((visibleCount - 1) / LAST_HEARD_ROWS_PER_PAGE) : 0;
  if (lastHeardPageIndex < 0) lastHeardPageIndex = 0;
  if (lastHeardPageIndex > maxPage) lastHeardPageIndex = maxPage;
}

void normalizeSvxlinkHeardBrowseState() {
  int maxPage = heardCount > 0 ? ((heardCount - 1) / LAST_HEARD_ROWS_PER_PAGE) : 0;
  if (lastHeardPageIndex < 0) lastHeardPageIndex = 0;
  if (lastHeardPageIndex > maxPage) lastHeardPageIndex = maxPage;
}

void drawHeaderClockBox() {
  const int clockX = UX(246);
  const int clockY = UY(6);
  const int clockW = UW(68);
  const int clockH = UH(24);

  fillSoftPanel(clockX, clockY, clockW, clockH, theme.panel2, theme.border, 8);

  tft.setTextDatum(MC_DATUM);
  tft.setTextFont(2);
  tft.setTextColor(TFT_WHITE, theme.panel2);
  tft.drawString(getHeaderTimeText(), clockX + clockW / 2, clockY + clockH / 2);
  tft.setTextDatum(TL_DATUM);
}

void drawTopTabs() {
  const int tabY = UY(6);
  const int tabH = UH(24);
  const int tabGap = UW(4);
  const int tabW = UW(54);
  const int startX = UX(6);
  const bool showApTab = setupRequired && apModeActive;
  const bool hideSecondTab = isHamqslBackend() || isScreenMirrorBackend();

  const Page pages[4] = {PAGE_LIVE, PAGE_LAST, PAGE_STATUS, showApTab ? PAGE_AP : PAGE_INFO};
  const bool watch = svxlinkFeatureEnabled() || aprsFeatureEnabled() || weatherFeatureEnabled() || hamqslFeatureEnabled() || adsbFeatureEnabled() || screenMirrorFeatureEnabled();
  const char* heardLabel = isWeatherBackend() ? "Cast" : ((isAprsBackend() || isAdsbBackend()) ? "RADAR" : "HEARD");
  const char* labels[4] = {watch ? "WATCH" : "LIVE", heardLabel, "STATUS", showApTab ? "AP" : "INFO"};
  const int clearPadX = max(1, UW(1));
  const int clearPadY = max(1, UH(1));

  tft.fillRect(0, 0, SCREEN_W, UY(34), theme.bg);

  for (int i = 0; i < 4; i++) {
    if (hideSecondTab && i == 1) continue;

    int slot = (hideSecondTab && i > 1) ? (i - 1) : i;
    int x = startX + slot * (tabW + tabGap);
    uint16_t fill = (currentPage == pages[i]) ? theme.tabActive : theme.tabIdle;
    if (pages[i] == PAGE_AP && apModeActive) fill = theme.tabActive;
    fillSoftPanel(x, tabY, tabW, tabH, fill, theme.border, 8);

    tft.setTextDatum(MC_DATUM);
    tft.setTextFont(2);
    tft.setTextColor(TFT_WHITE, fill);
    tft.drawString(labels[i], x + tabW / 2, tabY + tabH / 2);
  }

  if (hideSecondTab) {
    int unusedX = startX + 3 * (tabW + tabGap);
    tft.fillRect(unusedX - clearPadX, tabY - clearPadY, tabW + clearPadX * 2, tabH + clearPadY * 2, theme.bg);
  }

  drawHeaderClockBox();
}

void drawFooter() {
  const bool largeFooterFont = (max(SCREEN_W, SCREEN_H) >= 800 && min(SCREEN_W, SCREEN_H) >= 480);
  const uint8_t footerFont = largeFooterFont ? 2 : smallFont;
  const int footerY = largeFooterFont ? UY(226) : UY(227);

  tft.fillRect(0, UY(222), SCREEN_W, UH(18), theme.panel2);
  tft.drawFastHLine(0, UY(221), SCREEN_W, theme.border);
  tft.setTextDatum(TL_DATUM);
  tft.setTextFont(footerFont);
  tft.setTextColor(theme.subtext, theme.panel2);
#if MMDVM_ENABLE_AUTOBAHN_TRAFFIC
  const String shownFooter = cfg.trafficEnabled ? trafficFooterDisplayText() : footerText;
  if (cfg.trafficEnabled) {
    tft.drawString(forcedScrollingTextFrameInCurrentFont(shownFooter, SCREEN_W - UX(8)), UX(4), footerY);
  } else {
    tft.drawString(fitTextInCurrentFont(shownFooter, SCREEN_W - UX(8)), UX(4), footerY);
  }
#else
  tft.drawString(fitTextInCurrentFont(footerText, SCREEN_W - UX(8)), UX(4), footerY);
#endif
}

void clearBody() {
  tft.fillRect(0, UY(34), SCREEN_W, UY(188), theme.bg);
}

String countryCodeFromCallsign(const String& cs) {
  String c = normalizeHamCallsign(cs);
  c.toUpperCase();
  if (!c.length()) return "";

  static const char rules[] =
    "un:4U;icao:4Y;wmo:C7;no:3Y,JW,JX,LA,LB,LC,LD,LE,LF,LG,LH,LI,LJ,LK,LL,LM,LN;hk:VR;mo:XX;ps:E4;"
    "uk:2,G,M,VP,VQ,VS,ZB,ZC,ZD,ZE,ZF,ZG,ZH,ZI,ZJ,ZN,ZO,ZQ;"
    "de:DA,DB,DC,DD,DE,DF,DG,DH,DI,DJ,DK,DL,DM,DN,DO,DP,DQ,DR,Y2,Y3,Y4,Y5,Y6,Y7,Y8,Y9;"
    "fr:F,HW,HX,HY,TH,TK,TM,TO,TP,TQ,TV,TW,TX;es:EA,EB,EC,ED,EE,EF,EG,EH,AM,AN,AO;it:I;"
    "nl:PA,PB,PC,PD,PE,PF,PG,PH,PI;be:ON,OO,OP,OQ,OR,OS,OT;dk:OU,OV,OW,OX,OY,OZ,5P,5Q,XP;fi:OH,OF,OG,OI,OJ;"
    "se:SA,SB,SC,SD,SE,SF,SG,SH,SI,SJ,SK,SL,SM,7S,8S;"
    "at:OE;cz:OK,OL;sk:OM;ch:HB,HE;lu:LX;lt:LY;bg:LZ;md:ER;ee:ES;by:EU,EV,EW;am:EK;kg:EX;tj:EY;tm:EZ;si:S5;"
    "hr:9A;hu:HA,HG;pl:HF,3Z,SN,SO,SP,SQ,SR;ro:YO,YP,YQ,YR;rs:YT,YU;mk:Z3;ba:E7;me:4O;gr:SV,SW,SX,SY,SZ,J4;"
    "tr:TA,TB,TC,YM;sm:T7;pt:CT,CQ,CR,CS,CU;ie:EI,EJ;"
    "ru:UA,UB,UC,UD,UE,UF,UG,UH,UI,RA,RB,RC,RD,RE,RF,RG,RH,RI,RJ,RK,RL,RM,RN,RO,RP,RQ,RR,RS,RT,RU,RV,RW,RX,RY,RZ;"
    "ua:UR,US,UT,UU,UV,UW,UX,UY,UZ,EM,EN,EO;uz:UJ,UK,UL,UM;kz:UN,UO,UP,UQ;"
    "us:K,N,W,AA,AB,AC,AD,AE,AF,AG,AH,AI,AJ,AK,KA,KB,KC,KD,KE,KF,KG,KH,KI,KJ,KK,KL,KM,KN,KO,KP,KQ,KR,KS,KT,KU,KV,KW,KX,KY,KZ,NA,NB,NC,ND,NE,NF,NG,NH,NI,NJ,NK,NL,NM,NN,NO,NP,NQ,NR,NS,NT,NU,NV,NW,NX,NY,NZ,WA,WB,WC,WD,WE,WF,WG,WH,WI,WJ,WK,WL,WM,WN,WO,WP,WQ,WR,WS,WT,WU,WV,WW,WX,WY,WZ;"
    "ca:CF,CG,CH,CI,CJ,CK,CY,CZ,VA,VB,VC,VD,VE,VF,VG,VO,VX,VY,XJ,XK,XL,XM,XN,XO;"
    "mx:XA,XB,XC,XD,XE,XF,XG,XH,XI,4A,4B,4C,6D,6E,6F,6G,6H,6I,6J;ag:V2;bz:V3;kn:V4;gd:J3;lc:J6;dm:J7;vc:J8;"
    "bb:8P;gy:8R;tt:9Y,9Z;bs:C6;cu:CO,CL,CM,T4;pa:HP,HO,H3,H8,H9,3E,3F;aw:P4;cw:PJ;sr:PZ;cr:TI,TE;gt:TG,TD;"
    "ni:YN,H6,H7,HT;hn:HR,HQ;sv:HU,YS;do:HI;ht:HH,4V;"
    "ar:AY,AZ,L2,L3,L4,L5,L6,L7,L8,L9,LO,LP,LQ,LR,LS,LT,LU,LV,LW;bo:CP;uy:CX,CV,CW;ec:HC,HD;co:HK,HJ,5J,5K;"
    "pe:OA,OB,OC,4T;ve:YV,YW,YX,YY,4M;br:PP,PQ,PR,PS,PT,PU,PV,PW,PX,PY,ZV,ZW,ZX,ZY,ZZ;"
    "cl:CA,CB,CC,CD,CE,3G,XQ,XR;py:ZP;bw:A2,8O;mu:3B;gq:3C;fj:3DN;sz:3D;gn:3D,3DN,3X;ly:5A;tz:5H,5I;"
    "lr:5L,5M,6Z,A8,D5,EL;ng:5N,5O;mg:5R,5S,6X;mr:5T;ne:5U;tg:5V;ug:5X;ke:5Y,5Z;sn:6V,6W;ls:7P;mw:7Q;"
    "dz:7R,7T,7U,7V,7W,7X,7Y;et:9E,9F,ET;gh:9G;zm:9I,9J;sl:9L;cd:9O,9P,9Q,9R,9S,9T;bi:9U;rw:9X;gm:C5;mz:C8,C9;"
    "ma:CN,5C,5D,5E,5F,5G;ao:D2,D3;cv:D4;km:D6;dj:J2;sc:S7;za:S8,ZR,ZS,ZT,ZU;st:S9;"
    "eg:SU,SSA,SSB,SSC,SSD,SSE,SSF,SSG,SSH,SSI,SSJ,SSK,SSL,SSM;"
    "sd:SSN,SSO,SSP,SSQ,SSR,SSS,SST,SSU,SSV,SSW,SSX,SSY,SSZ,ST,6T,6U;cm:TJ;cf:TL;cg:TN;ga:TR;tn:TS,3V;td:TT;"
    "ci:TU;bj:TY;ml:TZ;bf:XT;zw:Z2;ss:Z8;az:4J,4K;ge:4L;il:4X,4Z;cy:5B,C4,H2,P3;ye:7O;sa:7Z,8Z,HZ;kw:9K;np:9N;"
    "om:A4;bt:A5;ae:A6;qa:A7;bh:A9;pk:AP,AQ,AR,AS,6P,6Q,6R,6S;ir:EP,EQ,9B,9C,9D;iq:HN,YI;jo:JY;lb:OD;sy:YK,6C;"
    "ps:E4;af:T6,YA;mv:8Q;in:8T,8U,8V,8W,8X,8Y,AT,AU,AV,AW,VT,VU,VV,VW;my:9M,9W;sg:9V,S6;"
    "cn:B,3H,3I,3J,3K,3L,3M,3N,3O,3P,3Q,3R,3S,3T,3U,BA,BB,BC,BD,BE,BF,BG,BH,BI,BJ,BK,BL,BM,BN,BO,BP,BQ,BR,BS,BT,BU,BV,BW,BX,BY,BZ,XS;"
    "tw:BV;kr:DS,DT,D7,D8,D9,6K,6L,6M,6N,HL;kp:HM,P5,P6,P7,P8,P9;th:E2,HS;"
    "jp:JA,JB,JC,JD,JE,JF,JG,JH,JI,JJ,JK,JL,JM,JN,JO,JP,JQ,JR,JS,7J,7K,7L,7M,7N,8J,8K,8L,8M,8N;mn:JT,JU,JV;"
    "id:PK,PL,PM,PN,PO,7A,7B,7C,7D,7E,7F,7G,7H,7I,8A,8B,8C,8D,8E,8F,8G,8H,8I,JZ,YB,YC,YD,YE,YF,YG,YH;bn:V8;"
    "kh:XU;vn:XV,3W;la:XW;mm:XY,XZ;pg:P2;to:A3;nr:C2;ck:E5;nu:E6;sb:H4;tv:T2;ki:T3;pw:T8;fm:V6;mh:V7;vu:YJ;"
    "tl:4W;au:AX,VH,VI,VJ,VK,VL,VM,VN,VZ;nz:ZK,ZL,ZM;ws:5W;";

  const char* rule = rules;
  while (*rule) {
    const char* codeEnd = strchr(rule, ':');
    if (!codeEnd) break;
    const char* ruleEnd = strchr(codeEnd + 1, ';');
    if (!ruleEnd) break;

    const char* token = codeEnd + 1;
    while (token < ruleEnd) {
      const char* tokenEnd = token;
      while (tokenEnd < ruleEnd && *tokenEnd != ',') ++tokenEnd;
      size_t prefixLen = (size_t)(tokenEnd - token);
      if (prefixLen && c.length() >= prefixLen && memcmp(c.c_str(), token, prefixLen) == 0) {
        size_t codeLen = (size_t)(codeEnd - rule);
        char code[6];
        if (codeLen >= sizeof(code)) codeLen = sizeof(code) - 1;
        memcpy(code, rule, codeLen);
        code[codeLen] = 0;
        return String(code);
      }
      token = tokenEnd + 1;
    }
    rule = ruleEnd + 1;
  }

  return "de";
}

uint16_t bmpRead16(fs::File &f) {
  uint16_t result;
  ((uint8_t *)&result)[0] = f.read();
  ((uint8_t *)&result)[1] = f.read();
  return result;
}

uint32_t bmpRead32(fs::File &f) {
  uint32_t result;
  ((uint8_t *)&result)[0] = f.read();
  ((uint8_t *)&result)[1] = f.read();
  ((uint8_t *)&result)[2] = f.read();
  ((uint8_t *)&result)[3] = f.read();
  return result;
}

bool bmp24DimensionsFromSD(const char *filename, int16_t &bmpW, int16_t &bmpH) {
  bmpW = 0;
  bmpH = 0;

  File bmpFS = storageOpen(filename, FILE_READ);
  if (!bmpFS) return false;

  if (bmpRead16(bmpFS) != 0x4D42) {
    bmpFS.close();
    return false;
  }

  bmpRead32(bmpFS);
  bmpRead32(bmpFS);
  bmpRead32(bmpFS);
  uint32_t headerSize = bmpRead32(bmpFS);
  int32_t width = (int32_t)bmpRead32(bmpFS);
  int32_t height = (int32_t)bmpRead32(bmpFS);

  bool ok = false;
  if (bmpRead16(bmpFS) == 1) {
    uint16_t depth = bmpRead16(bmpFS);
    uint32_t compression = bmpRead32(bmpFS);
    if (headerSize >= 40 && depth == 24 && compression == 0 && width > 0 && height != 0) {
      if (height < 0) height = -height;
      if (width <= 512 && height <= 512) {
        bmpW = (int16_t)width;
        bmpH = (int16_t)height;
        ok = true;
      }
    }
  }

  bmpFS.close();
  return ok;
}

bool drawBmp24ScaledFromSD(const char *filename, int16_t x, int16_t y, int16_t drawW, int16_t drawH) {
  if (!filename || drawW <= 0 || drawH <= 0) return false;

  File bmpFS = storageOpen(filename, FILE_READ);
  if (!bmpFS) return false;

  if (bmpRead16(bmpFS) != 0x4D42) {
    bmpFS.close();
    return false;
  }

  bmpRead32(bmpFS);
  bmpRead32(bmpFS);
  uint32_t imageOffset = bmpRead32(bmpFS);
  uint32_t headerSize = bmpRead32(bmpFS);
  int32_t bmpWidth = (int32_t)bmpRead32(bmpFS);
  int32_t bmpHeight = (int32_t)bmpRead32(bmpFS);

  if (bmpRead16(bmpFS) != 1) {
    bmpFS.close();
    return false;
  }

  uint16_t depth = bmpRead16(bmpFS);
  uint32_t compression = bmpRead32(bmpFS);

  if (headerSize < 40 || depth != 24 || compression != 0) {
    bmpFS.close();
    return false;
  }

  bool flip = true;
  if (bmpHeight < 0) {
    bmpHeight = -bmpHeight;
    flip = false;
  }

  if (bmpWidth <= 0 || bmpHeight <= 0 || bmpWidth > 512 || bmpHeight > 512) {
    bmpFS.close();
    return false;
  }

  uint32_t rowSize = (bmpWidth * 3 + 3) & ~3;
  uint8_t *rowBuffer = (uint8_t*)malloc(rowSize);
  if (!rowBuffer) {
    bmpFS.close();
    return false;
  }

  int32_t lastSourceRow = -1;
  for (int dy = 0; dy < drawH; dy++) {
    int32_t sourceRow = ((int32_t)dy * bmpHeight) / drawH;
    uint32_t pos = imageOffset + (flip ? (bmpHeight - 1 - sourceRow) : sourceRow) * rowSize;
    if (sourceRow != lastSourceRow) {
      bmpFS.seek(pos);
      if (bmpFS.read(rowBuffer, rowSize) != rowSize) {
        free(rowBuffer);
        bmpFS.close();
        return false;
      }
      lastSourceRow = sourceRow;
    }

    for (int dx = 0; dx < drawW; dx++) {
      int32_t sourceCol = ((int32_t)dx * bmpWidth) / drawW;
      uint32_t idx = (uint32_t)sourceCol * 3U;
      uint8_t b = rowBuffer[idx];
      uint8_t g = rowBuffer[idx + 1];
      uint8_t r = rowBuffer[idx + 2];

#if DISPLAY_BACKEND == DISPLAY_BACKEND_2432S028R
      tft.drawPixel(x + dx, y + dy, rgb888To565(r, g, b));
#elif DISPLAY_BACKEND_IS_GFX_COMPAT
      tft.drawPixel(x + 8 + dx, y + 8 + dy, rgb888To565(r, g, b));
#else

#endif
    }
  }

  free(rowBuffer);
  bmpFS.close();
  return true;
}

bool drawBmp24FromSD(const char *filename, int16_t x, int16_t y, int16_t maxW, int16_t maxH) {
  File bmpFS = storageOpen(filename, FILE_READ);
  if (!bmpFS) return false;

  if (bmpRead16(bmpFS) != 0x4D42) {
    bmpFS.close();
    return false;
  }

  bmpRead32(bmpFS);
  bmpRead32(bmpFS);
  uint32_t imageOffset = bmpRead32(bmpFS);
  uint32_t headerSize = bmpRead32(bmpFS);
  int32_t bmpWidth = (int32_t)bmpRead32(bmpFS);
  int32_t bmpHeight = (int32_t)bmpRead32(bmpFS);

  if (bmpRead16(bmpFS) != 1) {
    bmpFS.close();
    return false;
  }

  uint16_t depth = bmpRead16(bmpFS);
  uint32_t compression = bmpRead32(bmpFS);

  if (headerSize < 40 || depth != 24 || compression != 0) {
    bmpFS.close();
    return false;
  }

  bool flip = true;
  if (bmpHeight < 0) {
    bmpHeight = -bmpHeight;
    flip = false;
  }

  if (bmpWidth <= 0 || bmpHeight <= 0) {
    bmpFS.close();
    return false;
  }

  if (bmpWidth > maxW || bmpHeight > maxH) {
    bmpFS.close();
    return false;
  }

  uint32_t rowSize = (bmpWidth * 3 + 3) & ~3;
  uint8_t sdbuffer[3 * 20];
  uint8_t buffidx = sizeof(sdbuffer);

  for (int row = 0; row < bmpHeight; row++) {
    uint32_t pos = imageOffset + (flip ? (bmpHeight - 1 - row) : row) * rowSize;
    bmpFS.seek(pos);

    buffidx = sizeof(sdbuffer);

    for (int col = 0; col < bmpWidth; col++) {
      if (buffidx >= sizeof(sdbuffer)) {
        bmpFS.read(sdbuffer, sizeof(sdbuffer));
        buffidx = 0;
      }

      uint8_t b = sdbuffer[buffidx++];
      uint8_t g = sdbuffer[buffidx++];
      uint8_t r = sdbuffer[buffidx++];

#if DISPLAY_BACKEND == DISPLAY_BACKEND_2432S028R
      tft.drawPixel(x + col, y + row, rgb888To565(r, g, b));
#elif DISPLAY_BACKEND_IS_GFX_COMPAT
      tft.drawPixel(x + 8 + col, y + 8 + row, rgb888To565(r, g, b));
#else

#endif
    }
  }

  bmpFS.close();
  return true;
}

void *pngOpen(const char *filename, int32_t *size) {
  pngFile = storageOpen(filename, FILE_READ);
  if (!pngFile) {
    *size = 0;
    return nullptr;
  }

  *size = pngFile.size();
  return &pngFile;
}

void pngClose(void *handle) {
  (void)handle;
  if (pngFile) pngFile.close();
}

int32_t pngRead(PNGFILE *page, uint8_t *buffer, int32_t length) {
  (void)page;
  if (!pngFile) return 0;
  return pngFile.read(buffer, length);
}

int32_t pngSeek(PNGFILE *page, int32_t position) {
  (void)page;
  if (!pngFile) return 0;
  return pngFile.seek(position) ? position : 0;
}

int pngDraw(PNGDRAW *pDraw) {
  if (!pngLineBuffer || !pngDecodeOk) return 0;
  if (pDraw->iWidth <= 0 || pDraw->iWidth > pngMaxW || (pDraw->y + 1) > pngMaxH) {
    pngDecodeOk = false;
    return 0;
  }

  if (pngHasAlpha && pngPixelType == PNG_PIXEL_TRUECOLOR_ALPHA && pDraw->pPixels) {
    const uint8_t* s = (const uint8_t*)pDraw->pPixels;
    for (int x = 0; x < pDraw->iWidth; ++x) {
      uint8_t fr = s[0];
      uint8_t fg = s[1];
      uint8_t fb = s[2];
      uint8_t fa = s[3];
      s += 4;

      if (fa == 0) {
        pngLineBuffer[x] = pngBlendBg565Buffer;
      } else if (fa == 255) {
        pngLineBuffer[x] = pngBufferColor565(rgb888To565(fr, fg, fb));
      } else {
        uint16_t inv = 255 - fa;
        uint8_t r = (uint8_t)((fr * fa + pngBlendBgR * inv + 127) / 255);
        uint8_t g = (uint8_t)((fg * fa + pngBlendBgG * inv + 127) / 255);
        uint8_t b = (uint8_t)((fb * fa + pngBlendBgB * inv + 127) / 255);
        pngLineBuffer[x] = pngBufferColor565(rgb888To565(r, g, b));
      }
    }
  } else {
    pngDecoder.getLineAsRGB565(pDraw, pngLineBuffer, PNG_RGB565_BIG_ENDIAN, 0xffffffff);

#if DISPLAY_BACKEND == DISPLAY_BACKEND_2432S028R
    if (pngHasAlpha) {
      size_t neededMaskBytes = ((size_t)pDraw->iWidth + 7U) / 8U;
      if (pngMaskBufferBytes < neededMaskBytes) {
        uint8_t* newMask = (uint8_t*)realloc(pngMaskBuffer, neededMaskBytes);
        if (!newMask) {
          pngDecodeOk = false;
          return 0;
        }
        pngMaskBuffer = newMask;
        pngMaskBufferBytes = neededMaskBytes;
      }

      if (pngMaskBuffer && pngDecoder.getAlphaMask(pDraw, pngMaskBuffer, 255)) {
        for (int x = 0; x < pDraw->iWidth; ++x) {
          uint8_t maskByte = pngMaskBuffer[(size_t)x >> 3];
          uint8_t maskBit = 0x80 >> (x & 7);
          if ((maskByte & maskBit) == 0) {
            pngLineBuffer[x] = pngBlendBg565Buffer;
          }
        }
      } else {
        for (int x = 0; x < pDraw->iWidth; ++x) {
          pngLineBuffer[x] = pngBlendBg565Buffer;
        }
      }
    }
#endif
  }

#if DISPLAY_BACKEND == DISPLAY_BACKEND_2432S028R
  tft.pushImage(pngDrawX, pngDrawY + pDraw->y, pDraw->iWidth, 1, pngLineBuffer);
#elif DISPLAY_BACKEND_IS_GFX_COMPAT
  tft.pushImage(pngDrawX, pngDrawY + pDraw->y, pDraw->iWidth, 1, pngLineBuffer);
#endif
  return 1;
}

bool drawPngFromSD(const char *filename, int16_t x, int16_t y, int16_t maxW, int16_t maxH, uint16_t bg565) {
  if (!filename || maxW <= 0 || maxH <= 0) return false;

  pngDrawX = x;
  pngDrawY = y;
  pngMaxW = maxW;
  pngMaxH = maxH;
  pngDecodeOk = true;
  pngBlendBg565 = bg565;
  pngBlendBg565Buffer = pngBufferColor565(bg565);
  rgb565To888Components(bg565, pngBlendBgR, pngBlendBgG, pngBlendBgB);
  pngPixelType = 0;
  pngHasAlpha = false;

  int32_t rc = pngDecoder.open(filename, pngOpen, pngClose, pngRead, pngSeek, pngDraw);
  if (rc != PNG_SUCCESS) {
    pngClose(nullptr);
    return false;
  }

  pngPixelType = pngDecoder.getPixelType();
  pngHasAlpha = pngDecoder.hasAlpha();

  int32_t pngWidth = pngDecoder.getWidth();
  int32_t pngHeight = pngDecoder.getHeight();
  if (pngWidth <= 0 || pngHeight <= 0 || pngWidth > maxW || pngHeight > maxH) {
    pngDecoder.close();
    pngClose(nullptr);
    return false;
  }

  size_t neededPixels = (size_t)pngWidth;
  if (pngLineBufferPixels < neededPixels) {
    uint16_t* newBuffer = (uint16_t*)realloc(pngLineBuffer, neededPixels * sizeof(uint16_t));
    if (!newBuffer) {
      pngDecoder.close();
      pngClose(nullptr);
      return false;
    }
    pngLineBuffer = newBuffer;
    pngLineBufferPixels = neededPixels;
  }

#if DISPLAY_BACKEND == DISPLAY_BACKEND_2432S028R
  tft.startWrite();
#endif
  rc = pngDecoder.decode(nullptr, 0);
#if DISPLAY_BACKEND == DISPLAY_BACKEND_2432S028R
  tft.endWrite();
#endif

  pngDecoder.close();
  pngClose(nullptr);
  return pngDecodeOk && (rc == PNG_SUCCESS);
}

void drawFlagOrPlaceholder(int x, int y, int w, int h, const String& code) {

  fillPanel(x, y, w, h, theme.panel2, theme.border);

  String cc = trimSafe(code);
  cc.toLowerCase();
  const int pad = max(4, min(w, h) / 10);
  if (cc.length() && drawFlagForCountryCode(x + pad, y + pad, w - pad * 2, h - pad * 2, cc, theme.panel2)) {
    return;
  }

  tft.setTextDatum(MC_DATUM);
  tft.setTextColor(theme.accent, theme.panel2);
  tft.setTextFont(2);
  tft.drawString(code.length() ? code : "--", x + w / 2, y + h / 2);
}

void drawBrightnessSlider() {
  int rowX = UX(14);
  int rowY = UY(186);
  int rowW = UW(290);
  int rowH = UH(22);

  fillSoftPanel(rowX, rowY, UW(76), rowH, theme.panel2, theme.border, 5);
  fillSoftPanel(rowX + UW(80), rowY, rowW - UW(80), rowH, theme.panel2, theme.border, 5);

  tft.setTextDatum(ML_DATUM);
  tft.setTextFont(2);
  tft.setTextColor(theme.warn, theme.panel2);
  tft.drawString("BRIGHT", rowX + UW(8), rowY + rowH / 2);

  tft.fillRoundRect(BRIGHT_SLIDER_X, BRIGHT_SLIDER_Y, BRIGHT_SLIDER_W, BRIGHT_SLIDER_H, UR(4), theme.panel);
  tft.drawRoundRect(BRIGHT_SLIDER_X, BRIGHT_SLIDER_Y, BRIGHT_SLIDER_W, BRIGHT_SLIDER_H, UR(4), theme.border);

  int knobX = map(cfg.brightness, 0, 255,
                  BRIGHT_SLIDER_X + max(1, UW(4)),
                  BRIGHT_SLIDER_X + BRIGHT_SLIDER_W - max(1, UW(5)));
  int fillW = knobX - BRIGHT_SLIDER_X;
  if (fillW > 0) tft.fillRoundRect(BRIGHT_SLIDER_X, BRIGHT_SLIDER_Y, fillW, BRIGHT_SLIDER_H, UR(4), theme.accent);
  tft.fillCircle(knobX, BRIGHT_SLIDER_Y + BRIGHT_SLIDER_H / 2, max(2, UR(5)), theme.warn);

  tft.setTextDatum(MR_DATUM);
  tft.setTextFont(smallFont);
  tft.setTextColor(theme.text, theme.panel2);
  tft.drawString(String(cfg.brightness), rowX + rowW - UW(8), rowY + rowH / 2);
}

void drawLivePage() {
  if (isFrnBackend()) {
    drawFrnLivePage();
    return;
  }
  if (isSvxlinkBackend()) {
    drawSvxlinkLivePage();
    return;
  }
  if (isAprsBackend()) {
    drawAprsLivePage();
    return;
  }
  if (isWeatherBackend()) {
    drawWeatherLivePage();
    return;
  }
  if (isHamqslBackend()) {
    drawHamqslLivePage();
    return;
  }
  if (isScreenMirrorBackend()) {
    drawScreenMirrorPage();
    return;
  }
  if (isAdsbBackend()) {
    drawAdsbLivePage();
    return;
  }

  drawTopTabs();

  HeardRecord rec;
  bool active = isLiveActive();
  if (active) rec = liveRecord;

  String activeMode = active ? normalizeModeName(rec.mode) : "";
  bool dmrActive = active && activeMode == "DMR";
  bool dstarActive = active && (activeMode == "DSTAR" || activeMode == "D-STAR");
  bool ysfActive = active && (activeMode == "YSF" || activeMode == "FUSION");
  bool p25Active = active && activeMode == "P25";
  bool nxdnActive = active && activeMode == "NXDN";
  bool pocsagActive = active && activeMode == "POCSAG";
  const bool dvswitchPage = isCurrentWatchDvswitch();

  drawModeButton(UX(10), UY(38), UW(70), UH(20), "DMR", modeDMR, dmrActive);
  drawModeButton(UX(86), UY(38), UW(70), UH(20), "DSTAR", modeDSTAR, dstarActive);
  drawModeButton(UX(10), UY(62), UW(70), UH(20), "YSF", modeYSF, ysfActive);
  drawModeButton(UX(86), UY(62), UW(70), UH(20), "P25", modeP25, p25Active);
  drawModeButton(UX(10), UY(86), UW(70), UH(20), "NXDN", modeNXDN, nxdnActive);
  if (!dvswitchPage) {
    drawModeButton(UX(86), UY(86), UW(70), UH(20), "POCSAG", modePOCSAG, pocsagActive);
  }

  drawSignalMeter(UX(170), UY(44), UW(140), UH(54), active, active ? &rec : nullptr);

  String operatorName = active ? radioIdDisplayNameForRecord(rec, true) : "";
  String operatorLine = active ? formatCallsignName(rec.callsign, operatorName, 0, 0) : "-";
  String statusLine = liveStatusText(active, rec);
  String ts1Line = active ? resolveTargetDisplay(rec) : "-";
  String rxFreq = hotspotRxFreq.length() ? hotspotRxFreq : currentRxFreq;
  String txFreq = hotspotTxFreq.length() ? hotspotTxFreq : currentTxFreq;
  if (!rxFreq.length()) rxFreq = (normalizedBackend() == "wpsd") ? "Auto" : "438.8000";
  if (!txFreq.length()) txFreq = (normalizedBackend() == "wpsd") ? "Auto" : "430.8000";

  if (shouldShowDmrTimeslotLivePanel(active, rec)) {
    drawDmrTimeslotLivePanel(UX(10), UY(112), UW(300), UH(68));
  } else {
    drawLiveInfoPanel(UX(10), UY(112), UW(300), UH(68), operatorLine, statusLine, ts1Line, active);
  }

  drawFrequencyBox(UX(10), UY(190), UW(104), "TX", txFreq);
  drawQuickActionLauncherBox(UX(120), UY(190), UW(80));
  drawFrequencyBox(UX(206), UY(190), UW(104), "RX", rxFreq);

  drawFooter();
}

void drawLastPage() {
  if (isFrnBackend()) {
    drawFrnClientsPage();
    return;
  }
  if (isWeatherBackend()) {
    drawWeatherForecastPage();
    return;
  }
  if (isHamqslBackend()) {
    drawHamqslLivePage();
    return;
  }
  if (isScreenMirrorBackend()) {
    drawScreenMirrorPage();
    return;
  }
  if (isSvxlinkBackend()) {
    drawSvxlinkHeardPage();
    return;
  }
  if (isAprsBackend()) {
    drawAprsHeardPage();
    return;
  }
  if (isAdsbBackend()) {
    drawAdsbHeardPage();
    return;
  }

  drawTopTabs();
  normalizeLastHeardBrowseState();

  fillSoftPanel(UX(6), UY(36), UW(308), UH(184), theme.panel, theme.border, 12);

  tft.setTextDatum(TL_DATUM);
  tft.setTextFont(2);
  tft.setTextColor(theme.accent, theme.panel);
  tft.drawString("LAST HEARD", UX(16), UY(46));

  tft.setTextColor(theme.subtext, theme.panel);
  tft.setTextFont(watchUiHintFont());
  tft.drawString("Tap rows / Filter, sort and browse pages", UX(16), UY(64));

  int visibleIndices[MAX_HEARD];
  int visibleCount = buildLastHeardVisibleIndices(visibleIndices, MAX_HEARD);
  int pageCount = visibleCount > 0 ? ((visibleCount + LAST_HEARD_ROWS_PER_PAGE - 1) / LAST_HEARD_ROWS_PER_PAGE) : 0;
  int pageStart = lastHeardPageIndex * LAST_HEARD_ROWS_PER_PAGE;
  int rows = max(0, min((int)LAST_HEARD_ROWS_PER_PAGE, visibleCount - pageStart));

  const int navY = UY(76);
  fillSoftPanel(UX(14), navY, UW(24), UH(20), theme.panel2, theme.border, 6);
  fillSoftPanel(UX(44), navY, UW(68), UH(20), theme.panel2, theme.border, 6);
  fillSoftPanel(UX(118), navY, UW(96), UH(20), theme.panel2, theme.border, 6);
  fillSoftPanel(UX(220), navY, UW(56), UH(20), theme.panel2, theme.border, 6);
  fillSoftPanel(UX(282), navY, UW(24), UH(20), theme.panel2, theme.border, 6);

  tft.setTextDatum(MC_DATUM);
  tft.setTextFont(2);
  tft.setTextColor(lastHeardPageIndex > 0 ? theme.text : theme.subtext, theme.panel2);
  tft.drawString("<", UX(26), navY + UH(10));
  tft.setTextColor(theme.warn, theme.panel2);
  tft.drawString(getLastHeardFilterLabel(), UX(78), navY + UH(10));
  tft.setTextColor(theme.text, theme.panel2);
  tft.drawString(getLastHeardSortLabel(), UX(166), navY + UH(10));
  tft.setTextColor(theme.subtext, theme.panel2);
  String pageText = visibleCount > 0 ? (String(lastHeardPageIndex + 1) + "/" + String(max(1, pageCount))) : String("--");
  tft.drawString(pageText, UX(248), navY + UH(10));
  tft.setTextColor((lastHeardPageIndex + 1) < pageCount ? theme.text : theme.subtext, theme.panel2);
  tft.drawString(">", UX(294), navY + UH(10));

  int y = UY(104);
  tft.setTextDatum(TL_DATUM);

  for (int row = 0; row < rows; row++) {
    HeardRecord& r = heardList[visibleIndices[pageStart + row]];
    uint16_t lineBg = (row % 2 == 0) ? theme.panel2 : mix565(theme.panel2, theme.bg, 0.18f);
    fillSoftPanel(UX(14), y, UW(292), UH(24), lineBg, theme.border, 6);

    tft.setTextFont(2);
    tft.setTextColor(theme.accent, lineBg);
    tft.drawString(clipWithTilde(normalizeHamCallsign(r.callsign), 9), UX(20), y + UY(5));

    tft.setTextColor(theme.warn, lineBg);
    tft.drawString(clipWithTilde(normalizeModeName(r.mode), 6), UX(92), y + UY(5));

    tft.setTextColor(theme.text, lineBg);
    tft.drawString(clipWithTilde(resolveTargetDisplay(r), 13), UX(136), y + UY(5));

    tft.setTextColor(theme.subtext, lineBg);
    String timeText = r.timeUtc.length() > 11 ? r.timeUtc.substring(11) : r.timeUtc;
    tft.drawString(clipWithTilde(timeText, 6), UX(250), y + UY(5));

    y += UH(28);
  }

  if (visibleCount == 0) {
    tft.setTextColor(theme.subtext, theme.panel);
    tft.setTextFont(2);
    tft.drawString(heardCount == 0 ? "No traffic received yet" : "No rows match this filter", UX(18), UY(118));
  }

  drawFooter();
}

void drawSetupPage() {
  drawTopTabs();

  fillSoftPanel(UX(6), UY(36), UW(308), UH(184), theme.panel, theme.border, 12);

  tft.setTextDatum(TL_DATUM);
  tft.setTextFont(2);
  tft.setTextColor(theme.accent, theme.panel);
  tft.drawString("CONFIG / STATUS", UX(14), UY(46));

  drawInfoRow(UX(14), UY(66), UW(290), "Wi-Fi", wifiOk ? "Connected" : "Disconnected", theme.panel2, theme.panel2,
              theme.warn, wifiOk ? theme.good : theme.bad);
  drawInfoRow(UX(14), UY(90), UW(290), "SSID", cfg.wifiSsid, theme.panel2, theme.panel2, theme.warn, theme.text);
  drawInfoRow(UX(14), UY(114), UW(290), "HOST", WiFi.localIP().toString(), theme.panel2, theme.panel2, theme.warn, theme.text);
  drawInfoRow(UX(14), UY(138), UW(290), "CALLSIGN", getDeviceCallsign(), theme.panel2, theme.panel2, theme.warn, theme.good);
  drawInfoRow(UX(14), UY(162), UW(138), "REFRESH", String(cfg.refreshMs) + " ms", theme.panel2, theme.panel2, theme.warn, theme.text);
  drawInfoRow(UX(166), UY(162), UW(138), "FLIP", cfg.flipScreen ? "On" : "Off", theme.panel2, theme.panel2, theme.warn, cfg.flipScreen ? theme.good : theme.subtext);
  drawInfoRow(UX(14), UY(186), UW(138), "SAVER", cfg.screensaverEnabled ? (String(cfg.screensaverTimeoutMs / 1000) + " s") : "Off", theme.panel2, theme.panel2, theme.warn, cfg.screensaverEnabled ? theme.good : theme.subtext);

  drawBrightnessSlider();
  drawFooter();
}

void drawApModePage() {
  drawTopTabs();

  fillSoftPanel(UX(6), UY(36), UW(308), UH(184), theme.panel, theme.border, 12);

  tft.setTextDatum(TL_DATUM);
  tft.setTextFont(2);
  tft.setTextColor(theme.accent, theme.panel);
  tft.drawString("ACCESS POINT MODE", UX(14), UY(46));

  String modeText = apModeActive ? "Active" : "Inactive";
  String ipText = apModeActive ? WiFi.softAPIP().toString() : "-";
  String stateText = setupRequired ? "Setup required before normal run" : "Optional AP status";
  String ssidText = apSsid.length() ? apSsid : "-";
  String passText = apModeActive ? apPass : "-";

  drawInfoRow(UX(14), UY(66), UW(290), "AP MODE", modeText, theme.panel2, theme.panel2,
              theme.warn, apModeActive ? theme.good : theme.subtext);
  drawInfoRow(UX(14), UY(90), UW(290), "SSID", ssidText, theme.panel2, theme.panel2, theme.warn, theme.text);
  drawInfoRow(UX(14), UY(114), UW(290), "PASSWORD", passText, theme.panel2, theme.panel2, theme.warn, theme.text);
  drawInfoRow(UX(14), UY(138), UW(290), "OPEN", ipText, theme.panel2, theme.panel2, theme.warn, theme.good);
  drawInfoRow(UX(14), UY(162), UW(290), "STORAGE", activeStorageLabel, theme.panel2, theme.panel2, theme.warn, theme.text);

  fillSoftPanel(UX(14), UY(188), UW(290), UH(22), theme.panel2, theme.border, 6);
  tft.setTextDatum(TL_DATUM);
  tft.setTextFont(smallFont);
  tft.setTextColor(theme.subtext, theme.panel2);
  tft.drawString(stateText, UX(20), UY(195));

  drawFooter();
}

#if DISPLAY_BACKEND_IS_DESKTOP
void drawDesktopBootReadyPage() {
  tft.fillScreen(TFT_BLACK);
  tft.setTextDatum(TL_DATUM);

  tft.fillRect(0, 0, SCREEN_W, SCREEN_H, rgb888To565(8, 12, 22));
  tft.drawRect(18, 18, SCREEN_W - 36, SCREEN_H - 36, rgb888To565(70, 92, 120));
  tft.fillRect(32, 32, SCREEN_W - 64, 96, rgb888To565(18, 28, 45));

  tft.setTextFont(2);
  tft.setTextColor(rgb888To565(70, 200, 255), rgb888To565(18, 28, 45));
  tft.drawString("MMDVM-Display - DESKTOP", 52, 56);

  tft.setTextFont(smallFont);
  tft.setTextColor(TFT_WHITE, rgb888To565(18, 28, 45));
  tft.drawString("SDL2 backend is running", 52, 92);

  tft.setTextColor(rgb888To565(220, 230, 245), rgb888To565(8, 12, 22));
  tft.drawString("Runtime size: 800 x 480", 52, 160);
  tft.drawString(setupRequired ? "Mode: desktop setup simulation" : "Mode: desktop normal simulation", 52, 186);
  tft.drawString(String("AP/Web stub: http://") + WiFi.softAPIP().toString() + "/", 52, 212);
  tft.drawString(String("Storage: ") + activeStorageLabel, 52, 238);

  tft.setTextColor(rgb888To565(255, 190, 70), rgb888To565(8, 12, 22));
  tft.drawString("Desktop safe loop is active.", 52, 292);
  tft.drawString("No real HTTP listener is started in this desktop stub.", 52, 318);

  tft.setTextColor(rgb888To565(160, 175, 195), rgb888To565(8, 12, 22));
  tft.drawString("Close the SDL window to exit.", 52, 390);
  tft.drawString("If text is readable, the built-in bitmap font works.", 52, 416);

  tft.flush();
}
#endif

void drawInfoPage() {
  drawTopTabs();

  const int cardX = UX(6);
  const int cardY = UY(36);
  const int cardW = SCREEN_W - UW(12);
  const int cardH = UH(184);

  fillSoftPanel(cardX, cardY, cardW, cardH, theme.panel2, theme.border, 12);
  fillSoftPanel(cardX + UW(8), cardY + UH(8), cardW - UW(16), UH(42), theme.panel, theme.border, 10);

  tft.setTextDatum(TL_DATUM);
  tft.setTextFont(2);
  tft.setTextColor(theme.accent, theme.panel);
  tft.drawString("SESSION STATISTICS", cardX + UW(18), cardY + UH(14));
  tft.setTextColor(theme.subtext, theme.panel);
  tft.setTextFont(watchUiHintFont());
  tft.drawString(getDateText() + "  " + getDetailedClockText(), cardX + UW(18), cardY + UH(32));

  drawInfoRow(cardX + UW(14), cardY + UH(58), cardW - UW(28), "DEVICE", getDeviceCallsign(), theme.panel, theme.panel2, theme.warn, theme.good);
  drawInfoRow(cardX + UW(14), cardY + UH(80), cardW - UW(28), "UPTIME", formatUptimeBrief(), theme.panel, theme.panel2, theme.warn, theme.text);
  drawInfoRow(cardX + UW(14), cardY + UH(102), cardW - UW(28), "TRAFFIC", String(sessionInfo.totalQsos) + " hits", theme.panel, theme.panel2, theme.warn, theme.text);
  String rssiSummary = sessionInfo.hasRssi ? (String(sessionInfo.bestRssi) + "/" + String(sessionInfo.worstRssi) + " dBm") : "-";
  drawInfoRow(cardX + UW(14), cardY + UH(124), cardW - UW(28), "RSSI B/W", rssiSummary, theme.panel, theme.panel2, theme.warn, theme.text);

  int miniY = cardY + UH(150);
  int miniW = UW(66);
  const char* labels[4] = {"DMR", "DSTAR", "YSF", "OTHERS"};
  uint32_t values[4] = {sessionInfo.modeDMR, sessionInfo.modeDSTAR, sessionInfo.modeYSF,
                        sessionInfo.modeP25 + sessionInfo.modeNXDN + sessionInfo.modePOCSAG};

  const uint8_t miniLabelFont = watchUiHintFont();
  const int miniLabelY = displayUsesLargeWatchUiFonts() ? UH(4) : UH(5);
  const int miniValueY = displayUsesLargeWatchUiFonts() ? UH(16) : UH(15);

  for (int i = 0; i < 4; ++i) {
    int x = cardX + UW(14) + i * UW(70);
    fillSoftPanel(x, miniY, miniW, UH(28), theme.panel, theme.border, 8);
    tft.setTextFont(miniLabelFont);
    tft.setTextColor(theme.warn, theme.panel);
    tft.drawString(labels[i], x + UW(6), miniY + miniLabelY);
    tft.setTextFont(2);
    tft.setTextColor(theme.text, theme.panel);
    tft.drawString(String(values[i]), x + UW(6), miniY + miniValueY);
  }

  drawFooter();
}

String heardRecordPopupTitle(const HeardRecord& r) {
  String call = normalizeHamCallsign(r.callsign);
  if (!call.length()) call = trimSafe(r.callsign);
  if (!call.length()) call = "Unknown station";
  String mode = normalizeModeName(r.mode);
  if (mode.length()) return call + " / " + mode;
  return call;
}

String heardRecordPopupBody(const HeardRecord& r) {
  String body;
  auto addLine = [&](const String& label, const String& value) {
    String v = trimSafe(value);
    if (!v.length()) return;
    body += label + ": " + v + "\n";
  };

  String call = normalizeHamCallsign(r.callsign);
  if (!call.length()) call = trimSafe(r.callsign);
  addLine("Callsign", call.length() ? call : String("-"));

  String heardName = radioIdDisplayNameForRecord(r, true);
  addLine("Name", heardName.length() ? heardName : String("-"));

  String detailMode = normalizeModeName(r.mode);
  String detailTs = dmrTimeslotLabel(r);
  if (detailTs.length()) detailMode += String(" ") + detailTs;
  addLine("Mode", detailMode.length() ? detailMode : r.mode);
  addLine("Target", resolveTargetDisplay(r));
  addLine("Grid", r.grid.length() ? r.grid : String("-"));

  String countryText = radioIdDisplayCountryForRecord(r, true);
  if (!countryText.length()) countryText = countryCodeFromCallsign(r.callsign);
  addLine("Country", countryText);

  String timeLabel = cfg.apiUtcToLocalTime ? "Local" : "UTC";
  addLine(timeLabel, r.timeUtc.length() ? r.timeUtc : String("-"));
  addLine("Duration", r.duration);
  addLine("RSSI", compactRssiValue(r.rssi));
  addLine("BER", prettyMetricValue(r.ber, "%", false));
  addLine("Loss", prettyMetricValue(r.loss, "%", false));
  addLine("RX Freq", r.rxFreq);
  addLine("TX Freq", r.txFreq);
  addLine("Source", r.src.length() ? r.src : (isDvswitchBackend() ? String("DVSwitch") : (isSvxlinkBackend() ? String("SVXLink") : String("MMDVM"))));

  body.trim();
  return body.length() ? body : String("No extra details available.");
}

void drawStructuredInfoPopupWithScroll(const String& header, const String& title, const String& body,
                                       uint16_t border, int& scrollLines, int& maxScrollLines, int& pageStepLines) {
  const int popupW = min(UW(300), SCREEN_W - UW(16));
  const int popupH = min(UH(198), SCREEN_H - UH(16));
  const int popupX = (SCREEN_W - popupW) / 2;
  const int popupY = (SCREEN_H - popupH) / 2;

  fillPanel(popupX, popupY, popupW, popupH, theme.panel2, border);

  tft.setTextDatum(TL_DATUM);
  tft.setTextFont(popupTextFont());
  tft.setTextColor(border, theme.panel2);
  tft.drawString(fitTextInCurrentFont(header, popupW - UW(20)), popupX + UW(10), popupY + UH(8));

  tft.setTextFont(popupTextFont());
  tft.setTextColor(theme.text, theme.panel2);
  const int titleX = popupX + UW(10);
  const int titleY = popupY + UH(32);
  const int titleW = popupW - UW(20);
  const int titleLineH = max(UH(12), alertPopupLineHeightForFont(popupTextFont()));
  const int titleLines = max(1, min(2, (UH(34) / titleLineH) + 1));
  drawWrappedTextWindowCurrentFont(title.length() ? title : String("Details"), titleX, titleY, titleW, 0, titleLines, titleLineH);

  int boxX, boxY, boxW, boxH;
  alertPopupContentBoxRect(boxX, boxY, boxW, boxH);
  fillSoftPanel(boxX, boxY, boxW, boxH, theme.panel, mix565(theme.border, border, 0.28f), 8);

  const int lineH = max(UH(12), alertPopupRichLineHeight());
  const int textX = boxX + UW(8);
  const int textY = boxY + UH(7);
  const int textW = max(UW(40), boxW - UW(16));
  const int visibleLines = max(1, (boxH - UH(22)) / lineH);
  pageStepLines = visibleLines;
  int totalLines = countAlertPopupRichLines(body, textW);
  maxScrollLines = max(0, totalLines - visibleLines);
  scrollLines = constrain(scrollLines, 0, maxScrollLines);

  drawAlertPopupRichTextWindow(body, textX, textY, textW, scrollLines, visibleLines, lineH, theme.text, theme.subtext, theme.panel);

  if (maxScrollLines > 0) {
    tft.setTextDatum(TL_DATUM);
    tft.setTextFont(popupTextFont());
    tft.setTextColor(border, theme.panel);
    const int pageNo = (scrollLines / max(1, visibleLines)) + 1;
    const int pageCount = max(1, (totalLines + visibleLines - 1) / max(1, visibleLines));
    String posText = String(pageNo) + "/" + String(pageCount);
    tft.drawString(fitTextInCurrentFont(posText, UW(58)), boxX + UW(8), boxY + boxH - UH(14));
  }

  int px, py, pw, ph;
  int cx, cy, cw, ch;
  int nx, ny, nw, nh;
  alertPopupPrevButtonRect(px, py, pw, ph);
  alertPopupCloseButtonRect(cx, cy, cw, ch);
  alertPopupNextButtonRect(nx, ny, nw, nh);

  const bool canPrev = scrollLines > 0;
  const bool canNext = scrollLines < maxScrollLines;
  const uint16_t disabledFill = mix565(theme.panel, theme.subtext, 0.08f);
  const uint16_t activeFill = mix565(theme.panel2, border, 0.16f);

  fillSoftPanel(px, py, pw, ph, canPrev ? activeFill : disabledFill, border, 7);
  fillSoftPanel(cx, cy, cw, ch, theme.panel, border, 7);
  fillSoftPanel(nx, ny, nw, nh, canNext ? activeFill : disabledFill, border, 7);

  tft.setTextFont(popupTextFont());
  tft.setTextDatum(MC_DATUM);
  tft.setTextColor(canPrev ? theme.text : theme.subtext, canPrev ? activeFill : disabledFill);
  tft.drawString("PREV", px + pw / 2, py + ph / 2);
  tft.setTextColor(theme.text, theme.panel);
  tft.drawString("CLOSE", cx + cw / 2, cy + ch / 2);
  tft.setTextColor(canNext ? theme.text : theme.subtext, canNext ? activeFill : disabledFill);
  tft.drawString("NEXT", nx + nw / 2, ny + nh / 2);
  tft.setTextDatum(TL_DATUM);
}

void changeDetailInfoPopupScroll(int deltaLines) {
  detailInfoPopupScrollLines = constrain(detailInfoPopupScrollLines + deltaLines, 0, max(0, detailInfoPopupMaxScrollLines));
  requestRedraw();
}

void drawDetailPopup(const HeardRecord& r) {
  const int popupX = UX(12);
  const int popupY = UY(32);
  const int popupW = SCREEN_W - UX(24);
  const int popupH = SCREEN_H - UY(58);
  const bool svx = isSvxlinkBackend() || normalizeModeName(r.mode) == "SVXLINK";

  fillPanel(popupX, popupY, popupW, popupH, theme.panel2, theme.border);

  tft.setTextDatum(TL_DATUM);
  tft.setTextFont(popupTextFont());
  tft.setTextColor(theme.accent, theme.panel2);
  tft.drawString(svx ? "SVXLINK DETAILS" : "QSO DETAILS", popupX + UW(10), popupY + UH(10));

  String cc = countryCodeFromCallsign(r.callsign);
  const int flagW = min(UW(52), max(UW(36), popupW / 5));
  const int flagH = min(UH(42), max(UH(28), popupH / 4));
  drawFlagOrPlaceholder(popupX + popupW - flagW - UW(10), popupY + UH(10), flagW, flagH, cc);

  const int rowX = popupX + UW(10);
  const int firstY = popupY + UH(38);
  const int rowStep = max(UH(14), alertPopupLineHeightForFont(popupTextFont()));
  const int valueChars = max(10, min(28, (popupW - UW(104)) / max(6, (int)tft.textWidth("W"))));

  String countryText = radioIdDisplayCountryForRecord(r, true);
  if (!countryText.length()) countryText = cc;
  String heardName = radioIdDisplayNameForRecord(r, true);
  String detailMode = normalizeModeName(r.mode);
  String detailTs = dmrTimeslotLabel(r);
  if (detailTs.length()) detailMode += String(" ") + detailTs;
  String quality = "RSSI " + compactRssiValue(r.rssi) + "  BER " + prettyMetricValue(r.ber, "%", false);

  int yy = firstY;
  drawLabelValue(rowX, yy, "User:", normalizeHamCallsign(r.callsign), theme.warn, theme.text, theme.panel2); yy += rowStep;
  drawLabelValue(rowX, yy, "Name:", heardName.length() ? clipWithTilde(heardName, valueChars) : "-", theme.warn, theme.text, theme.panel2); yy += rowStep;
  drawLabelValue(rowX, yy, "Mode:", detailMode.length() ? detailMode : r.mode, theme.warn, theme.text, theme.panel2); yy += rowStep;
  drawLabelValue(rowX, yy, "Dest:", clipWithTilde(resolveTargetDisplay(r), valueChars), theme.warn, theme.text, theme.panel2); yy += rowStep;
  drawLabelValue(rowX, yy, "Grid:", r.grid.length() ? r.grid : "-", theme.warn, theme.good, theme.panel2); yy += rowStep;
  drawLabelValue(rowX, yy, "Cntry:", countryText.length() ? clipWithTilde(countryText, valueChars) : "-", theme.warn, theme.text, theme.panel2); yy += rowStep;
  if (yy + rowStep < popupY + popupH - UH(8)) { drawLabelValue(rowX, yy, "Qual:", clipWithTilde(quality, valueChars), theme.warn, theme.subtext, theme.panel2); yy += rowStep; }
  if (yy + rowStep < popupY + popupH - UH(8)) drawLabelValue(rowX, yy, cfg.apiUtcToLocalTime ? "Local:" : "UTC:", r.timeUtc.length() ? r.timeUtc : "-", theme.warn, theme.subtext, theme.panel2);
}

void drawModeConfirmPopup() {
  int popupX, popupY, popupW, popupH;
  int noX, noY, noW, noH;
  int yesX, yesY, yesW, yesH;
  getModeConfirmPopupLayout(popupX, popupY, popupW, popupH, noX, noY, noW, noH, yesX, yesY, yesW, yesH);

  const uint8_t titleFont = watchUiTitleFont();
  const uint8_t bodyFont = watchUiButtonFont();

  fillSoftPanel(popupX, popupY, popupW, popupH, theme.panel2, theme.accent, 14);

  tft.setTextDatum(MC_DATUM);
  tft.setTextColor(theme.accent, theme.panel2);
  tft.setTextFont(titleFont);
  if (piStarControlUrl.length()) {
#if DISPLAY_BACKEND_IS_DESKTOP
    tft.drawString("Open Pi-Star OS in browser?", popupX + popupW/2, popupY + UH(22));
#else
    tft.drawString("Open in your browser", popupX + popupW/2, popupY + UH(22));
#endif
    tft.setTextColor(theme.text, theme.panel2);
    tft.setTextFont(bodyFont);
    tft.drawString(fitTextInCurrentFont(piStarControlUrl, popupW-UW(12)), popupX + popupW/2, popupY + UH(48));
#if DISPLAY_BACKEND_IS_DESKTOP
    tft.drawString("Cancel", noX + noW/2, noY + noH/2);
    tft.setTextColor(theme.good, theme.panel2);
    tft.drawString("Open", yesX + yesW/2, yesY + yesH/2);
#else
    tft.drawString("Tap to close", popupX + popupW/2, yesY + yesH/2);
#endif
    tft.setTextDatum(TL_DATUM);
    return;
  }
  tft.drawString(fitTextInCurrentFont(modeConfirmMcp ? "MCP: MAY RESTART RADIO" : "MODE CONTROL", popupW - UW(20)), popupX + popupW / 2, popupY + UH(22));

  tft.setTextColor(theme.text, theme.panel2);
  tft.setTextFont(bodyFont);
  String actionText = modeConfirmIsDvswitch ? "Switch DVSwitch to " : (modeConfirmEnableRequested ? "Enable " : "Disable ");
  tft.drawString(fitTextInCurrentFont(actionText + modeConfirmTargetLabel + " ?", popupW - UW(24)), popupX + popupW / 2, popupY + UH(50));

  fillSoftPanel(noX, noY, noW, noH, theme.panel, theme.border, 8);
  fillSoftPanel(yesX, yesY, yesW, yesH, theme.panel, theme.good, 8);

  tft.setTextFont(bodyFont);
  tft.setTextColor(theme.text, theme.panel);
  tft.drawString("NO", noX + noW / 2, noY + noH / 2);
  tft.setTextColor(theme.good, theme.panel);
  tft.drawString("YES", yesX + yesW / 2, yesY + yesH / 2);

  tft.setTextDatum(TL_DATUM);
}

void drawQuickActionsPopup() {
  const bool svx = activeQuickActionIsSvxlink;
  const bool dvs = activeQuickActionIsDvswitch;
  const uint8_t titleFont = watchUiTitleFont(), hintFont = popupTextFont(), buttonFont = popupTextFont();
  const uint8_t limit = quickActionSlotLimit(svx, dvs);
  const int cols = 2;
  const int popupW = UW(250); const int popupH = UH(128);
  const int popupX=(SCREEN_W-popupW)/2, popupY=(SCREEN_H-popupH)/2;
  const int btnW=UW(106), btnH=UH(24), gapX=UW(8), gapY=UH(8);
  const int totalW=cols*btnW+(cols-1)*gapX, startX=popupX+(popupW-totalW)/2, startY=popupY+UH(42);
  fillSoftPanel(popupX,popupY,popupW,popupH,theme.panel2,theme.accent,14); tft.setTextDatum(MC_DATUM);
  tft.setTextColor(theme.accent,theme.panel2); tft.setTextFont(titleFont); tft.drawString(fitTextInCurrentFont(dvs?"DVSWITCH ACTIONS":"QUICK ACTIONS",popupW-UW(20)),popupX+popupW/2,popupY+UH(16));
  tft.setTextFont(hintFont); tft.setTextColor(theme.subtext,theme.panel2); tft.drawString(fitTextInCurrentFont(dvs?"Select a target preset":(svx?"Send DTMF / Preset":"Run a saved remote preset"),popupW-UW(24)),popupX+popupW/2,popupY+UH(30));
  for(uint8_t i=0;i<limit;i++){ int col=i%cols,row=i/cols,bx=startX+col*(btnW+gapX),by=startY+row*(btnH+gapY); bool ready=isQuickActionSlotConfigured(i,svx,dvs); fillSoftPanel(bx,by,btnW,btnH,theme.panel,ready?theme.good:theme.border,8); tft.setTextColor(ready?theme.good:theme.subtext,theme.panel); tft.setTextFont(buttonFont); String label=ready?quickActionSlotLabel(i,svx,dvs):String("Empty"); tft.drawString(fitTextInCurrentFont(label,btnW-UW(10)),bx+btnW/2,by+btnH/2);}
  tft.setTextDatum(TL_DATUM);
}

void drawWatchSourcePopup() {
  const bool dvswitchEnabled = dvswitchFeatureEnabled();
  const bool svxEnabled = svxlinkFeatureEnabled();
  const bool frnEnabled = frnFeatureEnabled();
  const bool aprsEnabled = aprsFeatureEnabled();
  const bool weatherEnabled = weatherFeatureEnabled();
  const bool hamqslEnabled = hamqslFeatureEnabled();
  const bool adsbEnabled = adsbFeatureEnabled();
  const bool screenMirrorEnabled = screenMirrorFeatureEnabled();
  const uint8_t titleFont = watchUiTitleFont();
  const uint8_t hintFont = popupTextFont();
  const uint8_t buttonFont = popupTextFont();
  const int optionCount = 1 + (dvswitchEnabled ? 1 : 0) + (svxEnabled ? 1 : 0) + (frnEnabled ? 1 : 0) + (aprsEnabled ? 1 : 0) + (weatherEnabled ? 1 : 0) + (hamqslEnabled ? 1 : 0) + (adsbEnabled ? 1 : 0) + (screenMirrorEnabled ? 1 : 0);
  const int cols = (optionCount >= 7) ? 3 : ((optionCount >= 4) ? 2 : optionCount);
  const int rows = (optionCount + cols - 1) / cols;
  const int popupW = (optionCount >= 4) ? UW(308) : ((optionCount >= 3) ? UW(304) : UW(248));
  const int popupH = (optionCount >= 4) ? (rows >= 3 ? UH(180) : UH(148)) : UH(112);
  const int popupX = (SCREEN_W - popupW) / 2;
  const int popupY = (SCREEN_H - popupH) / 2;
  const int btnW = (optionCount >= 7) ? UW(86) : ((optionCount >= 4) ? UW(118) : ((optionCount >= 3) ? UW(82) : UW(92)));
  const int btnH = UH(30);
  const int gapX = (optionCount >= 7) ? UW(8) : UW(10);
  const int gapY = UH(10);
  const int totalBtnW = cols * btnW + (cols - 1) * gapX;
  const int startX = popupX + (popupW - totalBtnW) / 2;
  const int row1Y = popupY + UH(52);

  int optIndex = 0;
  auto optX = [&](int i) -> int { return startX + (i % cols) * (btnW + gapX); };
  auto optY = [&](int i) -> int { return row1Y + (i / cols) * (btnH + gapY); };

  const int mmdvmI = optIndex++;
  const int dvswitchI = dvswitchEnabled ? optIndex++ : -1;
  const int svxI = svxEnabled ? optIndex++ : -1;
  const int frnI = frnEnabled ? optIndex++ : -1;
  const int aprsI = aprsEnabled ? optIndex++ : -1;
  const int weatherI = weatherEnabled ? optIndex++ : -1;
  const int hamqslI = hamqslEnabled ? optIndex++ : -1;
  const int adsbI = adsbEnabled ? optIndex++ : -1;
  const int screenMirrorI = screenMirrorEnabled ? optIndex++ : -1;

  fillSoftPanel(popupX, popupY, popupW, popupH, theme.panel2, theme.accent, 14);
  tft.setTextDatum(MC_DATUM);
  tft.setTextColor(theme.accent, theme.panel2);
  tft.setTextFont(titleFont);
  tft.drawString(fitTextInCurrentFont("WATCH SOURCE", popupW - UW(20)), popupX + popupW / 2, popupY + UH(20));
  tft.setTextFont(hintFont);
  tft.setTextColor(theme.subtext, theme.panel2);
  tft.drawString(fitTextInCurrentFont(watchSourcePopupTargetPage == PAGE_LAST ? "Open heard list for" : "Open live page for", popupW - UW(28)), popupX + popupW / 2, popupY + UH(36));

  auto drawOption = [&](int i, const String& label, bool active) {
    int bx = optX(i);
    int by = optY(i);
    fillSoftPanel(bx, by, btnW, btnH, theme.panel, active ? theme.good : theme.border, 8);
    tft.setTextFont(buttonFont);
    tft.setTextColor(active ? theme.good : theme.text, theme.panel);
    tft.drawString(fitTextInCurrentFont(label, btnW - UW(12)), bx + btnW / 2, by + btnH / 2);
  };

  drawOption(mmdvmI, "MMDVM", currentWatchSource == WATCH_MMDVM);
  if (dvswitchEnabled) drawOption(dvswitchI, "DVSWITCH", currentWatchSource == WATCH_DVSWITCH);
  if (svxEnabled) drawOption(svxI, "SVXLINK", currentWatchSource == WATCH_SVXLINK);
  if (frnEnabled) drawOption(frnI, "FRN", currentWatchSource == WATCH_FRN);
  if (aprsEnabled) drawOption(aprsI, "APRS", currentWatchSource == WATCH_APRS);
  if (weatherEnabled) drawOption(weatherI, "WEATHER", currentWatchSource == WATCH_WEATHER);
  if (hamqslEnabled) drawOption(hamqslI, "HAMQSL", currentWatchSource == WATCH_HAMQSL);
  if (adsbEnabled) drawOption(adsbI, "ADSB", currentWatchSource == WATCH_ADSB);
  if (screenMirrorEnabled) drawOption(screenMirrorI, "MIRROR", currentWatchSource == WATCH_SCREEN_MIRROR);

  tft.setTextDatum(TL_DATUM);
}


String getScreensaverTimeText() {
  struct tm timeinfo;
  if (getLocalTime(&timeinfo, 10)) {
    char buf[8];
    strftime(buf, sizeof(buf), "%H:%M", &timeinfo);
    return String(buf);
  }
  return "--:--";
}

String getHeaderTimeText() {
  struct tm timeinfo;
  if (getLocalTime(&timeinfo, 10)) {
    char buf[8];
    strftime(buf, sizeof(buf), "%H:%M", &timeinfo);
    return String(buf);
  }
  return "--:--";
}

String getDetailedClockText() {
  struct tm timeinfo;
  if (getLocalTime(&timeinfo, 10)) {
    char buf[10];
    strftime(buf, sizeof(buf), "%H:%M", &timeinfo);
    return String(buf);
  }
  return "--:--";
}

String getDateText() {
  struct tm timeinfo;
  if (getLocalTime(&timeinfo, 10)) {
    char buf[20];
    strftime(buf, sizeof(buf), "%d %b %Y", &timeinfo);
    return String(buf);
  }
  return "-- --- ----";
}

static int64_t daysFromCivil(int year, unsigned month, unsigned day) {
  year -= (month <= 2) ? 1 : 0;
  const int era = (year >= 0 ? year : year - 399) / 400;
  const unsigned yoe = (unsigned)(year - era * 400);
  const unsigned doy = (153 * (month + (month > 2 ? -3 : 9)) + 2) / 5 + day - 1;
  const unsigned doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
  return (int64_t)era * 146097 + (int64_t)doe - 719468;
}

time_t utcTmToEpoch(const struct tm& tmValue) {
  const int year = tmValue.tm_year + 1900;
  const unsigned month = (unsigned)tmValue.tm_mon + 1;
  const unsigned day = (unsigned)tmValue.tm_mday;

  int64_t days = daysFromCivil(year, month, day);
  int64_t seconds = days * 86400LL +
                    (int64_t)tmValue.tm_hour * 3600LL +
                    (int64_t)tmValue.tm_min * 60LL +
                    (int64_t)tmValue.tm_sec;

  return (time_t)seconds;
}

bool parseApiDateTime(const String& input, struct tm& tmOut) {
  String s = trimSafe(input);
  if (s.length() < 19) return false;

  s.replace('T', ' ');

  int year = 0;
  int month = 0;
  int day = 0;
  int hour = 0;
  int minute = 0;
  int second = 0;

  if (sscanf(s.c_str(), "%d-%d-%d %d:%d:%d", &year, &month, &day, &hour, &minute, &second) != 6) {
    return false;
  }

  if (year < 1970 || month < 1 || month > 12 || day < 1 || day > 31 ||
      hour < 0 || hour > 23 || minute < 0 || minute > 59 || second < 0 || second > 60) {
    return false;
  }

  memset(&tmOut, 0, sizeof(tmOut));
  tmOut.tm_year = year - 1900;
  tmOut.tm_mon = month - 1;
  tmOut.tm_mday = day;
  tmOut.tm_hour = hour;
  tmOut.tm_min = minute;
  tmOut.tm_sec = second;
  tmOut.tm_isdst = -1;
  return true;
}

String formatApiDateTime(const struct tm& tmValue) {
  char buf[24];
  strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M:%S", &tmValue);
  return String(buf);
}

String normalizeHeardTimeDisplay(const String& apiTimeUtc) {
  String raw = trimSafe(apiTimeUtc);
  if (!raw.length()) return "";
  if (!cfg.apiUtcToLocalTime) return raw;

  struct tm parsedUtc;
  if (!parseApiDateTime(raw, parsedUtc)) return raw;

  time_t epochUtc = utcTmToEpoch(parsedUtc);
  if (epochUtc == (time_t)-1) return raw;

  struct tm localTm;
  localtime_r(&epochUtc, &localTm);
  return formatApiDateTime(localTm);
}


bool screensaverWeatherAvailable() {
  return weatherFeatureEnabled() && weatherConfigured();
}

String screensaverWeatherFrameKey() {
  if (!screensaverWeatherAvailable()) return "WXOFF";
  String key = String("WX") + String(weatherState.valid ? 1 : 0) + "|" + String(weatherState.fetchInProgress ? 1 : 0) + "|" +
               String(weatherState.lastSuccessMillis) + "|" + String(weatherState.lastHttpCode) + "|" + String(weatherState.forecastLastHttpCode) + "|";
  if (weatherState.valid) {
    key += String((int)lroundf(weatherState.tempC)) + "|" + weatherState.icon + "|" + weatherDetailSummary() + "|" + weatherWindText() + "|" + weatherState.location;
  }
  return key;
}

void drawScreensaverWeatherBadge(int x, int y, int w, int h) {
  const uint16_t bg = TFT_BLACK;
  const int iconSize = min(32, max(24, h - UH(12)));
  const int gap = UW(10);

  tft.setTextDatum(TL_DATUM);

  if (weatherState.valid) {
    String top = String((int)lroundf(weatherState.tempC)) + " C";
    String place = weatherState.location.length() ? weatherState.location : String("Weather");
    if (place.length()) top += "  " + place;
    String bottom = weatherDetailSummary();
    String wind = weatherWindText();
    if (wind.length() && wind != "-") bottom += "  " + wind;

    tft.setTextFont(2);
    const int maxTextW = max(UW(20), w - iconSize - gap);
    String topDraw = fitTextInCurrentFont(top, maxTextW);
    String bottomDraw = fitTextInCurrentFont(bottom, maxTextW);
    const int textW = max(tft.textWidth(topDraw), tft.textWidth(bottomDraw));
    const int groupW = iconSize + gap + textW;
    const int groupX = x + max(0, (w - groupW) / 2);
    const int iconX = groupX;
    const bool compactWeatherBadge = (SCREEN_W <= 320 && SCREEN_H <= 240);
    const int iconYOffset = compactWeatherBadge ? UH(4) : 0;
    const int iconY = constrain(y + (h - iconSize) / 2 + iconYOffset, y, y + h - iconSize);
    const int textX = iconX + iconSize + gap;

    String iconPath = weatherIconPathForCodeSized(weatherState.icon, iconSize);
    if (iconPath.length()) {
      drawPngFromSD(iconPath.c_str(), iconX, iconY, iconSize, iconSize, bg);
    } else {
      tft.setTextDatum(MC_DATUM);
      tft.setTextColor(theme.accent, bg);
      tft.drawString("WX", iconX + iconSize / 2, iconY + iconSize / 2);
      tft.setTextDatum(TL_DATUM);
    }

    tft.setTextColor(theme.good, bg);
    tft.drawString(topDraw, textX, y + UH(8));

    tft.setTextColor(theme.text, bg);
#if DISPLAY_BACKEND_IS_GFX_COMPAT
    tft.drawString(bottomDraw, textX, y + UH(27));
#else
    tft.drawString(bottomDraw, textX, y + UH(25));
#endif
  } else {
    tft.setTextDatum(MC_DATUM);
    tft.setTextFont(2);
    tft.setTextColor(weatherState.fetchInProgress ? theme.good : theme.warn, bg);
    String msg = weatherState.fetchInProgress ? String("Fetching weather...") : String("Weather waiting for data");
    if (!weatherState.fetchInProgress && weatherState.lastHttpCode) msg = String("Weather HTTP ") + String(weatherState.lastHttpCode);
    tft.drawString(fitTextInCurrentFont(msg, w - UW(20)), x + w / 2, y + h / 2);
    tft.setTextDatum(TL_DATUM);
  }
}

void drawScreensaver(bool forceClear) {
  /* DL3EL */
  if (cfg.wxscreensaverEnabled) {
    drawWeatherLivePage();
    return;
  }
  /* DL3EL */

  static String lastFrameKey = "";

  if (forceClear) {
    lastFrameKey = "";
  }

  HeardRecord rec;
  bool hasLastHeard = false;
  if (liveRecord.valid && normalizeHamCallsign(liveRecord.callsign).length()) {
    rec = liveRecord;
    hasLastHeard = true;
  } else if (heardCount > 0 && heardList[0].valid && normalizeHamCallsign(heardList[0].callsign).length()) {
    rec = heardList[0];
    hasLastHeard = true;
  }

  String clockText = getDetailedClockText();
  String dateText = getDateText();
  String callsignText = getDeviceCallsign();
  String shownCallsign = callsignText.length() ? normalizeHamCallsign(callsignText) : "-";
  String operatorText = rec.callsign;
  String shownOperator = operatorText.length() ? normalizeHamCallsign(operatorText) : "-";
  String screensaverName = hasLastHeard ? radioIdDisplayNameForRecord(rec, true) : "";
  String screensaverUser = hasLastHeard ? formatCallsignName(rec.callsign, screensaverName, 0, 0) : shownCallsign;
  String flagCallsign = hasLastHeard && operatorText.length() ? operatorText : callsignText;
  String targetText = hasLastHeard ? resolveTargetDisplay(rec) : "Standby";
  String heardTimeText = "";
  if (hasLastHeard && rec.timeUtc.length()) {
    String normalizedTime = normalizeHeardTimeDisplay(rec.timeUtc);
    int spacePos = normalizedTime.indexOf(' ');
    if (spacePos >= 0 && normalizedTime.length() >= (size_t)(spacePos + 6)) heardTimeText = normalizedTime.substring(spacePos + 1, spacePos + 6);
    else heardTimeText = normalizedTime;
  }
  String lastHeardDetail = targetText;
  if (hasLastHeard && rec.mode.length()) {
    lastHeardDetail = rec.mode + (lastHeardDetail.length() ? String(" ") + lastHeardDetail : String(""));
  }
  if (heardTimeText.length()) lastHeardDetail += "  " + heardTimeText;

  uint32_t phase = millis() / 12000UL;
  int driftX = ((int)(phase % 5) - 2) * UW(4);
  int driftY = ((int)((phase / 2) % 5) - 2) * UH(3);
  int cx = SCREEN_W / 2 + driftX;
  int clockY = UY(90) + driftY;
  int dateY = UY(126) + driftY;
#if DISPLAY_BACKEND_IS_GFX_COMPAT
  int CallsignY = UY(152) + driftY;
#else
  int CallsignY = UY(160) + driftY;
#endif

  int weatherBadgeY = UY(16);
  int badgeY = UY(178) + driftY;

  const bool showScreensaverWeather = screensaverWeatherAvailable();
  String frameKey = clockText + "|" + dateText + "|" + shownCallsign + "|" + screensaverUser + "|" + lastHeardDetail + "|" + String(driftX) + "|" + String(driftY) + "|" + screensaverWeatherFrameKey();
  if (frameKey == lastFrameKey && !forceClear) return;

  tft.fillScreen(TFT_BLACK);

#if DISPLAY_BACKEND_IS_GFX_COMPAT
  tft.drawFastHLine(UX(18), UY(10), SCREEN_W - UW(36), theme.panel2);
  tft.drawFastHLine(UX(30), UY(11), SCREEN_W - UW(60), theme.border);
  tft.drawFastHLine(UX(18), SCREEN_H - UY(10), SCREEN_W - UW(36), theme.panel2);
  tft.drawFastHLine(UX(30), SCREEN_H - UY(11), SCREEN_W - UW(60), theme.border);
#else
  tft.drawFastHLine(UX(18), UY(20), SCREEN_W - UW(36), theme.panel2);
  tft.drawFastHLine(UX(30), UY(21), SCREEN_W - UW(60), theme.border);
  tft.drawFastHLine(UX(18), SCREEN_H - UY(20), SCREEN_W - UW(36), theme.panel2);
  tft.drawFastHLine(UX(30), SCREEN_H - UY(21), SCREEN_W - UW(60), theme.border);
#endif

  tft.setTextDatum(MC_DATUM);
  tft.setTextFont(7);
  tft.setTextColor(theme.accent, TFT_BLACK);
  tft.drawString(clockText, cx, clockY);

  tft.setTextFont(2);
  tft.setTextColor(theme.subtext, TFT_BLACK);
  tft.drawString(dateText, cx, dateY);

  tft.setTextFont(4);
  tft.setTextColor(theme.warn, theme.panel);
  tft.drawString(shownCallsign, cx, CallsignY);

  int badgeW = SCREEN_W - UW(24);
  int badgeH = UH(44);
  int badgeX = (SCREEN_W - badgeW) / 2;

  if (showScreensaverWeather) {
    int weatherBadgeW = SCREEN_W - UW(24);
    int weatherBadgeH = UH(42);
    int weatherBadgeX = (SCREEN_W - weatherBadgeW) / 2;
    weatherBadgeY = constrain(weatherBadgeY, UY(16), max(UY(16), clockY - UH(52)));
    drawScreensaverWeatherBadge(weatherBadgeX, weatherBadgeY, weatherBadgeW, weatherBadgeH);
  }


  const int badgeFlagW = responsiveFlagIconSize();
  const int badgeFlagH = badgeFlagW;
  const int badgeGap = UW(10);
  const int badgeTextMaxPx = max(UW(40), badgeW - badgeFlagW - badgeGap - UW(20));

  tft.setTextDatum(ML_DATUM);
  tft.setTextFont(2);

  String badgeUser = fitTextInCurrentFont(hasLastHeard ? screensaverUser : String("No last heard yet"), badgeTextMaxPx);
  String badgeTarget = fitTextInCurrentFont(lastHeardDetail, badgeTextMaxPx);

  int badgeTextW = max(tft.textWidth(badgeUser), tft.textWidth(badgeTarget));
  badgeTextW = min(badgeTextW, badgeTextMaxPx);
  int badgeGroupW = badgeFlagW + badgeGap + badgeTextW;
  int badgeGroupX = (SCREEN_W - badgeGroupW) / 2 + driftX;
  badgeGroupX = constrain(badgeGroupX, badgeX + UW(4), badgeX + badgeW - badgeGroupW - UW(4));

  int badgeFlagX = badgeGroupX;
  int badgeFlagY = badgeY + (badgeH - badgeFlagH) / 2;
  badgeFlagY = constrain(badgeFlagY, badgeY + UH(4), badgeY + badgeH - badgeFlagH - UH(4));
  drawFlagForCallsign(badgeFlagX, badgeFlagY, badgeFlagW, badgeFlagH, flagCallsign, TFT_BLACK);

  int badgeTextX = badgeFlagX + badgeFlagW + badgeGap;
  tft.setTextColor(hasLastHeard ? theme.warn : theme.subtext, TFT_BLACK);

#if DISPLAY_BACKEND_IS_GFX_COMPAT
  tft.drawString(badgeUser, badgeTextX, badgeY + UH(13) + 5);
#else
  tft.drawString(badgeUser, badgeTextX, badgeY + UH(13) + 3);
#endif

  tft.setTextFont(2);
  tft.setTextColor(theme.text, TFT_BLACK);
#if DISPLAY_BACKEND_IS_GFX_COMPAT
  tft.drawString(badgeTarget, badgeTextX, badgeY + UH(27) + 5);
#else
  tft.drawString(badgeTarget, badgeTextX, badgeY + UH(27) + 3);
#endif

  lastFrameKey = frameKey;
}

void drawAboutPage() {
  drawTopTabs();

  tft.setTextDatum(TL_DATUM);

  const int cardX = UX(10);
  const int cardY = UY(10);
  const int cardW = SCREEN_W - UW(20);

  fillSoftPanel(UX(12), UY(44), SCREEN_W - UW(24), UH(164), theme.panel, theme.border, 12);

  tft.setTextColor(theme.accent, theme.panel);
  tft.setTextFont(4);
  tft.drawString("MMDVM Display", UX(24), UY(56));

  drawInfoRow(cardX + UW(16), cardY + UH(88), cardW - UW(32), "CREATOR", "13MAD86 / Martin", theme.panel, theme.panel2, theme.warn, theme.good);
  drawInfoRow(cardX + UW(16), cardY + UH(112), cardW - UW(32), "VERSION", DISPLAY_VERSION, theme.panel, theme.panel2, theme.warn, theme.text);

  tft.setTextDatum(MC_DATUM);
  tft.setTextColor(theme.warn, theme.panel);
  tft.setTextFont(2);
  tft.drawString("Free for Public, use at own Risk!", SCREEN_W / 2, UY(176));

  drawFooter();
}

void redrawCurrentPage(bool fullRedraw = false) {
  Page pageToDraw = (setupRequired && currentPage != PAGE_INFO && currentPage != PAGE_STATUS && currentPage != PAGE_ABOUT) ? PAGE_AP : currentPage;
  bool pageChanged = (lastRenderedPage != pageToDraw);
  bool watchSourceChanged = (lastRenderedWatchSource != currentWatchSource);
  bool overlayPopupOpen = detailPopupOpen || modeConfirmPopupOpen || quickActionPopupOpen || watchSourcePopupOpen || aprsCommentPopupOpen || adsbInfoPopupOpen || alertToastVisible();
  bool popupChanged = (lastDetailPopupState != overlayPopupOpen);

  if (screensaverActive) {
    drawScreensaver(fullRedraw || pageChanged || watchSourceChanged || popupChanged);
    lastRenderedPage = pageToDraw;
    lastRenderedWatchSource = currentWatchSource;
    lastDetailPopupState = overlayPopupOpen;
#if DISPLAY_BACKEND_IS_GFX_COMPAT
    tft.flush();
#endif

    return;
  }

  if (fullRedraw || pageChanged || watchSourceChanged || popupChanged) {
    clearBody();
  }

  scrollingTextActiveFrame = false;

  if (pageToDraw == PAGE_LIVE) drawLivePage();
  else if (pageToDraw == PAGE_LAST) drawLastPage();
  else if (pageToDraw == PAGE_STATUS) drawSetupPage();
  else if (pageToDraw == PAGE_AP) drawApModePage();
  else if (pageToDraw == PAGE_INFO) drawInfoPage();
  else if (pageToDraw == PAGE_ABOUT) drawAboutPage();

  if (detailPopupOpen && selectedHeardIndex >= 0 && selectedHeardIndex < heardCount) {
    drawDetailPopup(heardList[selectedHeardIndex]);
  }
  if (modeConfirmPopupOpen) {
    drawModeConfirmPopup();
  }
  if (quickActionPopupOpen) {
    drawQuickActionsPopup();
  }
  if (watchSourcePopupOpen) {
    drawWatchSourcePopup();
  }
  if (aprsCommentPopupOpen) {
    drawAprsCommentPopup();
  }
  if (adsbInfoPopupOpen) {
    drawAdsbInfoPopup();
  }
  if (alertToastVisible()) {
    drawAlertToastOverlay();
  }

  lastRenderedPage = pageToDraw;
  lastRenderedWatchSource = currentWatchSource;
  lastDetailPopupState = overlayPopupOpen;
#if DISPLAY_BACKEND_IS_GFX_COMPAT
  tft.flush();
#endif
}


bool wifiSsidLooksUsable(String ssid) {
  String check = trimSafe(ssid);
  if (!check.length()) return false;
  String lower = check;
  lower.toLowerCase();
  return lower != "your_wifi" && lower != "wifi_ssid" && lower != "ssid";
}

void clearWifiProfiles() {
  for (uint8_t i = 0; i < MAX_WIFI_PROFILES; i++) {
    cfg.wifiProfiles[i].ssid = "";
    cfg.wifiProfiles[i].pass = "";
  }
}

bool addWifiProfile(String ssid, String pass) {
  if (!wifiSsidLooksUsable(ssid)) return false;

  for (uint8_t i = 0; i < MAX_WIFI_PROFILES; i++) {
    if (cfg.wifiProfiles[i].ssid == ssid) {
      cfg.wifiProfiles[i].pass = pass;
      return true;
    }
  }

  for (uint8_t i = 0; i < MAX_WIFI_PROFILES; i++) {
    if (!cfg.wifiProfiles[i].ssid.length()) {
      cfg.wifiProfiles[i].ssid = ssid;
      cfg.wifiProfiles[i].pass = pass;
      return true;
    }
  }

  return false;
}

uint8_t configuredWifiProfileCount() {
  uint8_t count = 0;
  for (uint8_t i = 0; i < MAX_WIFI_PROFILES; i++) {
    if (wifiSsidLooksUsable(cfg.wifiProfiles[i].ssid)) count++;
  }
  return count;
}

bool hasConfiguredWifiProfiles() {
  return configuredWifiProfileCount() > 0;
}

uint8_t effectiveWifiRetriesPerProfile() {
  int retries = cfg.wifiRetriesPerProfile;
  retries = constrain(retries, WIFI_PROFILE_RETRY_COUNT_MIN, WIFI_PROFILE_RETRY_COUNT_MAX);
  return (uint8_t)retries;
}

uint8_t wifiAttemptsPerProfile() {
  return (uint8_t)(effectiveWifiRetriesPerProfile() + 1);
}

String wifiAttemptSuffix(uint8_t attemptNumber) {
  uint8_t total = wifiAttemptsPerProfile();
  if (total <= 1) return "";
  attemptNumber = constrain(attemptNumber, (uint8_t)1, total);
  return " (" + String(attemptNumber) + "/" + String(total) + ")";
}

void resetWifiConnectRound() {
  for (uint8_t i = 0; i < MAX_WIFI_PROFILES; i++) {
    wifiProfileTriedThisRound[i] = false;
  }
}

void syncLegacyWifiFieldsFromProfiles() {
  cfg.wifiSsid = "";
  cfg.wifiPass = "";
  for (uint8_t i = 0; i < MAX_WIFI_PROFILES; i++) {
    if (wifiSsidLooksUsable(cfg.wifiProfiles[i].ssid)) {
      cfg.wifiSsid = cfg.wifiProfiles[i].ssid;
      cfg.wifiPass = cfg.wifiProfiles[i].pass;
      return;
    }
  }
}

void loadWifiProfilesFromJsonArray(JsonArray arr) {
  if (arr.isNull()) return;

  for (JsonVariant v : arr) {
    if (!v.is<JsonObject>()) continue;
    JsonObject item = v.as<JsonObject>();
    String ssid = String(item["ssid"] | "");
    String pass = String(item["password"] | "");
    if (!pass.length() && item.containsKey("pass")) pass = String(item["pass"] | "");
    addWifiProfile(ssid, pass);
  }
}

bool jsonArrayHasUsableWifiProfile(JsonArray arr) {
  if (arr.isNull()) return false;

  for (JsonVariant v : arr) {
    if (!v.is<JsonObject>()) continue;
    JsonObject item = v.as<JsonObject>();
    if (wifiSsidLooksUsable(String(item["ssid"] | ""))) return true;
  }

  return false;
}

bool configDocumentHasUsableWifiProfile(DynamicJsonDocument& doc) {
  if (wifiSsidLooksUsable(String(doc["wifi_ssid"] | ""))) return true;
  if (doc.containsKey("wifi_profiles") && jsonArrayHasUsableWifiProfile(doc["wifi_profiles"].as<JsonArray>())) return true;
  if (doc.containsKey("wifi") && jsonArrayHasUsableWifiProfile(doc["wifi"].as<JsonArray>())) return true;
  return false;
}

void writeWifiProfilesToJson(DynamicJsonDocument& doc) {
  doc["wifi_retries_per_profile"] = effectiveWifiRetriesPerProfile();
  JsonArray profiles = doc.createNestedArray("wifi_profiles");
  for (uint8_t i = 0; i < MAX_WIFI_PROFILES; i++) {
    if (!wifiSsidLooksUsable(cfg.wifiProfiles[i].ssid)) continue;
    JsonObject item = profiles.createNestedObject();
    item["ssid"] = cfg.wifiProfiles[i].ssid;
    item["password"] = cfg.wifiProfiles[i].pass;
  }
}

int8_t nextConfiguredWifiProfileAfter(int8_t currentIndex) {
  if (!hasConfiguredWifiProfiles()) return -1;

  uint8_t start = 0;
  if (currentIndex >= 0) start = ((uint8_t)currentIndex + 1) % MAX_WIFI_PROFILES;

  for (uint8_t offset = 0; offset < MAX_WIFI_PROFILES; offset++) {
    uint8_t idx = (start + offset) % MAX_WIFI_PROFILES;
    if (wifiSsidLooksUsable(cfg.wifiProfiles[idx].ssid)) return idx;
  }

  return -1;
}

bool wifiSsidVisibleInScan(const String& ssid, int networkCount) {
  if (networkCount <= 0) return false;
  for (int n = 0; n < networkCount; n++) {
    if (WiFi.SSID(n) == ssid) return true;
  }
  return false;
}

int scanWifiNetworksForProfiles() {
  WiFi.mode(apModeActive ? WIFI_AP_STA : WIFI_STA);
  WiFi.persistent(false);
  int networkCount = WiFi.scanNetworks(false, true);
  if (networkCount < 0) {
  } else {
  }
  return networkCount;
}

int8_t findNextVisibleWifiProfileIndex(uint8_t startIndex, int8_t excludeIndex = -1, bool skipTriedThisRound = false) {
  if (!hasConfiguredWifiProfiles()) return -1;

  int networkCount = scanWifiNetworksForProfiles();
  if (networkCount == 0) return -1;

  for (uint8_t offset = 0; offset < MAX_WIFI_PROFILES; offset++) {
    uint8_t idx = (startIndex + offset) % MAX_WIFI_PROFILES;
    if ((int8_t)idx == excludeIndex) continue;
    if (skipTriedThisRound && wifiProfileTriedThisRound[idx]) continue;
    if (!wifiSsidLooksUsable(cfg.wifiProfiles[idx].ssid)) continue;
    if (networkCount < 0 || wifiSsidVisibleInScan(cfg.wifiProfiles[idx].ssid, networkCount)) return idx;
  }

  return -1;
}

bool beginWifiProfileConnection(uint8_t profileIndex, const String& logPrefix, uint8_t attemptNumber = 1) {
  if (profileIndex >= MAX_WIFI_PROFILES || !wifiSsidLooksUsable(cfg.wifiProfiles[profileIndex].ssid)) return false;

  WiFi.mode(apModeActive ? WIFI_AP_STA : WIFI_STA);
  WiFi.persistent(false);
  WiFi.setAutoReconnect(true);
  delay(100);
  WiFi.begin(cfg.wifiProfiles[profileIndex].ssid.c_str(), cfg.wifiProfiles[profileIndex].pass.c_str());

  wifiConnectProfileIndex = profileIndex;
  wifiConnectAttemptNumber = constrain(attemptNumber, (uint8_t)1, wifiAttemptsPerProfile());
  wifiNextProfileIndex = (uint8_t)((profileIndex + 1) % MAX_WIFI_PROFILES);
  String msg = logPrefix + " SSID \"" + cfg.wifiProfiles[profileIndex].ssid + "\"";
  if (wifiAttemptsPerProfile() > 1) {
    msg += " (attempt " + String(wifiConnectAttemptNumber) + "/" + String(wifiAttemptsPerProfile()) + ")";
  }
  msg += ".";
  return true;
}


#if DISPLAY_BACKEND_IS_DESKTOP
static void desktopConfigFieldStart(File& f, bool& first, const String& name) {
  if (!first) f.println(",");
  first = false;
  f.print("  \"");
  f.print(jsonEscape(name));
  f.print("\": ");
}

static void desktopConfigWriteString(File& f, bool& first, const String& name, const String& value) {
  desktopConfigFieldStart(f, first, name);
  f.print("\"");
  f.print(jsonEscape(value));
  f.print("\"");
}

static void desktopConfigWriteBool(File& f, bool& first, const String& name, bool value) {
  desktopConfigFieldStart(f, first, name);
  f.print(value ? "true" : "false");
}

static void desktopConfigWriteU32(File& f, bool& first, const String& name, uint32_t value) {
  desktopConfigFieldStart(f, first, name);
  f.print((unsigned long)value);
}

static void desktopConfigWriteActionArray(File& f, bool& first, const String& name, QuickActionSlotConfig* slots, uint8_t count) {
  desktopConfigFieldStart(f, first, name);
  f.print("[");
  for (uint8_t i = 0; i < count; i++) {
    if (i) f.print(",");
    f.print("\n    {\"enabled\": "); f.print(slots[i].enabled ? "true" : "false");
    f.print(", \"use_sudo\": "); f.print(slots[i].useSudo ? "true" : "false");
    f.print(", \"label\": \""); f.print(jsonEscape(slots[i].label)); f.print("\"");
    f.print(", \"command\": \""); f.print(jsonEscape(slots[i].command)); f.print("\"}");
  }
  if (count) f.print("\n  ");
  f.print("]");
}

static void desktopConfigWriteTheme(File& f, bool& first) {
  desktopConfigFieldStart(f, first, "theme");
  f.print("{\n");
  f.print("    \"bg\": \""); f.print(color565ToHex(theme.bg)); f.print("\",\n");
  f.print("    \"panel\": \""); f.print(color565ToHex(theme.panel)); f.print("\",\n");
  f.print("    \"panel2\": \""); f.print(color565ToHex(theme.panel2)); f.print("\",\n");
  f.print("    \"border\": \""); f.print(color565ToHex(theme.border)); f.print("\",\n");
  f.print("    \"text\": \""); f.print(color565ToHex(theme.text)); f.print("\",\n");
  f.print("    \"subtext\": \""); f.print(color565ToHex(theme.subtext)); f.print("\",\n");
  f.print("    \"accent\": \""); f.print(color565ToHex(theme.accent)); f.print("\",\n");
  f.print("    \"good\": \""); f.print(color565ToHex(theme.good)); f.print("\",\n");
  f.print("    \"warn\": \""); f.print(color565ToHex(theme.warn)); f.print("\",\n");
  f.print("    \"bad\": \""); f.print(color565ToHex(theme.bad)); f.print("\",\n");
  f.print("    \"live\": \""); f.print(color565ToHex(theme.live)); f.print("\",\n");
  f.print("    \"rx\": \""); f.print(color565ToHex(theme.rx)); f.print("\",\n");
  f.print("    \"tx\": \""); f.print(color565ToHex(theme.tx)); f.print("\",\n");
  f.print("    \"tabIdle\": \""); f.print(color565ToHex(theme.tabIdle)); f.print("\",\n");
  f.print("    \"tabActive\": \""); f.print(color565ToHex(theme.tabActive)); f.print("\"\n  }");
}

static bool persistDesktopConfigSnapshot(const char* path) {
  syncLegacyWifiFieldsFromProfiles();
  storageRemove(path);
  File f = storageOpen(path, FILE_WRITE);
  if (!f) return false;
  bool first = true;
  f.println("{");
  desktopConfigWriteString(f, first, "backend", cfg.backend);
  desktopConfigWriteString(f, first, "wifi_ssid", cfg.wifiSsid);
  desktopConfigWriteString(f, first, "wifi_pass", cfg.wifiPass);
  desktopConfigWriteU32(f, first, "wifi_retries_per_profile", effectiveWifiRetriesPerProfile());
  desktopConfigFieldStart(f, first, "wifi_profiles");
  f.print("[");
  bool firstProfile = true;
  for (uint8_t i = 0; i < MAX_WIFI_PROFILES; i++) {
    if (!wifiSsidLooksUsable(cfg.wifiProfiles[i].ssid)) continue;
    if (!firstProfile) f.print(",");
    firstProfile = false;
    f.print("\n    {\"ssid\": \""); f.print(jsonEscape(cfg.wifiProfiles[i].ssid));
    f.print("\", \"password\": \""); f.print(jsonEscape(cfg.wifiProfiles[i].pass)); f.print("\"}");
  }
  if (!firstProfile) f.print("\n  ");
  f.print("]");
  desktopConfigWriteString(f, first, "pistar_host", cfg.pistarHost);
  desktopConfigWriteBool(f, first, "dvswitch_enabled", cfg.dvswitchEnabled);
  desktopConfigWriteString(f, first, "dvswitch_host", cfg.dvswitchHost);
  desktopConfigWriteString(f, first, "dvswitch_last_heard_path", cfg.dvswitchLastHeardPath);
  desktopConfigWriteString(f, first, "dvswitch_status_path", cfg.dvswitchStatusPath);
  desktopConfigWriteBool(f, first, "svxlink_enabled", cfg.svxlinkEnabled);
  desktopConfigWriteString(f, first, "svxlink_dashboard", cfg.svxlinkDashboard);
  desktopConfigWriteString(f, first, "svxlink_dc9vq_host", cfg.svxlinkDc9vqHost);
  desktopConfigWriteString(f, first, "svxlink_dl3el_host", cfg.svxlinkDl3elHost);
  desktopConfigWriteString(f, first, "svxlink_source", cfg.svxlinkSource);
  desktopConfigWriteString(f, first, "svxlink_host", cfg.svxlinkHost);
  desktopConfigWriteString(f, first, "svxlink_api_path", cfg.svxlinkApiPath);
  desktopConfigWriteString(f, first, "svxlink_api_token", cfg.svxlinkApiToken);
  desktopConfigWriteBool(f, first, "frn_enabled", cfg.frnEnabled);
  desktopConfigWriteString(f, first, "frn_server", cfg.frnServer);
  desktopConfigWriteU32(f, first, "frn_port", cfg.frnPort);
  desktopConfigWriteString(f, first, "frn_net", cfg.frnNet);
  desktopConfigWriteString(f, first, "frn_email", cfg.frnEmail);
  desktopConfigWriteString(f, first, "frn_password", cfg.frnPassword);
  desktopConfigWriteString(f, first, "frn_callsign_user", cfg.frnCallsignUser);
  desktopConfigWriteString(f, first, "frn_country", cfg.frnCountry);
  desktopConfigWriteString(f, first, "frn_city", cfg.frnCity);
  desktopConfigWriteString(f, first, "frn_description", cfg.frnDescription);
  desktopConfigWriteBool(f, first, "aprs_enabled", cfg.aprsEnabled);
  desktopConfigWriteString(f, first, "aprs_api_key", cfg.aprsApiKey);
  desktopConfigWriteU32(f, first, "aprs_refresh_minutes", cfg.aprsRefreshMinutes);
  desktopConfigWriteU32(f, first, "aprs_range_km", cfg.aprsRangeKm);
  desktopConfigWriteString(f, first, "aprs_center_lat", cfg.aprsCenterLat);
  desktopConfigWriteString(f, first, "aprs_center_lon", cfg.aprsCenterLon);
  desktopConfigWriteString(f, first, "start_page_after_boot", normalizedStartPageAfterBoot(false));
  desktopConfigWriteString(f, first, "device_callsign", cfg.deviceCallsign);
  desktopConfigWriteString(f, first, "theme_color", cfg.themeColor);
  desktopConfigWriteU32(f, first, "refresh_ms", cfg.refreshMs);
  desktopConfigWriteU32(f, first, "callsign_hold_ms", cfg.callsignHoldMs);
  desktopConfigWriteBool(f, first, "scrolling_text_enabled", cfg.scrollingTextEnabled);
  desktopConfigWriteBool(f, first, "api_utc_to_local_time", cfg.apiUtcToLocalTime);
  desktopConfigWriteString(f, first, "timezone_tz", cfg.timezoneTz);
  desktopConfigWriteU32(f, first, "brightness", cfg.brightness);
  desktopConfigWriteBool(f, first, "flip_screen", cfg.flipScreen);
  desktopConfigWriteBool(f, first, "desktop_cursor_visible", cfg.desktopCursorVisible);
  desktopConfigWriteBool(f, first, "screensaver_enabled", cfg.screensaverEnabled);
  desktopConfigWriteBool(f, first, "wx_screensaver_enabled", cfg.wxscreensaverEnabled);
  desktopConfigWriteU32(f, first, "screensaver_timeout_ms", cfg.screensaverTimeoutMs);
  desktopConfigWriteU32(f, first, "screensaver_dim_brightness", cfg.screensaverDimBrightness);
  desktopConfigWriteBool(f, first, "weather_enabled", cfg.weatherEnabled);
  desktopConfigWriteU32(f, first, "weather_refresh_minutes", cfg.weatherRefreshMinutes);
  desktopConfigWriteString(f, first, "weather_lat", cfg.weatherLat);
  desktopConfigWriteString(f, first, "weather_lon", cfg.weatherLon);
  desktopConfigWriteString(f, first, "weather_api_key", cfg.weatherApiKey);
  desktopConfigWriteBool(f, first, "traffic_enabled", cfg.trafficEnabled);
  desktopConfigWriteU32(f, first, "traffic_refresh_minutes", cfg.trafficRefreshMinutes);
  desktopConfigWriteU32(f, first, "traffic_radius_km", cfg.trafficRadiusKm);
  desktopConfigWriteString(f, first, "traffic_location_source", cfg.trafficLocationSource);
  desktopConfigWriteString(f, first, "traffic_lat", cfg.trafficLat);
  desktopConfigWriteString(f, first, "traffic_lon", cfg.trafficLon);
  desktopConfigWriteString(f, first, "traffic_roads", cfg.trafficRoads);
  desktopConfigWriteBool(f, first, "hamqsl_enabled", cfg.hamqslEnabled);
  desktopConfigWriteU32(f, first, "hamqsl_refresh_minutes", cfg.hamqslRefreshMinutes);
  desktopConfigWriteString(f, first, "hamqsl_url", cfg.hamqslUrl);
  desktopConfigWriteBool(f, first, "screen_mirror_enabled", cfg.screenMirrorEnabled);
  desktopConfigWriteU32(f, first, "screen_mirror_port", cfg.screenMirrorPort);
  desktopConfigWriteU32(f, first, "screen_mirror_frame_width", cfg.screenMirrorFrameWidth);
  desktopConfigWriteU32(f, first, "screen_mirror_frame_height", cfg.screenMirrorFrameHeight);
  desktopConfigWriteU32(f, first, "screen_mirror_max_jpeg_kb", cfg.screenMirrorMaxJpegKb);
  desktopConfigWriteU32(f, first, "screen_mirror_refresh_ms", cfg.screenMirrorRefreshMs);
  desktopConfigWriteBool(f, first, "adsb_enabled", cfg.adsbEnabled);
  desktopConfigWriteString(f, first, "adsb_host", cfg.adsbHost);
  desktopConfigWriteString(f, first, "adsb_path", cfg.adsbPath);
  desktopConfigWriteU32(f, first, "adsb_refresh_seconds", cfg.adsbRefreshSeconds);
  desktopConfigWriteU32(f, first, "adsb_range_km", cfg.adsbRangeKm);
  desktopConfigWriteString(f, first, "adsb_center_lat", cfg.adsbCenterLat);
  desktopConfigWriteString(f, first, "adsb_center_lon", cfg.adsbCenterLon);
  desktopConfigWriteBool(f, first, "katwarn_enabled", cfg.katwarnEnabled);
  desktopConfigWriteString(f, first, "katwarn_location_id", cfg.katwarnLocationId);
  desktopConfigWriteString(f, first, "nina_dashboard_base_url", cfg.ninaDashboardBaseUrl);
  desktopConfigWriteBool(f, first, "meteoalarm_enabled", cfg.meteoalarmEnabled);
  desktopConfigWriteString(f, first, "meteoalarm_feed", cfg.meteoalarmFeed);
  desktopConfigWriteString(f, first, "meteoalarm_atom_base_url", cfg.meteoalarmAtomBaseUrl);
  desktopConfigWriteString(f, first, "meteoalarm_mode", cfg.meteoalarmMode);
  desktopConfigWriteString(f, first, "meteoalarm_country_code", cfg.meteoalarmCountryCode);
  desktopConfigWriteString(f, first, "meteoalarm_edr_base_url", cfg.meteoalarmEdrBaseUrl);
  desktopConfigWriteString(f, first, "meteoalarm_edr_query", cfg.meteoalarmEdrQuery);
  desktopConfigWriteString(f, first, "meteoalarm_api_token", cfg.meteoalarmApiToken);
  desktopConfigWriteBool(f, first, "meteoalarm_filter_by_coordinates", cfg.meteoalarmFilterByCoordinates);
  desktopConfigWriteBool(f, first, "noaa_enabled", cfg.noaaEnabled);
  desktopConfigWriteString(f, first, "noaa_zone", cfg.noaaZone);
  desktopConfigWriteString(f, first, "noaa_alerts_base_url", cfg.noaaAlertsBaseUrl);
  desktopConfigWriteU32(f, first, "alert_refresh_minutes", cfg.alertRefreshMinutes);
  desktopConfigWriteBool(f, first, "radioid_lookup_enabled", cfg.radioIdLookupEnabled);
  desktopConfigWriteString(f, first, "radioid_users_api_base", cfg.radioIdUsersApiBase);
  desktopConfigWriteBool(f, first, "target_list_lookup_enabled", cfg.targetListLookupEnabled);
  desktopConfigWriteString(f, first, "target_list_base_url", cfg.targetListBaseUrl);
  desktopConfigWriteString(f, first, "target_list_dmr_url", cfg.targetListDmrUrl);
  desktopConfigWriteString(f, first, "target_list_dstar_url", cfg.targetListDstarUrl);
  desktopConfigWriteString(f, first, "target_list_ysf_url", cfg.targetListYsfUrl);
  desktopConfigWriteString(f, first, "target_list_p25_url", cfg.targetListP25Url);
  desktopConfigWriteString(f, first, "target_list_nxdn_url", cfg.targetListNxdnUrl);
  desktopConfigWriteBool(f, first, "touch_mode_ssh_enabled", cfg.touchModeSshEnabled);
  desktopConfigWriteString(f, first, "pistar_ssh_user", cfg.pistarSshUser);
  desktopConfigWriteString(f, first, "pistar_ssh_pass", cfg.pistarSshPass);
  desktopConfigWriteU32(f, first, "pistar_ssh_port", cfg.pistarSshPort);
  desktopConfigWriteBool(f, first, "svxlink_ssh_enabled", cfg.svxlinkSshEnabled);
  desktopConfigWriteString(f, first, "svxlink_ssh_user", cfg.svxlinkSshUser);
  desktopConfigWriteString(f, first, "svxlink_ssh_pass", cfg.svxlinkSshPass);
  desktopConfigWriteU32(f, first, "svxlink_ssh_port", cfg.svxlinkSshPort);
  desktopConfigWriteBool(f, first, "dvswitch_ssh_enabled", cfg.dvswitchSshEnabled);
  desktopConfigWriteString(f, first, "dvswitch_ssh_user", cfg.dvswitchSshUser);
  desktopConfigWriteString(f, first, "dvswitch_ssh_pass", cfg.dvswitchSshPass);
  desktopConfigWriteU32(f, first, "dvswitch_ssh_port", cfg.dvswitchSshPort);
  desktopConfigWriteString(f, first, "dvswitch_switch_script", cfg.dvswitchSwitchScript);
  desktopConfigWriteActionArray(f, first, "quick_actions", cfg.quickActions, QUICK_ACTION_SLOT_COUNT);
  desktopConfigWriteActionArray(f, first, "svxlink_actions", cfg.svxlinkActions, SVXLINK_ACTION_SLOT_COUNT);
  desktopConfigWriteActionArray(f, first, "dvswitch_actions", cfg.dvswitchActions, DVSWITCH_ACTION_SLOT_COUNT);
  desktopConfigWriteTheme(f, first);
  f.println("\n}");
  f.close();
  return true;
}
#endif

bool persistConfigDocument(DynamicJsonDocument& doc, const char* path) {
#if DISPLAY_BACKEND_IS_DESKTOP
  (void)doc;
  return persistDesktopConfigSnapshot(path);
#else
  if (doc.overflowed()) return false;

  String finalPath = String(path);
  String tempPath = finalPath + ".tmpwrite";
  String backupPath = finalPath + ".bak";
  storageRemove(tempPath.c_str());

  File f = storageOpen(tempPath.c_str(), FILE_WRITE);
  if (!f) return false;
  const size_t expectedBytes = measureJsonPretty(doc);
  const size_t writtenBytes = serializeJsonPretty(doc, f);
  f.flush();
  f.close();
  if (!expectedBytes || writtenBytes != expectedBytes) {
    storageRemove(tempPath.c_str());
    return false;
  }

  File verify = storageOpen(tempPath.c_str(), FILE_READ);
  if (!verify) {
    storageRemove(tempPath.c_str());
    return false;
  }
  const size_t storedBytes = verify.size();
  verify.close();
  if (storedBytes != expectedBytes) {
    storageRemove(tempPath.c_str());
    return false;
  }

  const bool hadOriginal = storageExists(finalPath.c_str());
  if (hadOriginal) {
    storageRemove(backupPath.c_str());
    if (!storageRename(finalPath.c_str(), backupPath.c_str())) {
      storageRemove(tempPath.c_str());
      return false;
    }
  }

  if (!storageRename(tempPath.c_str(), finalPath.c_str())) {
    if (hadOriginal) storageRename(backupPath.c_str(), finalPath.c_str());
    storageRemove(tempPath.c_str());
    return false;
  }

  if (hadOriginal) storageRemove(backupPath.c_str());
  return true;
#endif
}

void applyConfigAfterLoad() {
  configOkState = loadConfig();
  timeConfigured = false;
  applyDisplaySettings();
  if (!weatherConfigured()) {
    clearWeatherData();
  } else {
    fetchWeatherData();
  }
#if MMDVM_ENABLE_AUTOBAHN_TRAFFIC
  resetTrafficState(cfg.trafficEnabled ? 1000UL : TRAFFIC_INITIAL_FETCH_DELAY_MS);
#endif
  if (!hamqslConfigured()) {
    clearHamqslData();
  } else {
    fetchHamqslData();
  }
  if (screenMirrorFeatureEnabled()) screenMirrorBeginIfNeeded();
  else screenMirrorStop();
  if (!aprsFeatureEnabled()) {
    resetAprsState();
  }
  if (cfg.radioIdLookupEnabled && heardCount > 0) {
    applyRadioIdCacheToActiveData();
    if (heardCount > 0) liveRecord = heardList[0];
    requestRedraw();
  }
  noteUserInteraction(false);
  lastLiveActiveState = isLiveActive();
  pendingConfigApply = true;
  pendingConfigApplyAt = millis() + 350;
}

bool applyConfigFromFile(const char* path, String* errMsg) {
  File in = storageOpen(path, FILE_READ);
  if (!in) {
    if (errMsg) *errMsg = "Uploaded config could not be opened.";
    return false;
  }

  DynamicJsonDocument doc(CONFIG_JSON_DOC_CAPACITY);
  DeserializationError err = deserializeJson(doc, in);
  in.close();

  if (err) {
    if (errMsg) *errMsg = "JSON parse failed: " + String(err.c_str());
    return false;
  }

  if (!doc.is<JsonObject>()) {
    if (errMsg) *errMsg = "Config file must contain a JSON object.";
    return false;
  }

  String rawBackend = String(doc["backend"] | "");
  String backend = canonicalBackendValue(rawBackend);
  String rawBackendLower = trimSafe(rawBackend);
  rawBackendLower.toLowerCase();
  if (!backend.length() && rawBackendLower.indexOf("svxlink") >= 0) {
    backend = "Pi-Star";
    doc["svxlink_enabled"] = true;
    doc["svxlink_source"] = (rawBackendLower.indexOf("api") >= 0) ? "api" : "url";
  }
  String mmdvmHost = trimSafe(String(doc["pistar_host"] | ""));
  bool backendOk = backend.length() > 0;
  bool wifiOk = configDocumentHasUsableWifiProfile(doc);
  bool hostOk = mmdvmHost.length() > 0;
  if (backendOk) doc["backend"] = backend;
  if (!backendOk || !wifiOk || !hostOk) {
    if (errMsg) *errMsg = "Config is missing required fields (backend, wifi_ssid or wifi_profiles, and pistar_host).";

    return false;
  }

  if (!persistConfigDocument(doc, CONFIG_FILE)) {
    if (errMsg) *errMsg = "Imported config could not be saved.";
    return false;
  }

  applyConfigAfterLoad();
  return true;
}

bool saveConfigToFile(bool preserveWifiFromDisk = false) {
  DynamicJsonDocument doc(CONFIG_JSON_DOC_CAPACITY);

#if !DISPLAY_BACKEND_IS_DESKTOP
  const bool hadExistingConfig = storageExists(CONFIG_FILE);
  bool loadedExistingConfig = false;
  if (hadExistingConfig) {
    File existing = storageOpen(CONFIG_FILE, FILE_READ);
    if (existing) {
      DeserializationError mergeErr = deserializeJson(doc, existing);
      existing.close();
      loadedExistingConfig = !mergeErr && doc.is<JsonObject>() && !doc.overflowed();
      if (!loadedExistingConfig) doc.clear();
    }
  }
  if (preserveWifiFromDisk && hadExistingConfig && !loadedExistingConfig) return false;
#endif

#if DISPLAY_BACKEND_IS_DESKTOP
  syncLegacyWifiFieldsFromProfiles();
#else
  if (!preserveWifiFromDisk) syncLegacyWifiFieldsFromProfiles();
#endif
#if !DISPLAY_BACKEND_IS_DESKTOP
  if (!preserveWifiFromDisk) {
    doc.remove("wifi");
    doc.remove("wifi_profiles");
  }
  doc.remove("quick_actions");
  doc.remove("svxlink_actions");
  doc.remove("dvswitch_actions");
  doc.remove("theme");
#endif
  doc["backend"] = cfg.backend;
#if DISPLAY_BACKEND_IS_DESKTOP
  doc["wifi_ssid"] = cfg.wifiSsid;
  doc["wifi_pass"] = cfg.wifiPass;
  writeWifiProfilesToJson(doc);
#else
  if (!preserveWifiFromDisk) {
    doc["wifi_ssid"] = cfg.wifiSsid;
    doc["wifi_pass"] = cfg.wifiPass;
    writeWifiProfilesToJson(doc);
  }
#endif
  doc["pistar_host"] = cfg.pistarHost;
  doc["dvswitch_enabled"] = cfg.dvswitchEnabled;
  doc["dvswitch_host"] = cfg.dvswitchHost;
  doc["dvswitch_last_heard_path"] = cfg.dvswitchLastHeardPath;
  doc["dvswitch_status_path"] = cfg.dvswitchStatusPath;
  doc["svxlink_enabled"] = cfg.svxlinkEnabled;
  doc["svxlink_dashboard"] = cfg.svxlinkDashboard;
  doc["svxlink_dc9vq_host"] = cfg.svxlinkDc9vqHost;
  doc["svxlink_dl3el_host"] = cfg.svxlinkDl3elHost;
  doc["svxlink_source"] = cfg.svxlinkSource;
  doc["svxlink_host"] = cfg.svxlinkHost;
  doc["svxlink_api_path"] = cfg.svxlinkApiPath;
  doc["svxlink_api_token"] = cfg.svxlinkApiToken;
  doc["frn_enabled"] = cfg.frnEnabled;
  doc["frn_server"] = cfg.frnServer;
  doc["frn_port"] = cfg.frnPort;
  doc["frn_net"] = cfg.frnNet;
  doc["frn_email"] = cfg.frnEmail;
  doc["frn_password"] = cfg.frnPassword;
  doc["frn_callsign_user"] = cfg.frnCallsignUser;
  doc["frn_country"] = cfg.frnCountry;
  doc["frn_city"] = cfg.frnCity;
  doc["frn_description"] = cfg.frnDescription;
  doc["aprs_enabled"] = cfg.aprsEnabled;
  doc["aprs_api_key"] = cfg.aprsApiKey;
  doc["aprs_refresh_minutes"] = cfg.aprsRefreshMinutes;
  doc["aprs_range_km"] = cfg.aprsRangeKm;
  doc["aprs_center_lat"] = cfg.aprsCenterLat;
  doc["aprs_center_lon"] = cfg.aprsCenterLon;
  doc["start_page_after_boot"] = normalizedStartPageAfterBoot(false);
  doc["device_callsign"] = cfg.deviceCallsign;
  doc["theme_color"] = cfg.themeColor;
  doc["refresh_ms"] = cfg.refreshMs;
  doc["callsign_hold_ms"] = cfg.callsignHoldMs;
  doc["scrolling_text_enabled"] = cfg.scrollingTextEnabled;
  doc["api_utc_to_local_time"] = cfg.apiUtcToLocalTime;
  doc["timezone_tz"] = cfg.timezoneTz;
  doc["brightness"] = cfg.brightness;
  doc["flip_screen"] = cfg.flipScreen;
  doc["desktop_cursor_visible"] = cfg.desktopCursorVisible;
  doc["screensaver_enabled"] = cfg.screensaverEnabled;
  doc["wx_screensaver_enabled"] = cfg.wxscreensaverEnabled; /* DL3EL */
  doc["screensaver_timeout_ms"] = cfg.screensaverTimeoutMs;
  doc["screensaver_dim_brightness"] = cfg.screensaverDimBrightness;
  doc["weather_enabled"] = cfg.weatherEnabled;
  doc["weather_refresh_minutes"] = cfg.weatherRefreshMinutes;
  doc["weather_lat"] = cfg.weatherLat;
  doc["weather_lon"] = cfg.weatherLon;
  doc["weather_api_key"] = cfg.weatherApiKey;
#if MMDVM_ENABLE_AUTOBAHN_TRAFFIC
  doc["traffic_enabled"] = cfg.trafficEnabled;
  doc["traffic_refresh_minutes"] = cfg.trafficRefreshMinutes;
  doc["traffic_radius_km"] = cfg.trafficRadiusKm;
  doc["traffic_location_source"] = cfg.trafficLocationSource;
  doc["traffic_lat"] = cfg.trafficLat;
  doc["traffic_lon"] = cfg.trafficLon;
  doc["traffic_roads"] = cfg.trafficRoads;
#endif
  doc["hamqsl_enabled"] = cfg.hamqslEnabled;
  doc["hamqsl_refresh_minutes"] = cfg.hamqslRefreshMinutes;
  doc["hamqsl_url"] = cfg.hamqslUrl;
  doc["screen_mirror_enabled"] = cfg.screenMirrorEnabled;
  doc["screen_mirror_port"] = cfg.screenMirrorPort;
  doc["screen_mirror_frame_width"] = cfg.screenMirrorFrameWidth;
  doc["screen_mirror_frame_height"] = cfg.screenMirrorFrameHeight;
  doc["screen_mirror_max_jpeg_kb"] = cfg.screenMirrorMaxJpegKb;
  doc["screen_mirror_refresh_ms"] = cfg.screenMirrorRefreshMs;
  doc["adsb_enabled"] = cfg.adsbEnabled;
  doc["adsb_host"] = cfg.adsbHost;
  doc["adsb_path"] = cfg.adsbPath;
  doc["adsb_refresh_seconds"] = cfg.adsbRefreshSeconds;
  doc["adsb_range_km"] = cfg.adsbRangeKm;
  doc["adsb_center_lat"] = cfg.adsbCenterLat;
  doc["adsb_center_lon"] = cfg.adsbCenterLon;
  doc["katwarn_enabled"] = cfg.katwarnEnabled;
  doc["katwarn_location_id"] = cfg.katwarnLocationId;
  doc["nina_dashboard_base_url"] = cfg.ninaDashboardBaseUrl;
  doc["meteoalarm_enabled"] = cfg.meteoalarmEnabled;
  doc["meteoalarm_feed"] = cfg.meteoalarmFeed;
  doc["meteoalarm_atom_base_url"] = cfg.meteoalarmAtomBaseUrl;
  doc["meteoalarm_mode"] = cfg.meteoalarmMode;
  doc["meteoalarm_country_code"] = cfg.meteoalarmCountryCode;
  doc["meteoalarm_edr_base_url"] = cfg.meteoalarmEdrBaseUrl;
  doc["meteoalarm_edr_query"] = cfg.meteoalarmEdrQuery;
  doc["meteoalarm_api_token"] = cfg.meteoalarmApiToken;
  doc["meteoalarm_filter_by_coordinates"] = cfg.meteoalarmFilterByCoordinates;
  doc["noaa_enabled"] = cfg.noaaEnabled;
  doc["noaa_zone"] = cfg.noaaZone;
  doc["noaa_alerts_base_url"] = cfg.noaaAlertsBaseUrl;
  doc["alert_refresh_minutes"] = cfg.alertRefreshMinutes;
  doc["radioid_lookup_enabled"] = cfg.radioIdLookupEnabled;
  doc["radioid_users_api_base"] = cfg.radioIdUsersApiBase;
  doc["target_list_lookup_enabled"] = cfg.targetListLookupEnabled;
  doc["target_list_base_url"] = cfg.targetListBaseUrl;
  doc["target_list_dmr_url"] = cfg.targetListDmrUrl;
  doc["target_list_dstar_url"] = cfg.targetListDstarUrl;
  doc["target_list_ysf_url"] = cfg.targetListYsfUrl;
  doc["target_list_p25_url"] = cfg.targetListP25Url;
  doc["target_list_nxdn_url"] = cfg.targetListNxdnUrl;
  doc["touch_mode_ssh_enabled"] = cfg.touchModeSshEnabled;
  doc["pistar_ssh_user"] = cfg.pistarSshUser;
  doc["pistar_ssh_pass"] = cfg.pistarSshPass;
  doc["pistar_ssh_port"] = cfg.pistarSshPort;
  doc["svxlink_ssh_enabled"] = cfg.svxlinkSshEnabled;
  doc["svxlink_ssh_user"] = cfg.svxlinkSshUser;
  doc["svxlink_ssh_pass"] = cfg.svxlinkSshPass;
  doc["svxlink_ssh_port"] = cfg.svxlinkSshPort;
  doc["dvswitch_ssh_enabled"] = cfg.dvswitchSshEnabled;
  doc["dvswitch_ssh_user"] = cfg.dvswitchSshUser;
  doc["dvswitch_ssh_pass"] = cfg.dvswitchSshPass;
  doc["dvswitch_ssh_port"] = cfg.dvswitchSshPort;
  doc["dvswitch_switch_script"] = cfg.dvswitchSwitchScript;
  JsonArray qa = doc.createNestedArray("quick_actions");
  for (uint8_t i = 0; i < QUICK_ACTION_SLOT_COUNT; i++) {
    JsonObject item = qa.createNestedObject();
    item["enabled"] = cfg.quickActions[i].enabled;
    item["use_sudo"] = cfg.quickActions[i].useSudo;
    item["label"] = cfg.quickActions[i].label;
    item["command"] = cfg.quickActions[i].command;
  }
  JsonArray sva = doc.createNestedArray("svxlink_actions");
  for (uint8_t i = 0; i < SVXLINK_ACTION_SLOT_COUNT; i++) {
    JsonObject item = sva.createNestedObject();
    item["enabled"] = cfg.svxlinkActions[i].enabled;
    item["use_sudo"] = cfg.svxlinkActions[i].useSudo;
    item["label"] = cfg.svxlinkActions[i].label;
    item["command"] = cfg.svxlinkActions[i].command;
  }

  JsonArray dva = doc.createNestedArray("dvswitch_actions");
  for (uint8_t i = 0; i < DVSWITCH_ACTION_SLOT_COUNT; i++) {
    JsonObject item = dva.createNestedObject();
    item["enabled"] = cfg.dvswitchActions[i].enabled; item["use_sudo"] = cfg.dvswitchActions[i].useSudo;
    item["label"] = cfg.dvswitchActions[i].label; item["command"] = cfg.dvswitchActions[i].command;
  }

  JsonObject th = doc.createNestedObject("theme");

  th["bg"] = color565ToHex(theme.bg);
  th["panel"] = color565ToHex(theme.panel);
  th["panel2"] = color565ToHex(theme.panel2);
  th["border"] = color565ToHex(theme.border);
  th["text"] = color565ToHex(theme.text);
  th["subtext"] = color565ToHex(theme.subtext);
  th["accent"] = color565ToHex(theme.accent);
  th["good"] = color565ToHex(theme.good);
  th["warn"] = color565ToHex(theme.warn);
  th["bad"] = color565ToHex(theme.bad);
  th["live"] = color565ToHex(theme.live);
  th["rx"] = color565ToHex(theme.rx);
  th["tx"] = color565ToHex(theme.tx);
  th["tabIdle"] = color565ToHex(theme.tabIdle);
  th["tabActive"] = color565ToHex(theme.tabActive);

  return persistConfigDocument(doc, CONFIG_FILE);
}

bool saveDefaultConfig() {
  DynamicJsonDocument doc(CONFIG_JSON_DOC_CAPACITY);

  doc["backend"] = "Pi-Star";
  doc["wifi_ssid"] = "";
  doc["wifi_pass"] = "";
  doc["wifi_retries_per_profile"] = WIFI_PROFILE_RETRY_COUNT_DEFAULT;
  doc.createNestedArray("wifi_profiles");
  doc["pistar_host"] = "192.168.1.50";
  doc["svxlink_enabled"] = false;
  doc["svxlink_dashboard"] = "legacy";
  doc["svxlink_dc9vq_host"] = "";
  doc["svxlink_dl3el_host"] = "";
  doc["svxlink_source"] = "url";
  doc["svxlink_host"] = "192.168.1.60";
  doc["svxlink_api_path"] = "/index.php";
  doc["svxlink_api_token"] = "";
  doc["frn_enabled"] = false;
  doc["frn_server"] = "";
  doc["frn_port"] = 10024;
  doc["frn_net"] = "";
  doc["frn_email"] = "";
  doc["frn_password"] = "";
  doc["frn_callsign_user"] = "";
  doc["frn_country"] = "";
  doc["frn_city"] = "";
  doc["frn_description"] = "MMDVM Display monitor";
  doc["aprs_enabled"] = false;
  doc["aprs_api_key"] = "";
  doc["aprs_refresh_minutes"] = APRS_REFRESH_MINUTES_DEFAULT;
  doc["aprs_range_km"] = APRS_RANGE_KM_DEFAULT;
  doc["aprs_center_lat"] = "";
  doc["aprs_center_lon"] = "";
  doc["start_page_after_boot"] = "mmdvm_live";
  doc["device_callsign"] = "13MAD86";
  doc["theme_color"] = "#35C2FF";
  doc["refresh_ms"] = 1500;
  doc["callsign_hold_ms"] = 12000;
  doc["scrolling_text_enabled"] = true;
  doc["api_utc_to_local_time"] = true;
  doc["timezone_tz"] = DEFAULT_TZ_RULE;
  doc["brightness"] = 220;
  doc["flip_screen"] = false;
  doc["desktop_cursor_visible"] = false;
  doc["screensaver_enabled"] = true;
  doc["wx_screensaver_enabled"] = false; /* DL3EL */
  doc["screensaver_timeout_ms"] = 60000;
  doc["screensaver_dim_brightness"] = 20;
  doc["weather_enabled"] = false;
  doc["weather_refresh_minutes"] = 10;
  doc["weather_lat"] = "";
  doc["weather_lon"] = "";
  doc["weather_api_key"] = "";
#if MMDVM_ENABLE_AUTOBAHN_TRAFFIC
  doc["traffic_enabled"] = false;
  doc["traffic_refresh_minutes"] = TRAFFIC_REFRESH_MINUTES_DEFAULT;
  doc["traffic_radius_km"] = TRAFFIC_RADIUS_KM_DEFAULT;
  doc["traffic_location_source"] = "auto";
  doc["traffic_lat"] = "";
  doc["traffic_lon"] = "";
  doc["traffic_roads"] = TRAFFIC_DEFAULT_ROADS;
#endif
  doc["hamqsl_enabled"] = false;
  doc["hamqsl_refresh_minutes"] = HAMQSL_REFRESH_MINUTES_DEFAULT;
  doc["hamqsl_url"] = HAMQSL_SOLAR_XML_URL_DEFAULT;
  doc["screen_mirror_enabled"] = false;
  doc["screen_mirror_port"] = SCREEN_MIRROR_PORT_DEFAULT;
  doc["screen_mirror_frame_width"] = SCREEN_MIRROR_FRAME_WIDTH_DEFAULT;
  doc["screen_mirror_frame_height"] = SCREEN_MIRROR_FRAME_HEIGHT_DEFAULT;
  doc["screen_mirror_max_jpeg_kb"] = SCREEN_MIRROR_MAX_JPEG_KB_DEFAULT;
  doc["screen_mirror_refresh_ms"] = SCREEN_MIRROR_REFRESH_MS_DEFAULT;
  doc["adsb_enabled"] = false;
  doc["adsb_host"] = "";
  doc["adsb_path"] = ADSB_AIRCRAFT_PATH_DEFAULT;
  doc["adsb_refresh_seconds"] = ADSB_REFRESH_SECONDS_DEFAULT;
  doc["adsb_range_km"] = ADSB_RANGE_KM_DEFAULT;
  doc["adsb_center_lat"] = "";
  doc["adsb_center_lon"] = "";
  doc["katwarn_enabled"] = false;
  doc["katwarn_location_id"] = "";
  doc["nina_dashboard_base_url"] = NINA_DASHBOARD_BASE_URL_DEFAULT;
  doc["meteoalarm_enabled"] = false;
  doc["meteoalarm_feed"] = "germany";
  doc["meteoalarm_atom_base_url"] = METEOALARM_ATOM_BASE_URL_DEFAULT;
  doc["meteoalarm_mode"] = "edr";
  doc["meteoalarm_country_code"] = "DE";
  doc["meteoalarm_edr_base_url"] = METEOALARM_EDR_LOCATIONS_BASE_URL_DEFAULT;
  doc["meteoalarm_edr_query"] = METEOALARM_EDR_QUERY_DEFAULT;
  doc["meteoalarm_api_token"] = "";
  doc["meteoalarm_filter_by_coordinates"] = true;
  doc["noaa_enabled"] = false;
  doc["noaa_zone"] = "";
  doc["noaa_alerts_base_url"] = NOAA_ALERTS_BASE_URL_DEFAULT;
  doc["alert_refresh_minutes"] = ALERT_REFRESH_MINUTES_DEFAULT;
  doc["radioid_lookup_enabled"] = true;
  doc["radioid_users_api_base"] = RADIOID_USERS_API_BASE_DEFAULT;
  doc["target_list_lookup_enabled"] = true;
  doc["target_list_base_url"] = TARGET_LIST_BASE_URL_DEFAULT;
  doc["target_list_dmr_url"] = "";
  doc["target_list_dstar_url"] = "";
  doc["target_list_ysf_url"] = "";
  doc["target_list_p25_url"] = "";
  doc["target_list_nxdn_url"] = "";
  doc["touch_mode_ssh_enabled"] = false;
  doc["pistar_ssh_user"] = "pi-star";
  doc["pistar_ssh_pass"] = "";
  doc["pistar_ssh_port"] = 22;
  doc["svxlink_ssh_enabled"] = false;
  doc["svxlink_ssh_user"] = "svxlink";
  doc["svxlink_ssh_pass"] = "";
  doc["svxlink_ssh_port"] = 22;
  doc["dvswitch_ssh_enabled"] = false;
  doc["dvswitch_ssh_user"] = "root";
  doc["dvswitch_ssh_pass"] = "";
  doc["dvswitch_ssh_port"] = 22;
  doc["dvswitch_switch_script"] = "/opt/MMDVM_Bridge/dvswitch.sh";
  JsonArray qa = doc.createNestedArray("quick_actions");
  for (uint8_t i = 0; i < QUICK_ACTION_SLOT_COUNT; i++) {
    JsonObject item = qa.createNestedObject();
    item["enabled"] = false;
    item["use_sudo"] = false;
    item["label"] = i == 0 ? "DMR TG91" : (i == 1 ? "DMR TG263" : (i == 2 ? "REF001C" : "Disconnect"));
    item["command"] = "";
  }
  JsonArray sva = doc.createNestedArray("svxlink_actions");
  for (uint8_t i = 0; i < SVXLINK_ACTION_SLOT_COUNT; i++) {
    JsonObject item = sva.createNestedObject();
    item["enabled"] = false;
    item["use_sudo"] = false;
    item["label"] = i == 0 ? "DTMF 1" : (i == 1 ? "DTMF 2" : (i == 2 ? "DTMF 3" : "Disconnect"));
    item["command"] = "";
  }
  JsonArray dva = doc.createNestedArray("dvswitch_actions");
  for (uint8_t i = 0; i < DVSWITCH_ACTION_SLOT_COUNT; i++) {
    JsonObject item = dva.createNestedObject();
    item["enabled"] = false; item["use_sudo"] = true; item["label"] = ""; item["command"] = "";
  }

  JsonObject th = doc.createNestedObject("theme");
  th["bg"] = "#000000";
  th["panel"] = "#1C1C1C";
  th["panel2"] = "#2A2A2A";
  th["border"] = "#666666";
  th["text"] = "#FFFFFF";
  th["subtext"] = "#C0C0C0";
  th["accent"] = "#00FFFF";
  th["good"] = "#00FF00";
  th["warn"] = "#FFFF00";
  th["bad"] = "#FF0000";
  th["live"] = "#FFA500";
  th["rx"] = "#00FF00";
  th["tx"] = "#0080FF";
  th["tabIdle"] = "#406070";
  th["tabActive"] = "#008080";

  return persistConfigDocument(doc, CONFIG_FILE);
}

bool configLooksValid() {
  bool backendOk = isValidBackendValue(cfg.backend);
  bool hostOk = cfg.pistarHost.length() > 0;
  return hasConfiguredWifiProfiles() && hostOk && backendOk;
}


#if DISPLAY_BACKEND_IS_DESKTOP
static size_t desktopJsonSkipWs(const std::string& s, size_t i) {
  while (i < s.size() && (s[i] == ' ' || s[i] == '\t' || s[i] == '\r' || s[i] == '\n')) ++i;
  return i;
}

static bool desktopJsonReadStringAt(const std::string& s, size_t i, String& out, size_t* endOut = nullptr) {
  if (i >= s.size() || s[i] != '"') return false;
  std::string v;
  ++i;
  while (i < s.size()) {
    char c = s[i++];
    if (c == '"') {
      out = String(v);
      if (endOut) *endOut = i;
      return true;
    }
    if (c == '\\' && i < s.size()) {
      char e = s[i++];
      switch (e) {
        case '"': v.push_back('"'); break;
        case '\\': v.push_back('\\'); break;
        case '/': v.push_back('/'); break;
        case 'b': v.push_back('\b'); break;
        case 'f': v.push_back('\f'); break;
        case 'n': v.push_back('\n'); break;
        case 'r': v.push_back('\r'); break;
        case 't': v.push_back('\t'); break;
        case 'u':
          if (!desktopJsonAppendUnicodeEscape(s, i, v)) v.push_back('?');
          break;
        default:
          v.push_back(e);
          break;
      }
    } else {
      v.push_back(c);
    }
  }
  return false;
}

static size_t desktopJsonFindValue(const std::string& json, const char* key, size_t from = 0) {
  std::string pat = std::string("\"") + key + "\"";
  size_t p = json.find(pat, from);
  if (p == std::string::npos) return std::string::npos;
  p = json.find(':', p + pat.size());
  if (p == std::string::npos) return std::string::npos;
  return desktopJsonSkipWs(json, p + 1);
}

static bool desktopJsonGetString(const std::string& json, const char* key, String& out) {
  size_t p = desktopJsonFindValue(json, key);
  if (p == std::string::npos) return false;
  return desktopJsonReadStringAt(json, p, out);
}

static bool desktopJsonGetBool(const std::string& json, const char* key, bool& out) {
  size_t p = desktopJsonFindValue(json, key);
  if (p == std::string::npos) return false;
  if (json.compare(p, 4, "true") == 0) { out = true; return true; }
  if (json.compare(p, 5, "false") == 0) { out = false; return true; }
  return false;
}

static bool desktopJsonGetLong(const std::string& json, const char* key, long& out) {
  size_t p = desktopJsonFindValue(json, key);
  if (p == std::string::npos) return false;
  char* endp = nullptr;
  long v = std::strtol(json.c_str() + p, &endp, 10);
  if (endp == json.c_str() + p) return false;
  out = v;
  return true;
}

static bool desktopJsonGetObject(const std::string& json, const char* key, std::string& out) {
  size_t p = desktopJsonFindValue(json, key);
  if (p == std::string::npos || p >= json.size() || json[p] != '{') return false;
  size_t start = p;
  int depth = 0;
  bool inStr = false;
  bool esc = false;
  for (; p < json.size(); ++p) {
    char c = json[p];
    if (inStr) {
      if (esc) esc = false;
      else if (c == '\\') esc = true;
      else if (c == '"') inStr = false;
      continue;
    }
    if (c == '"') inStr = true;
    else if (c == '{') ++depth;
    else if (c == '}') {
      --depth;
      if (depth == 0) {
        out = json.substr(start, p - start + 1);
        return true;
      }
    }
  }
  return false;
}

static bool desktopJsonGetArray(const std::string& json, const char* key, std::string& out) {
  size_t p = desktopJsonFindValue(json, key);
  if (p == std::string::npos || p >= json.size() || json[p] != '[') return false;
  size_t start = p;
  int depth = 0;
  bool inStr = false;
  bool esc = false;
  for (; p < json.size(); ++p) {
    char c = json[p];
    if (inStr) {
      if (esc) esc = false;
      else if (c == '\\') esc = true;
      else if (c == '"') inStr = false;
      continue;
    }
    if (c == '"') inStr = true;
    else if (c == '[') ++depth;
    else if (c == ']') {
      --depth;
      if (depth == 0) {
        out = json.substr(start, p - start + 1);
        return true;
      }
    }
  }
  return false;
}

static void desktopParseActionArray(const std::string& json, const char* key, QuickActionSlotConfig* slots, uint8_t count) {
  std::string arr;
  if (!desktopJsonGetArray(json, key, arr)) return;
  size_t p = 0;
  uint8_t idx = 0;
  while (idx < count && p < arr.size()) {
    size_t objStart = arr.find('{', p);
    if (objStart == std::string::npos) break;
    int depth = 0;
    bool inStr = false;
    bool esc = false;
    size_t objEnd = std::string::npos;
    for (size_t i = objStart; i < arr.size(); ++i) {
      char c = arr[i];
      if (inStr) {
        if (esc) esc = false;
        else if (c == '\\') esc = true;
        else if (c == '"') inStr = false;
        continue;
      }
      if (c == '"') inStr = true;
      else if (c == '{') ++depth;
      else if (c == '}') {
        --depth;
        if (depth == 0) { objEnd = i; break; }
      }
    }
    if (objEnd == std::string::npos) break;
    std::string obj = arr.substr(objStart, objEnd - objStart + 1);
    bool b = false;
    String v;
    if (desktopJsonGetBool(obj, "enabled", b)) slots[idx].enabled = b;
    if (desktopJsonGetBool(obj, "use_sudo", b)) slots[idx].useSudo = b;
    if (desktopJsonGetString(obj, "label", v)) slots[idx].label = v;
    if (desktopJsonGetString(obj, "command", v)) slots[idx].command = v;
    ++idx;
    p = objEnd + 1;
  }
}

static void desktopLoadThemeOverrides(const std::string& json) {
  std::string themeJson;
  if (!desktopJsonGetObject(json, "theme", themeJson)) return;
  String s;
  uint16_t c;
#define DESKTOP_THEME_COLOR(KEY, FIELD) \
  do { if (desktopJsonGetString(themeJson, KEY, s) && parseHexColor(s, c)) theme.FIELD = c; } while (0)
  DESKTOP_THEME_COLOR("bg", bg);
  DESKTOP_THEME_COLOR("panel", panel);
  DESKTOP_THEME_COLOR("panel2", panel2);
  DESKTOP_THEME_COLOR("border", border);
  DESKTOP_THEME_COLOR("text", text);
  DESKTOP_THEME_COLOR("subtext", subtext);
  DESKTOP_THEME_COLOR("accent", accent);
  DESKTOP_THEME_COLOR("good", good);
  DESKTOP_THEME_COLOR("warn", warn);
  DESKTOP_THEME_COLOR("bad", bad);
  DESKTOP_THEME_COLOR("live", live);
  DESKTOP_THEME_COLOR("rx", rx);
  DESKTOP_THEME_COLOR("tx", tx);
  DESKTOP_THEME_COLOR("tabIdle", tabIdle);
  DESKTOP_THEME_COLOR("tabActive", tabActive);
#undef DESKTOP_THEME_COLOR
}

static void desktopApplyJsonString(const std::string& json, const char* key, String& field) {
  String v;
  if (desktopJsonGetString(json, key, v)) field = v;
}
static void desktopApplyJsonBool(const std::string& json, const char* key, bool& field) {
  bool v;
  if (desktopJsonGetBool(json, key, v)) field = v;
}
static void desktopApplyJsonU8(const std::string& json, const char* key, uint8_t& field) {
  long v;
  if (desktopJsonGetLong(json, key, v)) field = (uint8_t)constrain(v, 0L, 255L);
}
static void desktopApplyJsonU16(const std::string& json, const char* key, uint16_t& field) {
  long v;
  if (desktopJsonGetLong(json, key, v)) field = (uint16_t)constrain(v, 0L, 65535L);
}
static void desktopApplyJsonU32(const std::string& json, const char* key, uint32_t& field) {
  long v;
  if (desktopJsonGetLong(json, key, v) && v >= 0) field = (uint32_t)v;
}

static void desktopFinalizeLoadedConfig() {
  syncLegacyWifiFieldsFromProfiles();
  cfg.wifiRetriesPerProfile = effectiveWifiRetriesPerProfile();

  cfg.pistarHost = trimSafe(cfg.pistarHost);
  cfg.dvswitchHost = trimSafe(cfg.dvswitchHost);
  cfg.dvswitchLastHeardPath = ensureLeadingSlash(cfg.dvswitchLastHeardPath);
  cfg.dvswitchStatusPath = ensureLeadingSlash(cfg.dvswitchStatusPath);
  cfg.svxlinkSource = canonicalSvxlinkSourceValue(cfg.svxlinkSource);
  if (!cfg.svxlinkSource.length()) cfg.svxlinkSource = "url";
  cfg.svxlinkDashboard = canonicalSvxlinkDashboard(cfg.svxlinkDashboard);
  cfg.svxlinkDc9vqHost = trimSafe(cfg.svxlinkDc9vqHost);
  cfg.svxlinkDl3elHost = trimSafe(cfg.svxlinkDl3elHost);
  cfg.svxlinkHost = trimSafe(cfg.svxlinkHost);
  cfg.svxlinkApiPath = normalizedSvxlinkPathForBackend(cfg.svxlinkApiPath);
  cfg.svxlinkApiToken = trimSafe(cfg.svxlinkApiToken);
  cfg.frnServer = trimSafe(cfg.frnServer);
  cfg.frnPort = constrain(cfg.frnPort, 1, 65535);
  cfg.frnNet = trimSafe(cfg.frnNet);
  cfg.frnEmail = trimSafe(cfg.frnEmail);
  cfg.frnCallsignUser = trimSafe(cfg.frnCallsignUser);
  cfg.frnCountry = trimSafe(cfg.frnCountry);
  cfg.frnCity = trimSafe(cfg.frnCity);
  cfg.frnDescription = trimSafe(cfg.frnDescription);
  if (!cfg.frnDescription.length()) cfg.frnDescription = "MMDVM Display monitor";
  cfg.aprsApiKey = trimSafe(cfg.aprsApiKey);
  cfg.aprsRefreshMinutes = constrain(cfg.aprsRefreshMinutes, APRS_REFRESH_MINUTES_MIN, APRS_REFRESH_MINUTES_MAX);
  cfg.aprsRangeKm = constrain(cfg.aprsRangeKm, APRS_RANGE_KM_MIN, APRS_RANGE_KM_MAX);
  cfg.aprsCenterLat = trimSafe(cfg.aprsCenterLat);
  cfg.aprsCenterLon = trimSafe(cfg.aprsCenterLon);
  cfg.startPageAfterBoot = normalizedStartPageAfterBoot(false);
  cfg.deviceCallsign = trimSafe(cfg.deviceCallsign);
  cfg.timezoneTz = trimSafe(cfg.timezoneTz);
  if (!cfg.timezoneTz.length()) cfg.timezoneTz = String(DEFAULT_TZ_RULE);
  cfg.themeColor = trimSafe(cfg.themeColor);
  cfg.weatherLat = trimSafe(cfg.weatherLat);
  cfg.weatherLon = trimSafe(cfg.weatherLon);
  cfg.weatherApiKey = trimSafe(cfg.weatherApiKey);
#if MMDVM_ENABLE_AUTOBAHN_TRAFFIC
  cfg.trafficRefreshMinutes = constrain(cfg.trafficRefreshMinutes, TRAFFIC_REFRESH_MINUTES_MIN, TRAFFIC_REFRESH_MINUTES_MAX);
  cfg.trafficRadiusKm = constrain(cfg.trafficRadiusKm, TRAFFIC_RADIUS_KM_MIN, TRAFFIC_RADIUS_KM_MAX);
  cfg.trafficLocationSource = canonicalTrafficLocationSource(cfg.trafficLocationSource);
  cfg.trafficLat = trimSafe(cfg.trafficLat);
  cfg.trafficLon = trimSafe(cfg.trafficLon);
  cfg.trafficRoads = trimSafe(cfg.trafficRoads);
  if (!cfg.trafficRoads.length()) cfg.trafficRoads = String(TRAFFIC_DEFAULT_ROADS);
#endif
  cfg.hamqslUrl = trimSafe(cfg.hamqslUrl);
  if (!cfg.hamqslUrl.length()) cfg.hamqslUrl = String(HAMQSL_SOLAR_XML_URL_DEFAULT);
  cfg.screenMirrorPort = constrain(cfg.screenMirrorPort, SCREEN_MIRROR_PORT_MIN, SCREEN_MIRROR_PORT_MAX);
  if (cfg.screenMirrorPort == 80) cfg.screenMirrorPort = SCREEN_MIRROR_PORT_DEFAULT;
  cfg.screenMirrorFrameWidth = constrain(cfg.screenMirrorFrameWidth, SCREEN_MIRROR_FRAME_WIDTH_MIN, SCREEN_MIRROR_FRAME_WIDTH_MAX);
  cfg.screenMirrorFrameHeight = constrain(cfg.screenMirrorFrameHeight, SCREEN_MIRROR_FRAME_HEIGHT_MIN, SCREEN_MIRROR_FRAME_HEIGHT_MAX);
  cfg.screenMirrorMaxJpegKb = constrain(cfg.screenMirrorMaxJpegKb, SCREEN_MIRROR_MAX_JPEG_KB_MIN, SCREEN_MIRROR_MAX_JPEG_KB_MAX);
  cfg.screenMirrorRefreshMs = constrain(cfg.screenMirrorRefreshMs, SCREEN_MIRROR_REFRESH_MS_MIN, SCREEN_MIRROR_REFRESH_MS_MAX);
  cfg.adsbHost = trimSafe(cfg.adsbHost);
  cfg.adsbPath = adsbNormalizePath(cfg.adsbPath);
  cfg.adsbRefreshSeconds = constrain(cfg.adsbRefreshSeconds, ADSB_REFRESH_SECONDS_MIN, ADSB_REFRESH_SECONDS_MAX);
  cfg.adsbRangeKm = constrain(cfg.adsbRangeKm, ADSB_RANGE_KM_MIN, ADSB_RANGE_KM_MAX);
  cfg.adsbCenterLat = trimSafe(cfg.adsbCenterLat);
  cfg.adsbCenterLon = trimSafe(cfg.adsbCenterLon);
  cfg.katwarnLocationId = trimSafe(cfg.katwarnLocationId);
  cfg.ninaDashboardBaseUrl = trimSafe(cfg.ninaDashboardBaseUrl);
  if (!cfg.ninaDashboardBaseUrl.length()) cfg.ninaDashboardBaseUrl = String(NINA_DASHBOARD_BASE_URL_DEFAULT);
  cfg.meteoalarmFeed = trimSafe(cfg.meteoalarmFeed);
  if (!cfg.meteoalarmFeed.length()) cfg.meteoalarmFeed = "germany";
  cfg.meteoalarmAtomBaseUrl = trimSafe(cfg.meteoalarmAtomBaseUrl);
  if (!cfg.meteoalarmAtomBaseUrl.length()) cfg.meteoalarmAtomBaseUrl = String(METEOALARM_ATOM_BASE_URL_DEFAULT);
  cfg.meteoalarmMode = trimSafe(cfg.meteoalarmMode);
  cfg.meteoalarmMode.toLowerCase();
  if (cfg.meteoalarmMode != "edr" && cfg.meteoalarmMode != "atom") cfg.meteoalarmMode = "edr";
  cfg.meteoalarmCountryCode = trimSafe(cfg.meteoalarmCountryCode);
  cfg.meteoalarmCountryCode.toUpperCase();
  if (!cfg.meteoalarmCountryCode.length()) cfg.meteoalarmCountryCode = "DE";
  cfg.meteoalarmEdrBaseUrl = trimSafe(cfg.meteoalarmEdrBaseUrl);
  if (!cfg.meteoalarmEdrBaseUrl.length()) cfg.meteoalarmEdrBaseUrl = String(METEOALARM_EDR_LOCATIONS_BASE_URL_DEFAULT);
  cfg.meteoalarmEdrQuery = trimSafe(cfg.meteoalarmEdrQuery);
  if (!cfg.meteoalarmEdrQuery.length()) cfg.meteoalarmEdrQuery = String(METEOALARM_EDR_QUERY_DEFAULT);
  cfg.meteoalarmApiToken = trimSafe(cfg.meteoalarmApiToken);
  cfg.noaaZone = trimSafe(cfg.noaaZone);
  cfg.noaaAlertsBaseUrl = trimSafe(cfg.noaaAlertsBaseUrl);
  if (!cfg.noaaAlertsBaseUrl.length()) cfg.noaaAlertsBaseUrl = String(NOAA_ALERTS_BASE_URL_DEFAULT);
  cfg.alertRefreshMinutes = constrain(cfg.alertRefreshMinutes, ALERT_REFRESH_MINUTES_MIN, ALERT_REFRESH_MINUTES_MAX);
  cfg.radioIdUsersApiBase = trimSafe(cfg.radioIdUsersApiBase);
  cfg.pistarSshUser = trimSafe(cfg.pistarSshUser);
  cfg.svxlinkSshUser = trimSafe(cfg.svxlinkSshUser);
  if (!cfg.radioIdUsersApiBase.length()) cfg.radioIdUsersApiBase = String(RADIOID_USERS_API_BASE_DEFAULT);
  if (!cfg.pistarSshUser.length()) cfg.pistarSshUser = "pi-star";
  if (!cfg.svxlinkSshUser.length()) cfg.svxlinkSshUser = "svxlink";
  if (cfg.pistarSshPort == 0) cfg.pistarSshPort = 22;
  if (cfg.svxlinkSshPort == 0) cfg.svxlinkSshPort = 22;
  for (uint8_t i = 0; i < QUICK_ACTION_SLOT_COUNT; i++) {
    cfg.quickActions[i].label = trimSafe(cfg.quickActions[i].label);
    cfg.quickActions[i].command = trimSafe(cfg.quickActions[i].command);
    if (!cfg.quickActions[i].label.length() || !cfg.quickActions[i].command.length()) cfg.quickActions[i].enabled = false;
  }
  for (uint8_t i = 0; i < SVXLINK_ACTION_SLOT_COUNT; i++) {
    cfg.svxlinkActions[i].label = trimSafe(cfg.svxlinkActions[i].label);
    cfg.svxlinkActions[i].command = trimSafe(cfg.svxlinkActions[i].command);
    if (!cfg.svxlinkActions[i].label.length() || !cfg.svxlinkActions[i].command.length()) cfg.svxlinkActions[i].enabled = false;
  }
  if (!dvswitchFeatureEnabled() && currentWatchSource == WATCH_DVSWITCH) currentWatchSource = WATCH_MMDVM;
  if (!svxlinkFeatureEnabled() && currentWatchSource == WATCH_SVXLINK) currentWatchSource = WATCH_MMDVM;
  if (!frnFeatureEnabled() && currentWatchSource == WATCH_FRN) currentWatchSource = WATCH_MMDVM;
  if (!aprsFeatureEnabled() && currentWatchSource == WATCH_APRS) currentWatchSource = WATCH_MMDVM;
  if (!weatherFeatureEnabled() && currentWatchSource == WATCH_WEATHER) currentWatchSource = WATCH_MMDVM;
  if (!hamqslFeatureEnabled() && currentWatchSource == WATCH_HAMQSL) currentWatchSource = WATCH_MMDVM;
  if (!adsbFeatureEnabled() && currentWatchSource == WATCH_ADSB) currentWatchSource = WATCH_MMDVM;

  cfg.brightness = constrain(cfg.brightness, 0, 255);
  cfg.screensaverDimBrightness = constrain(cfg.screensaverDimBrightness, 0, 255);
  cfg.weatherRefreshMinutes = constrain(cfg.weatherRefreshMinutes, (uint16_t)1, (uint16_t)1440);
  cfg.hamqslRefreshMinutes = constrain(cfg.hamqslRefreshMinutes, HAMQSL_REFRESH_MINUTES_MIN, HAMQSL_REFRESH_MINUTES_MAX);
  if (cfg.screensaverTimeoutMs < 5000) cfg.screensaverTimeoutMs = 5000;
  if (!weatherConfigured()) clearWeatherData();
  if (!hamqslConfigured()) clearHamqslData();
  if (!adsbFeatureEnabled()) clearAdsbData();
  if (!alertFeatureEnabled()) clearAlertToast();
}

bool loadDesktopDefaultConfig() {
  setDefaultTheme();

  cfg.backend = "Pi-Star";
  cfg.wifiSsid = "DESKTOP";
  cfg.wifiPass = "";
  clearWifiProfiles();
  addWifiProfile(cfg.wifiSsid, cfg.wifiPass);
  cfg.wifiRetriesPerProfile = 0;

  cfg.pistarHost = "127.0.0.1";
  cfg.svxlinkEnabled = false;
  cfg.svxlinkSource = "url";
  cfg.svxlinkDashboard = "legacy";
  cfg.svxlinkDc9vqHost = "";
  cfg.svxlinkDl3elHost = "";
  cfg.svxlinkHost = "127.0.0.1";
  cfg.svxlinkApiPath = "/index.php";
  cfg.svxlinkApiToken = "";
  cfg.aprsEnabled = false;
  cfg.aprsApiKey = "";
  cfg.aprsRefreshMinutes = APRS_REFRESH_MINUTES_DEFAULT;
  cfg.aprsRangeKm = APRS_RANGE_KM_DEFAULT;
  cfg.aprsCenterLat = "";
  cfg.aprsCenterLon = "";

  cfg.startPageAfterBoot = "mmdvm_live";
  cfg.deviceCallsign = "DESKTOP";
  cfg.themeColor = "#35C2FF";
  cfg.refreshMs = 1500;
  cfg.callsignHoldMs = 12000;
  cfg.scrollingTextEnabled = true;
  cfg.apiUtcToLocalTime = true;
  cfg.timezoneTz = DEFAULT_TZ_RULE;
  cfg.brightness = 220;
  cfg.flipScreen = false;
  cfg.desktopCursorVisible = false;
  cfg.screensaverEnabled = false;
  cfg.screensaverTimeoutMs = 60000;
  cfg.screensaverDimBrightness = 20;

  cfg.weatherEnabled = false;
  cfg.weatherRefreshMinutes = 10;
  cfg.weatherLat = "";
  cfg.weatherLon = "";
  cfg.weatherApiKey = "";

  cfg.hamqslEnabled = false;
  cfg.hamqslRefreshMinutes = HAMQSL_REFRESH_MINUTES_DEFAULT;
  cfg.hamqslUrl = HAMQSL_SOLAR_XML_URL_DEFAULT;
  cfg.screenMirrorEnabled = false;
  cfg.screenMirrorPort = SCREEN_MIRROR_PORT_DEFAULT;
  cfg.screenMirrorFrameWidth = SCREEN_MIRROR_FRAME_WIDTH_DEFAULT;
  cfg.screenMirrorFrameHeight = SCREEN_MIRROR_FRAME_HEIGHT_DEFAULT;
  cfg.screenMirrorMaxJpegKb = SCREEN_MIRROR_MAX_JPEG_KB_DEFAULT;
  cfg.screenMirrorRefreshMs = SCREEN_MIRROR_REFRESH_MS_DEFAULT;

  cfg.adsbEnabled = false;
  cfg.adsbHost = "";
  cfg.adsbPath = ADSB_AIRCRAFT_PATH_DEFAULT;
  cfg.adsbRefreshSeconds = ADSB_REFRESH_SECONDS_DEFAULT;
  cfg.adsbRangeKm = ADSB_RANGE_KM_DEFAULT;
  cfg.adsbCenterLat = "";
  cfg.adsbCenterLon = "";
  cfg.katwarnEnabled = false;
  cfg.katwarnLocationId = "";
  cfg.ninaDashboardBaseUrl = NINA_DASHBOARD_BASE_URL_DEFAULT;
  cfg.meteoalarmEnabled = false;
  cfg.meteoalarmFeed = "germany";
  cfg.meteoalarmAtomBaseUrl = METEOALARM_ATOM_BASE_URL_DEFAULT;
  cfg.meteoalarmMode = "edr";
  cfg.meteoalarmCountryCode = "DE";
  cfg.meteoalarmEdrBaseUrl = METEOALARM_EDR_LOCATIONS_BASE_URL_DEFAULT;
  cfg.meteoalarmEdrQuery = METEOALARM_EDR_QUERY_DEFAULT;
  cfg.meteoalarmApiToken = "";
  cfg.meteoalarmFilterByCoordinates = true;
  cfg.noaaEnabled = false;
  cfg.noaaZone = "";
  cfg.noaaAlertsBaseUrl = NOAA_ALERTS_BASE_URL_DEFAULT;
  cfg.alertRefreshMinutes = ALERT_REFRESH_MINUTES_DEFAULT;

  cfg.radioIdLookupEnabled = false;
  cfg.radioIdUsersApiBase = RADIOID_USERS_API_BASE_DEFAULT;
  cfg.targetListLookupEnabled = false;
  cfg.targetListBaseUrl = TARGET_LIST_BASE_URL_DEFAULT;
  cfg.targetListDmrUrl = "";
  cfg.targetListDstarUrl = "";
  cfg.targetListYsfUrl = "";
  cfg.targetListP25Url = "";
  cfg.targetListNxdnUrl = "";

  cfg.touchModeSshEnabled = false;
  cfg.pistarSshUser = "pi-star";
  cfg.pistarSshPass = "";
  cfg.pistarSshPort = 22;
  cfg.svxlinkSshEnabled = false;
  cfg.svxlinkSshUser = "svxlink";
  cfg.svxlinkSshPass = "";
  cfg.svxlinkSshPort = 22;

  for (uint8_t i = 0; i < QUICK_ACTION_SLOT_COUNT; i++) {
    cfg.quickActions[i].enabled = false;
    cfg.quickActions[i].useSudo = false;
    cfg.quickActions[i].label = i == 0 ? "DMR TG91" : (i == 1 ? "DMR TG263" : (i == 2 ? "REF001C" : "Disconnect"));
    cfg.quickActions[i].command = "";
  }
  for (uint8_t i = 0; i < SVXLINK_ACTION_SLOT_COUNT; i++) {
    cfg.svxlinkActions[i].enabled = false;
    cfg.svxlinkActions[i].useSudo = false;
    cfg.svxlinkActions[i].label = i == 0 ? "DTMF 1" : (i == 1 ? "DTMF 2" : (i == 2 ? "DTMF 3" : "Disconnect"));
    cfg.svxlinkActions[i].command = "";
  }

  bool fileOk = false;
  std::string usedPath;
  const std::string sdConfigPath = SD_MMC.hostPath("/config.json");
  std::string json = desktopReadWholeFile(sdConfigPath, &fileOk);
  if (fileOk) usedPath = sdConfigPath;
  if (!fileOk) {
    json = desktopReadWholeFile("config.json", &fileOk);
    if (fileOk) usedPath = "config.json";
  }

  if (fileOk && json.size() > 0) {
    desktopApplyJsonString(json, "backend", cfg.backend);
    String rawBackendLower = trimSafe(cfg.backend);
    rawBackendLower.toLowerCase();
    bool migratedSvxBackend = rawBackendLower.indexOf("svxlink") >= 0;
    cfg.backend = canonicalBackendValue(cfg.backend);
    if (!cfg.backend.length()) cfg.backend = "Pi-Star";

    desktopApplyJsonString(json, "wifi_ssid", cfg.wifiSsid);
    desktopApplyJsonString(json, "wifi_pass", cfg.wifiPass);
    clearWifiProfiles();
    addWifiProfile(cfg.wifiSsid, cfg.wifiPass);
    desktopApplyJsonU8(json, "wifi_retries_per_profile", cfg.wifiRetriesPerProfile);

    desktopApplyJsonString(json, "pistar_host", cfg.pistarHost);
    desktopApplyJsonBool(json, "dvswitch_enabled", cfg.dvswitchEnabled);
    desktopApplyJsonString(json, "dvswitch_host", cfg.dvswitchHost);
    desktopApplyJsonString(json, "dvswitch_last_heard_path", cfg.dvswitchLastHeardPath);
    desktopApplyJsonString(json, "dvswitch_status_path", cfg.dvswitchStatusPath);
    desktopApplyJsonBool(json, "svxlink_enabled", cfg.svxlinkEnabled);
    if (migratedSvxBackend) cfg.svxlinkEnabled = true;
    desktopApplyJsonString(json, "svxlink_dashboard", cfg.svxlinkDashboard);
    desktopApplyJsonString(json, "svxlink_dc9vq_host", cfg.svxlinkDc9vqHost);
    if (!desktopJsonGetString(json, "svxlink_dl3el_host", cfg.svxlinkDl3elHost)) migrateSvxlinkProfiles();
    desktopApplyJsonString(json, "svxlink_source", cfg.svxlinkSource);
    desktopApplyJsonString(json, "svxlink_host", cfg.svxlinkHost);
    desktopApplyJsonString(json, "svxlink_api_path", cfg.svxlinkApiPath);
    desktopApplyJsonString(json, "svxlink_api_token", cfg.svxlinkApiToken);
    desktopApplyJsonBool(json, "frn_enabled", cfg.frnEnabled);
    desktopApplyJsonString(json, "frn_server", cfg.frnServer);
    desktopApplyJsonU16(json, "frn_port", cfg.frnPort);
    desktopApplyJsonString(json, "frn_net", cfg.frnNet);
    desktopApplyJsonString(json, "frn_email", cfg.frnEmail);
    desktopApplyJsonString(json, "frn_password", cfg.frnPassword);
    desktopApplyJsonString(json, "frn_callsign_user", cfg.frnCallsignUser);
    desktopApplyJsonString(json, "frn_country", cfg.frnCountry);
    desktopApplyJsonString(json, "frn_city", cfg.frnCity);
    desktopApplyJsonString(json, "frn_description", cfg.frnDescription);
    desktopApplyJsonBool(json, "aprs_enabled", cfg.aprsEnabled);
    desktopApplyJsonString(json, "aprs_api_key", cfg.aprsApiKey);
    desktopApplyJsonU16(json, "aprs_refresh_minutes", cfg.aprsRefreshMinutes);
    desktopApplyJsonU16(json, "aprs_range_km", cfg.aprsRangeKm);
    desktopApplyJsonString(json, "aprs_center_lat", cfg.aprsCenterLat);
    desktopApplyJsonString(json, "aprs_center_lon", cfg.aprsCenterLon);
    desktopApplyJsonString(json, "start_page_after_boot", cfg.startPageAfterBoot);
    desktopApplyJsonString(json, "device_callsign", cfg.deviceCallsign);
    desktopApplyJsonString(json, "theme_color", cfg.themeColor);
    desktopApplyJsonU32(json, "refresh_ms", cfg.refreshMs);
    desktopApplyJsonU32(json, "callsign_hold_ms", cfg.callsignHoldMs);
    desktopApplyJsonBool(json, "scrolling_text_enabled", cfg.scrollingTextEnabled);
    desktopApplyJsonBool(json, "api_utc_to_local_time", cfg.apiUtcToLocalTime);
    desktopApplyJsonString(json, "timezone_tz", cfg.timezoneTz);
    desktopApplyJsonU8(json, "brightness", cfg.brightness);
    desktopApplyJsonBool(json, "flip_screen", cfg.flipScreen);
    desktopApplyJsonBool(json, "desktop_cursor_visible", cfg.desktopCursorVisible);
    desktopApplyJsonBool(json, "screensaver_enabled", cfg.screensaverEnabled);
    desktopApplyJsonBool(json, "wx_screensaver_enabled", cfg.wxscreensaverEnabled); /* DL3EL */
    desktopApplyJsonU32(json, "screensaver_timeout_ms", cfg.screensaverTimeoutMs);
    desktopApplyJsonU8(json, "screensaver_dim_brightness", cfg.screensaverDimBrightness);
    desktopApplyJsonBool(json, "weather_enabled", cfg.weatherEnabled);
    desktopApplyJsonU16(json, "weather_refresh_minutes", cfg.weatherRefreshMinutes);
    desktopApplyJsonString(json, "weather_lat", cfg.weatherLat);
    desktopApplyJsonString(json, "weather_lon", cfg.weatherLon);
    desktopApplyJsonString(json, "weather_api_key", cfg.weatherApiKey);
    desktopApplyJsonBool(json, "traffic_enabled", cfg.trafficEnabled);
    desktopApplyJsonU16(json, "traffic_refresh_minutes", cfg.trafficRefreshMinutes);
    desktopApplyJsonU16(json, "traffic_radius_km", cfg.trafficRadiusKm);
    desktopApplyJsonString(json, "traffic_location_source", cfg.trafficLocationSource);
    desktopApplyJsonString(json, "traffic_lat", cfg.trafficLat);
    desktopApplyJsonString(json, "traffic_lon", cfg.trafficLon);
    desktopApplyJsonString(json, "traffic_roads", cfg.trafficRoads);
    desktopApplyJsonBool(json, "hamqsl_enabled", cfg.hamqslEnabled);
    desktopApplyJsonU16(json, "hamqsl_refresh_minutes", cfg.hamqslRefreshMinutes);
    desktopApplyJsonString(json, "hamqsl_url", cfg.hamqslUrl);
    desktopApplyJsonBool(json, "screen_mirror_enabled", cfg.screenMirrorEnabled);
    desktopApplyJsonU16(json, "screen_mirror_port", cfg.screenMirrorPort);
    desktopApplyJsonU16(json, "screen_mirror_frame_width", cfg.screenMirrorFrameWidth);
    desktopApplyJsonU16(json, "screen_mirror_frame_height", cfg.screenMirrorFrameHeight);
    desktopApplyJsonU16(json, "screen_mirror_max_jpeg_kb", cfg.screenMirrorMaxJpegKb);
    desktopApplyJsonBool(json, "adsb_enabled", cfg.adsbEnabled);
    desktopApplyJsonString(json, "adsb_host", cfg.adsbHost);
    desktopApplyJsonString(json, "adsb_path", cfg.adsbPath);
    desktopApplyJsonU16(json, "adsb_refresh_seconds", cfg.adsbRefreshSeconds);
    desktopApplyJsonU16(json, "adsb_range_km", cfg.adsbRangeKm);
    desktopApplyJsonString(json, "adsb_center_lat", cfg.adsbCenterLat);
    desktopApplyJsonString(json, "adsb_center_lon", cfg.adsbCenterLon);
    desktopApplyJsonBool(json, "katwarn_enabled", cfg.katwarnEnabled);
    desktopApplyJsonString(json, "katwarn_location_id", cfg.katwarnLocationId);
    desktopApplyJsonString(json, "nina_dashboard_base_url", cfg.ninaDashboardBaseUrl);
    desktopApplyJsonBool(json, "meteoalarm_enabled", cfg.meteoalarmEnabled);
    desktopApplyJsonString(json, "meteoalarm_feed", cfg.meteoalarmFeed);
    desktopApplyJsonString(json, "meteoalarm_atom_base_url", cfg.meteoalarmAtomBaseUrl);
    desktopApplyJsonString(json, "meteoalarm_mode", cfg.meteoalarmMode);
    desktopApplyJsonString(json, "meteoalarm_country_code", cfg.meteoalarmCountryCode);
    desktopApplyJsonString(json, "meteoalarm_edr_base_url", cfg.meteoalarmEdrBaseUrl);
    desktopApplyJsonString(json, "meteoalarm_edr_query", cfg.meteoalarmEdrQuery);
    desktopApplyJsonString(json, "meteoalarm_api_token", cfg.meteoalarmApiToken);
    desktopApplyJsonBool(json, "meteoalarm_filter_by_coordinates", cfg.meteoalarmFilterByCoordinates);
    desktopApplyJsonBool(json, "noaa_enabled", cfg.noaaEnabled);
    desktopApplyJsonString(json, "noaa_zone", cfg.noaaZone);
    desktopApplyJsonString(json, "noaa_alerts_base_url", cfg.noaaAlertsBaseUrl);
    desktopApplyJsonU16(json, "alert_refresh_minutes", cfg.alertRefreshMinutes);
    desktopApplyJsonBool(json, "radioid_lookup_enabled", cfg.radioIdLookupEnabled);
    desktopApplyJsonString(json, "radioid_users_api_base", cfg.radioIdUsersApiBase);
    desktopApplyJsonBool(json, "target_list_lookup_enabled", cfg.targetListLookupEnabled);
    desktopApplyJsonString(json, "target_list_base_url", cfg.targetListBaseUrl);
    desktopApplyJsonString(json, "target_list_dmr_url", cfg.targetListDmrUrl);
    desktopApplyJsonString(json, "target_list_dstar_url", cfg.targetListDstarUrl);
    desktopApplyJsonString(json, "target_list_ysf_url", cfg.targetListYsfUrl);
    desktopApplyJsonString(json, "target_list_p25_url", cfg.targetListP25Url);
    desktopApplyJsonString(json, "target_list_nxdn_url", cfg.targetListNxdnUrl);
    desktopApplyJsonBool(json, "touch_mode_ssh_enabled", cfg.touchModeSshEnabled);
    desktopApplyJsonString(json, "pistar_ssh_user", cfg.pistarSshUser);
    desktopApplyJsonString(json, "pistar_ssh_pass", cfg.pistarSshPass);
    desktopApplyJsonU16(json, "pistar_ssh_port", cfg.pistarSshPort);
    desktopApplyJsonBool(json, "svxlink_ssh_enabled", cfg.svxlinkSshEnabled);
    desktopApplyJsonString(json, "svxlink_ssh_user", cfg.svxlinkSshUser);
    desktopApplyJsonString(json, "svxlink_ssh_pass", cfg.svxlinkSshPass);
    desktopApplyJsonU16(json, "svxlink_ssh_port", cfg.svxlinkSshPort);
    desktopApplyJsonBool(json, "dvswitch_ssh_enabled", cfg.dvswitchSshEnabled);
    desktopApplyJsonString(json, "dvswitch_ssh_user", cfg.dvswitchSshUser);
    desktopApplyJsonString(json, "dvswitch_ssh_pass", cfg.dvswitchSshPass);
    desktopApplyJsonU16(json, "dvswitch_ssh_port", cfg.dvswitchSshPort);
    desktopApplyJsonString(json, "dvswitch_switch_script", cfg.dvswitchSwitchScript);

    desktopParseActionArray(json, "quick_actions", cfg.quickActions, QUICK_ACTION_SLOT_COUNT);
    desktopParseActionArray(json, "svxlink_actions", cfg.svxlinkActions, SVXLINK_ACTION_SLOT_COUNT);
    desktopParseActionArray(json, "dvswitch_actions", cfg.dvswitchActions, DVSWITCH_ACTION_SLOT_COUNT);

    applyBaseThemeColor(cfg.themeColor);
    desktopLoadThemeOverrides(json);
    desktopTrace("[DESKTOP] Loaded config from %s without ArduinoJson.\n", usedPath.length() ? usedPath.c_str() : "unknown");
    desktopTrace("[DESKTOP] Config: backend=%s, pistar_host=%s, callsign=%s, quick1=%s, touch_ssh=%s.\n",
                 cfg.backend.c_str(), cfg.pistarHost.c_str(), cfg.deviceCallsign.c_str(),
                 cfg.quickActions[0].label.c_str(), cfg.touchModeSshEnabled ? "true" : "false");
    desktopTrace("[DESKTOP] Config: weather=%s lat=%s lon=%s key=%s; aprs=%s key=%s refresh=%u min; hamqsl=%s refresh=%u min.\n",
                 cfg.weatherEnabled ? "true" : "false", cfg.weatherLat.c_str(), cfg.weatherLon.c_str(),
                 cfg.weatherApiKey.length() ? "set" : "missing",
                 cfg.aprsEnabled ? "true" : "false", cfg.aprsApiKey.length() ? "set" : "missing",
                 (unsigned)cfg.aprsRefreshMinutes,
                 cfg.hamqslEnabled ? "true" : "false", (unsigned)cfg.hamqslRefreshMinutes);
  } else {
    applyBaseThemeColor(cfg.themeColor);
    desktopTrace("[DESKTOP][WARN] config.json not found; using built-in desktop defaults.\n");
  }

  desktopFinalizeLoadedConfig();
  desktopSetCursorVisible(cfg.desktopCursorVisible);
  clearRadioIdLookupCache();
  currentWatchSource = WATCH_MMDVM;
  currentPage = PAGE_LIVE;
  previousPage = PAGE_LIVE;

  return hasConfiguredWifiProfiles() && cfg.pistarHost.length() && isValidBackendValue(cfg.backend);
}
#endif

bool loadConfig() {
  setDefaultTheme();

#if DISPLAY_BACKEND_IS_DESKTOP
  return loadDesktopDefaultConfig();
#endif

  if (!storageExists(CONFIG_FILE)) {
    if (!saveDefaultConfig()) return false;
  }

  File f = storageOpen(CONFIG_FILE, FILE_READ);
  if (!f) return false;

  DynamicJsonDocument doc(CONFIG_JSON_DOC_CAPACITY);
  DeserializationError err = deserializeJson(doc, f);
  f.close();
  if (err) return false;

  String rawBackendConfig = String(doc["backend"] | "");
  String rawBackendLower = trimSafe(rawBackendConfig);
  rawBackendLower.toLowerCase();
  bool migratedSvxBackend = rawBackendLower.indexOf("svxlink") >= 0;
  cfg.backend        = canonicalBackendValue(rawBackendConfig);
  if (!cfg.backend.length()) cfg.backend = "Pi-Star";
  clearWifiProfiles();
  cfg.wifiSsid       = String(doc["wifi_ssid"] | "");
  cfg.wifiPass       = String(doc["wifi_pass"] | "");
  addWifiProfile(cfg.wifiSsid, cfg.wifiPass);
  loadWifiProfilesFromJsonArray(doc["wifi_profiles"].as<JsonArray>());
  loadWifiProfilesFromJsonArray(doc["wifi"].as<JsonArray>());
  syncLegacyWifiFieldsFromProfiles();
  cfg.wifiRetriesPerProfile = doc["wifi_retries_per_profile"] | WIFI_PROFILE_RETRY_COUNT_DEFAULT;
  cfg.pistarHost     = String(doc["pistar_host"] | "");
  cfg.dvswitchEnabled = doc["dvswitch_enabled"] | false;
  cfg.dvswitchHost = String(doc["dvswitch_host"] | "");
  cfg.dvswitchLastHeardPath = String(doc["dvswitch_last_heard_path"] | "/include/lh.php");
  cfg.dvswitchStatusPath = String(doc["dvswitch_status_path"] | "/include/status.php");
  cfg.svxlinkEnabled = doc.containsKey("svxlink_enabled") ? (bool)doc["svxlink_enabled"] : migratedSvxBackend;
  cfg.svxlinkDashboard = String(doc["svxlink_dashboard"] | "legacy");
  cfg.svxlinkDc9vqHost = String(doc["svxlink_dc9vq_host"] | "");
  if (doc.containsKey("svxlink_dl3el_host")) cfg.svxlinkDl3elHost = String(doc["svxlink_dl3el_host"] | "");
  else migrateSvxlinkProfiles();
  String loadedSvxSource = String(doc["svxlink_source"] | "url");
  if (!doc.containsKey("svxlink_source") && migratedSvxBackend && rawBackendLower.indexOf("api") >= 0) loadedSvxSource = "api";
  cfg.svxlinkSource  = canonicalSvxlinkSourceValue(loadedSvxSource);
  if (!cfg.svxlinkSource.length()) cfg.svxlinkSource = "url";
  cfg.svxlinkHost    = String(doc["svxlink_host"] | "");
  cfg.svxlinkApiPath = String(doc["svxlink_api_path"] | "/index.php");
  cfg.svxlinkApiToken = String(doc["svxlink_api_token"] | "");
  cfg.frnEnabled = doc["frn_enabled"] | false;
  cfg.frnServer = String(doc["frn_server"] | "");
  cfg.frnPort = doc["frn_port"] | 10024;
  cfg.frnNet = String(doc["frn_net"] | "");
  cfg.frnEmail = String(doc["frn_email"] | "");
  cfg.frnPassword = String(doc["frn_password"] | "");
  cfg.frnCallsignUser = String(doc["frn_callsign_user"] | "");
  cfg.frnCountry = String(doc["frn_country"] | "");
  cfg.frnCity = String(doc["frn_city"] | "");
  cfg.frnDescription = String(doc["frn_description"] | "MMDVM Display monitor");
  cfg.aprsEnabled = doc["aprs_enabled"] | false;
  cfg.aprsApiKey = String(doc["aprs_api_key"] | "");
  cfg.aprsRefreshMinutes = doc["aprs_refresh_minutes"] | APRS_REFRESH_MINUTES_DEFAULT;
  cfg.aprsRangeKm = doc["aprs_range_km"] | APRS_RANGE_KM_DEFAULT;
  cfg.aprsCenterLat = String(doc["aprs_center_lat"] | "");
  cfg.aprsCenterLon = String(doc["aprs_center_lon"] | "");
  cfg.startPageAfterBoot = canonicalStartPageAfterBootValue(String(doc["start_page_after_boot"] | "mmdvm_live"));
  cfg.deviceCallsign = String(doc["device_callsign"] | "");
  cfg.themeColor     = String(doc["theme_color"] | "#35C2FF");
  cfg.refreshMs      = doc["refresh_ms"] | 1500;
  cfg.callsignHoldMs = doc["callsign_hold_ms"] | 12000;
  cfg.scrollingTextEnabled = doc.containsKey("scrolling_text_enabled") ? (bool)doc["scrolling_text_enabled"] : true;
  cfg.apiUtcToLocalTime = doc["api_utc_to_local_time"] | true;
  cfg.timezoneTz    = String(doc["timezone_tz"] | DEFAULT_TZ_RULE);
  cfg.brightness     = doc["brightness"] | 220;
  cfg.flipScreen     = doc["flip_screen"] | false;
  cfg.desktopCursorVisible = doc["desktop_cursor_visible"] | false;
  cfg.screensaverEnabled = doc["screensaver_enabled"] | true;
  cfg.wxscreensaverEnabled = doc["wx_screensaver_enabled"] | false; /* DL3EL */
  cfg.screensaverTimeoutMs = doc["screensaver_timeout_ms"] | 60000;
  cfg.screensaverDimBrightness = doc["screensaver_dim_brightness"] | 20;
  cfg.weatherEnabled = doc["weather_enabled"] | false;
  cfg.weatherRefreshMinutes = doc["weather_refresh_minutes"] | 10;
  cfg.weatherLat = String(doc["weather_lat"] | "");
  cfg.weatherLon = String(doc["weather_lon"] | "");
  cfg.weatherApiKey = String(doc["weather_api_key"] | "");
#if MMDVM_ENABLE_AUTOBAHN_TRAFFIC
  cfg.trafficEnabled = doc["traffic_enabled"] | false;
  cfg.trafficRefreshMinutes = doc["traffic_refresh_minutes"] | TRAFFIC_REFRESH_MINUTES_DEFAULT;
  cfg.trafficRadiusKm = doc["traffic_radius_km"] | TRAFFIC_RADIUS_KM_DEFAULT;
  cfg.trafficLocationSource = String(doc["traffic_location_source"] | "auto");
  cfg.trafficLat = String(doc["traffic_lat"] | "");
  cfg.trafficLon = String(doc["traffic_lon"] | "");
  cfg.trafficRoads = String(doc["traffic_roads"] | TRAFFIC_DEFAULT_ROADS);
#endif
  cfg.hamqslEnabled = doc["hamqsl_enabled"] | false;
  cfg.hamqslRefreshMinutes = doc["hamqsl_refresh_minutes"] | HAMQSL_REFRESH_MINUTES_DEFAULT;
  cfg.hamqslUrl = String(doc["hamqsl_url"] | HAMQSL_SOLAR_XML_URL_DEFAULT);
  cfg.screenMirrorEnabled = doc["screen_mirror_enabled"] | false;
  cfg.screenMirrorPort = doc["screen_mirror_port"] | SCREEN_MIRROR_PORT_DEFAULT;
  cfg.screenMirrorFrameWidth = doc["screen_mirror_frame_width"] | SCREEN_MIRROR_FRAME_WIDTH_DEFAULT;
  cfg.screenMirrorFrameHeight = doc["screen_mirror_frame_height"] | SCREEN_MIRROR_FRAME_HEIGHT_DEFAULT;
  cfg.screenMirrorMaxJpegKb = doc["screen_mirror_max_jpeg_kb"] | SCREEN_MIRROR_MAX_JPEG_KB_DEFAULT;
  cfg.screenMirrorRefreshMs = doc["screen_mirror_refresh_ms"] | SCREEN_MIRROR_REFRESH_MS_DEFAULT;
  cfg.adsbEnabled = doc["adsb_enabled"] | false;
  cfg.adsbHost = String(doc["adsb_host"] | "");
  cfg.adsbPath = String(doc["adsb_path"] | ADSB_AIRCRAFT_PATH_DEFAULT);
  cfg.adsbRefreshSeconds = doc["adsb_refresh_seconds"] | ADSB_REFRESH_SECONDS_DEFAULT;
  cfg.adsbRangeKm = doc["adsb_range_km"] | ADSB_RANGE_KM_DEFAULT;
  cfg.adsbCenterLat = String(doc["adsb_center_lat"] | "");
  cfg.adsbCenterLon = String(doc["adsb_center_lon"] | "");
  cfg.katwarnEnabled = doc["katwarn_enabled"] | false;
  cfg.katwarnLocationId = String(doc["katwarn_location_id"] | "");
  cfg.ninaDashboardBaseUrl = String(doc["nina_dashboard_base_url"] | NINA_DASHBOARD_BASE_URL_DEFAULT);
  cfg.meteoalarmEnabled = doc["meteoalarm_enabled"] | false;
  cfg.meteoalarmFeed = String(doc["meteoalarm_feed"] | "germany");
  cfg.meteoalarmAtomBaseUrl = String(doc["meteoalarm_atom_base_url"] | METEOALARM_ATOM_BASE_URL_DEFAULT);
  cfg.meteoalarmMode = String(doc["meteoalarm_mode"] | "edr");
  cfg.meteoalarmCountryCode = String(doc["meteoalarm_country_code"] | "DE");
  cfg.meteoalarmEdrBaseUrl = String(doc["meteoalarm_edr_base_url"] | METEOALARM_EDR_LOCATIONS_BASE_URL_DEFAULT);
  cfg.meteoalarmEdrQuery = String(doc["meteoalarm_edr_query"] | METEOALARM_EDR_QUERY_DEFAULT);
  cfg.meteoalarmApiToken = String(doc["meteoalarm_api_token"] | "");
  cfg.meteoalarmFilterByCoordinates = doc["meteoalarm_filter_by_coordinates"] | true;
  cfg.noaaEnabled = doc["noaa_enabled"] | false;
  cfg.noaaZone = String(doc["noaa_zone"] | "");
  cfg.noaaAlertsBaseUrl = String(doc["noaa_alerts_base_url"] | NOAA_ALERTS_BASE_URL_DEFAULT);
  cfg.alertRefreshMinutes = doc["alert_refresh_minutes"] | ALERT_REFRESH_MINUTES_DEFAULT;
  cfg.radioIdLookupEnabled = doc.containsKey("radioid_lookup_enabled") ? (bool)doc["radioid_lookup_enabled"] : true;
  cfg.radioIdUsersApiBase = String(doc["radioid_users_api_base"] | RADIOID_USERS_API_BASE_DEFAULT);
  cfg.targetListLookupEnabled = doc.containsKey("target_list_lookup_enabled") ? (bool)doc["target_list_lookup_enabled"] : true;
  cfg.targetListBaseUrl = trimSafe(String(doc["target_list_base_url"] | TARGET_LIST_BASE_URL_DEFAULT));
  if (!cfg.targetListBaseUrl.length()) cfg.targetListBaseUrl = String(TARGET_LIST_BASE_URL_DEFAULT);
  cfg.targetListDmrUrl = trimSafe(String(doc["target_list_dmr_url"] | ""));
  cfg.targetListDstarUrl = trimSafe(String(doc["target_list_dstar_url"] | ""));
  cfg.targetListYsfUrl = trimSafe(String(doc["target_list_ysf_url"] | ""));
  cfg.targetListP25Url = trimSafe(String(doc["target_list_p25_url"] | ""));
  cfg.targetListNxdnUrl = trimSafe(String(doc["target_list_nxdn_url"] | ""));
  cfg.touchModeSshEnabled = doc["touch_mode_ssh_enabled"] | false;
  cfg.pistarSshUser = String(doc["pistar_ssh_user"] | "pi-star");
  cfg.pistarSshPass = String(doc["pistar_ssh_pass"] | "");
  cfg.pistarSshPort = doc["pistar_ssh_port"] | 22;
  cfg.svxlinkSshEnabled = doc["svxlink_ssh_enabled"] | false;
  cfg.svxlinkSshUser = String(doc["svxlink_ssh_user"] | "svxlink");
  cfg.svxlinkSshPass = String(doc["svxlink_ssh_pass"] | "");
  cfg.svxlinkSshPort = doc["svxlink_ssh_port"] | 22;
  cfg.dvswitchSshEnabled = doc["dvswitch_ssh_enabled"] | false;
  cfg.dvswitchSshUser = String(doc["dvswitch_ssh_user"] | "root");
  cfg.dvswitchSshPass = String(doc["dvswitch_ssh_pass"] | "");
  cfg.dvswitchSshPort = doc["dvswitch_ssh_port"] | 22;
  cfg.dvswitchSwitchScript = String(doc["dvswitch_switch_script"] | "/opt/MMDVM_Bridge/dvswitch.sh");

  for (uint8_t i = 0; i < QUICK_ACTION_SLOT_COUNT; i++) {
    cfg.quickActions[i].enabled = false;
    cfg.quickActions[i].useSudo = false;
    cfg.quickActions[i].label = "";
    cfg.quickActions[i].command = "";
  }
  for (uint8_t i = 0; i < SVXLINK_ACTION_SLOT_COUNT; i++) {
    cfg.svxlinkActions[i].enabled = false;
    cfg.svxlinkActions[i].useSudo = false;
    cfg.svxlinkActions[i].label = "";
    cfg.svxlinkActions[i].command = "";
  }

  for (uint8_t i = 0; i < DVSWITCH_ACTION_SLOT_COUNT; i++) { cfg.dvswitchActions[i].enabled=false; cfg.dvswitchActions[i].useSudo=true; cfg.dvswitchActions[i].label=""; cfg.dvswitchActions[i].command=""; }

  if (doc.containsKey("quick_actions") && doc["quick_actions"].is<JsonArray>()) {
    JsonArray qa = doc["quick_actions"].as<JsonArray>();
    uint8_t i = 0;
    for (JsonObject item : qa) {
      if (i >= QUICK_ACTION_SLOT_COUNT) break;
      cfg.quickActions[i].enabled = item["enabled"] | false;
      cfg.quickActions[i].useSudo = item["use_sudo"] | false;
      cfg.quickActions[i].label = String(item["label"] | "");
      cfg.quickActions[i].command = String(item["command"] | "");
      i++;
    }
  }
  if (doc.containsKey("svxlink_actions") && doc["svxlink_actions"].is<JsonArray>()) {
    JsonArray qa = doc["svxlink_actions"].as<JsonArray>();
    uint8_t i = 0;
    for (JsonObject item : qa) {
      if (i >= SVXLINK_ACTION_SLOT_COUNT) break;
      cfg.svxlinkActions[i].enabled = item["enabled"] | false;
      cfg.svxlinkActions[i].useSudo = item["use_sudo"] | false;
      cfg.svxlinkActions[i].label = String(item["label"] | "");
      cfg.svxlinkActions[i].command = String(item["command"] | "");
      i++;
    }
  }

  if (doc.containsKey("dvswitch_actions") && doc["dvswitch_actions"].is<JsonArray>()) {
    JsonArray a = doc["dvswitch_actions"].as<JsonArray>(); uint8_t i = 0;
    for (JsonObject item : a) { if (i >= DVSWITCH_ACTION_SLOT_COUNT) break; cfg.dvswitchActions[i].enabled=item["enabled"]|false; cfg.dvswitchActions[i].useSudo=item["use_sudo"]|true; cfg.dvswitchActions[i].label=String(item["label"]|""); cfg.dvswitchActions[i].command=String(item["command"]|""); i++; }
  }

  syncLegacyWifiFieldsFromProfiles();
  cfg.wifiRetriesPerProfile = effectiveWifiRetriesPerProfile();

  cfg.pistarHost = trimSafe(cfg.pistarHost);
  cfg.svxlinkSource = canonicalSvxlinkSourceValue(cfg.svxlinkSource);
  if (!cfg.svxlinkSource.length()) cfg.svxlinkSource = "url";
  cfg.svxlinkDashboard = canonicalSvxlinkDashboard(cfg.svxlinkDashboard);
  cfg.svxlinkDc9vqHost = trimSafe(cfg.svxlinkDc9vqHost);
  cfg.svxlinkDl3elHost = trimSafe(cfg.svxlinkDl3elHost);
  cfg.svxlinkHost = trimSafe(cfg.svxlinkHost);
  cfg.svxlinkApiPath = normalizedSvxlinkPathForBackend(cfg.svxlinkApiPath);
  cfg.svxlinkApiToken = trimSafe(cfg.svxlinkApiToken);
  cfg.aprsApiKey = trimSafe(cfg.aprsApiKey);
  cfg.aprsRefreshMinutes = constrain(cfg.aprsRefreshMinutes, APRS_REFRESH_MINUTES_MIN, APRS_REFRESH_MINUTES_MAX);
  cfg.aprsRangeKm = constrain(cfg.aprsRangeKm, APRS_RANGE_KM_MIN, APRS_RANGE_KM_MAX);
  cfg.aprsCenterLat = trimSafe(cfg.aprsCenterLat);
  cfg.aprsCenterLon = trimSafe(cfg.aprsCenterLon);
  cfg.startPageAfterBoot = normalizedStartPageAfterBoot(false);
  cfg.deviceCallsign = trimSafe(cfg.deviceCallsign);
  cfg.timezoneTz = trimSafe(cfg.timezoneTz);
  if (!cfg.timezoneTz.length()) cfg.timezoneTz = String(DEFAULT_TZ_RULE);
  cfg.themeColor = trimSafe(cfg.themeColor);
  cfg.weatherLat = trimSafe(cfg.weatherLat);
  cfg.weatherLon = trimSafe(cfg.weatherLon);
  cfg.weatherApiKey = trimSafe(cfg.weatherApiKey);
#if MMDVM_ENABLE_AUTOBAHN_TRAFFIC
  cfg.trafficRefreshMinutes = constrain(cfg.trafficRefreshMinutes, TRAFFIC_REFRESH_MINUTES_MIN, TRAFFIC_REFRESH_MINUTES_MAX);
  cfg.trafficRadiusKm = constrain(cfg.trafficRadiusKm, TRAFFIC_RADIUS_KM_MIN, TRAFFIC_RADIUS_KM_MAX);
  cfg.trafficLocationSource = canonicalTrafficLocationSource(cfg.trafficLocationSource);
  cfg.trafficLat = trimSafe(cfg.trafficLat);
  cfg.trafficLon = trimSafe(cfg.trafficLon);
  cfg.trafficRoads = trimSafe(cfg.trafficRoads);
  if (!cfg.trafficRoads.length()) cfg.trafficRoads = String(TRAFFIC_DEFAULT_ROADS);
#endif
  cfg.hamqslUrl = trimSafe(cfg.hamqslUrl);
  if (!cfg.hamqslUrl.length()) cfg.hamqslUrl = String(HAMQSL_SOLAR_XML_URL_DEFAULT);
  cfg.adsbHost = trimSafe(cfg.adsbHost);
  cfg.adsbPath = adsbNormalizePath(cfg.adsbPath);
  cfg.adsbRefreshSeconds = constrain(cfg.adsbRefreshSeconds, ADSB_REFRESH_SECONDS_MIN, ADSB_REFRESH_SECONDS_MAX);
  cfg.adsbRangeKm = constrain(cfg.adsbRangeKm, ADSB_RANGE_KM_MIN, ADSB_RANGE_KM_MAX);
  cfg.adsbCenterLat = trimSafe(cfg.adsbCenterLat);
  cfg.adsbCenterLon = trimSafe(cfg.adsbCenterLon);
  cfg.katwarnLocationId = trimSafe(cfg.katwarnLocationId);
  cfg.ninaDashboardBaseUrl = trimSafe(cfg.ninaDashboardBaseUrl);
  if (!cfg.ninaDashboardBaseUrl.length()) cfg.ninaDashboardBaseUrl = String(NINA_DASHBOARD_BASE_URL_DEFAULT);
  cfg.meteoalarmFeed = trimSafe(cfg.meteoalarmFeed);
  if (!cfg.meteoalarmFeed.length()) cfg.meteoalarmFeed = "germany";
  cfg.meteoalarmAtomBaseUrl = trimSafe(cfg.meteoalarmAtomBaseUrl);
  if (!cfg.meteoalarmAtomBaseUrl.length()) cfg.meteoalarmAtomBaseUrl = String(METEOALARM_ATOM_BASE_URL_DEFAULT);
  cfg.meteoalarmMode = trimSafe(cfg.meteoalarmMode);
  cfg.meteoalarmMode.toLowerCase();
  if (cfg.meteoalarmMode != "edr" && cfg.meteoalarmMode != "atom") cfg.meteoalarmMode = "edr";
  cfg.meteoalarmCountryCode = trimSafe(cfg.meteoalarmCountryCode);
  cfg.meteoalarmCountryCode.toUpperCase();
  if (!cfg.meteoalarmCountryCode.length()) cfg.meteoalarmCountryCode = "DE";
  cfg.meteoalarmEdrBaseUrl = trimSafe(cfg.meteoalarmEdrBaseUrl);
  if (!cfg.meteoalarmEdrBaseUrl.length()) cfg.meteoalarmEdrBaseUrl = String(METEOALARM_EDR_LOCATIONS_BASE_URL_DEFAULT);
  cfg.meteoalarmEdrQuery = trimSafe(cfg.meteoalarmEdrQuery);
  if (!cfg.meteoalarmEdrQuery.length()) cfg.meteoalarmEdrQuery = String(METEOALARM_EDR_QUERY_DEFAULT);
  cfg.meteoalarmApiToken = trimSafe(cfg.meteoalarmApiToken);
  cfg.noaaZone = trimSafe(cfg.noaaZone);
  cfg.noaaAlertsBaseUrl = trimSafe(cfg.noaaAlertsBaseUrl);
  if (!cfg.noaaAlertsBaseUrl.length()) cfg.noaaAlertsBaseUrl = String(NOAA_ALERTS_BASE_URL_DEFAULT);
  cfg.alertRefreshMinutes = constrain(cfg.alertRefreshMinutes, ALERT_REFRESH_MINUTES_MIN, ALERT_REFRESH_MINUTES_MAX);
  cfg.radioIdUsersApiBase = trimSafe(cfg.radioIdUsersApiBase);
  cfg.pistarSshUser = trimSafe(cfg.pistarSshUser);
  cfg.svxlinkSshUser = trimSafe(cfg.svxlinkSshUser);
  if (!cfg.radioIdUsersApiBase.length()) cfg.radioIdUsersApiBase = String(RADIOID_USERS_API_BASE_DEFAULT);
  if (!cfg.pistarSshUser.length()) cfg.pistarSshUser = "pi-star";
  if (!cfg.svxlinkSshUser.length()) cfg.svxlinkSshUser = "svxlink";
  if (cfg.pistarSshPort == 0) cfg.pistarSshPort = 22;
  if (cfg.svxlinkSshPort == 0) cfg.svxlinkSshPort = 22;
  for (uint8_t i = 0; i < QUICK_ACTION_SLOT_COUNT; i++) {
    cfg.quickActions[i].label = trimSafe(cfg.quickActions[i].label);
    cfg.quickActions[i].command = trimSafe(cfg.quickActions[i].command);
    if (!cfg.quickActions[i].label.length() || !cfg.quickActions[i].command.length()) {
      cfg.quickActions[i].enabled = false;
    }
  }
  for (uint8_t i = 0; i < SVXLINK_ACTION_SLOT_COUNT; i++) {
    cfg.svxlinkActions[i].label = trimSafe(cfg.svxlinkActions[i].label);
    cfg.svxlinkActions[i].command = trimSafe(cfg.svxlinkActions[i].command);
    if (!cfg.svxlinkActions[i].label.length() || !cfg.svxlinkActions[i].command.length()) {
      cfg.svxlinkActions[i].enabled = false;
    }
  }
  if (!dvswitchFeatureEnabled() && currentWatchSource == WATCH_DVSWITCH) currentWatchSource = WATCH_MMDVM;
  if (!svxlinkFeatureEnabled() && currentWatchSource == WATCH_SVXLINK) currentWatchSource = WATCH_MMDVM;
  if (!frnFeatureEnabled() && currentWatchSource == WATCH_FRN) currentWatchSource = WATCH_MMDVM;
  if (!aprsFeatureEnabled() && currentWatchSource == WATCH_APRS) currentWatchSource = WATCH_MMDVM;
  if (!weatherFeatureEnabled() && currentWatchSource == WATCH_WEATHER) currentWatchSource = WATCH_MMDVM;
  if (!hamqslFeatureEnabled() && currentWatchSource == WATCH_HAMQSL) currentWatchSource = WATCH_MMDVM;
  if (!adsbFeatureEnabled() && currentWatchSource == WATCH_ADSB) currentWatchSource = WATCH_MMDVM;

  cfg.brightness = constrain(cfg.brightness, 0, 255);
  cfg.screensaverDimBrightness = constrain(cfg.screensaverDimBrightness, 0, 255);
  cfg.weatherRefreshMinutes = constrain(cfg.weatherRefreshMinutes, (uint16_t)1, (uint16_t)1440);
  cfg.hamqslRefreshMinutes = constrain(cfg.hamqslRefreshMinutes, HAMQSL_REFRESH_MINUTES_MIN, HAMQSL_REFRESH_MINUTES_MAX);
  if (cfg.screensaverTimeoutMs < 5000) cfg.screensaverTimeoutMs = 5000;
  if (!weatherConfigured()) clearWeatherData();
  if (!hamqslConfigured()) clearHamqslData();
  if (!adsbFeatureEnabled()) clearAdsbData();
  if (!alertFeatureEnabled()) clearAlertToast();

  applyBaseThemeColor(cfg.themeColor);

  clearRadioIdLookupCache();

  if (doc.containsKey("theme") && doc["theme"].is<JsonObject>()) {
    JsonObject themeObj = doc["theme"].as<JsonObject>();
    loadThemeFromJson(themeObj);
  }

  return hasConfiguredWifiProfiles() && cfg.pistarHost.length() && isValidBackendValue(cfg.backend);
}

void applyBrightness() {
#if MMDVM_CYD_BUTTON_NAV || MMDVM_CYD_DEEP_SLEEP
  const uint8_t brightness = screensaverActive ? cfg.screensaverDimBrightness : cfg.brightness;
  if (TFT_BL >= 0) analogWrite(TFT_BL, brightness);
#elif DISPLAY_BACKEND_IS_WS_RGB_800_480
  ws8048Backlight(screensaverActive ? cfg.screensaverDimBrightness : cfg.brightness);
#elif DISPLAY_BACKEND_IS_DESKTOP

#else
  if (TFT_BL >= 0) analogWrite(TFT_BL, screensaverActive ? cfg.screensaverDimBrightness : cfg.brightness);
#endif
}

static inline bool runtimeFlipScreenEnabled() {
  return cfg.flipScreen;
}

static inline uint8_t currentDisplayRotation() {
  return runtimeFlipScreenEnabled() ? DISPLAY_ROTATION_FLIPPED : DISPLAY_ROTATION_NORMAL;
}

void applyPanelOrientation() {
  tft.setRotation(currentDisplayRotation());
}

void applyDisplaySettings() {
  applyPanelOrientation();
  tft.fillScreen(theme.bg);
  applyBrightness();
  requestRedraw();
}

void setScreensaverActive(bool active) {
  if (screensaverActive == active) return;
  screensaverActive = active;
  applyBrightness();
  footerDirty = true;
  requestRedraw();
  if (active) {
    detailPopupOpen = false;
    selectedHeardIndex = -1;
    lastScreensaverFrameMillis = 0;
  }
}

void noteScreenActivity(bool fromTouch) {
  (void)fromTouch;
  lastInteractionMillis = millis();
  if (screensaverActive) {
    setScreensaverActive(false);
    tft.fillScreen(theme.bg);
    requestRedraw();
  }
}

void noteUserInteraction(bool fromTouch) {
  noteScreenActivity(fromTouch);
}

void setBrightnessFromTouchX(int x) {
  int val = map(x, BRIGHT_SLIDER_X + max(2, UW(4)), BRIGHT_SLIDER_X + BRIGHT_SLIDER_W - max(2, UW(5)), 0, 255);
  cfg.brightness = constrain(val, 0, 255);
  applyBrightness();
}

bool connectWiFi(uint32_t timeoutMs = WIFI_CONNECT_TIMEOUT_MS) {
  (void)timeoutMs;
#if DISPLAY_BACKEND_IS_DESKTOP
  wifiOk = true;
  wifiConnectInProgress = false;
  wifiConnectProfileIndex = -1;
  WiFi.mode(WIFI_STA);
  WiFi.persistent(false);
  WiFi.begin(cfg.wifiSsid.c_str(), cfg.wifiPass.c_str());
  syncTimeIfNeeded();
  setFooterText("Desktop network: " + WiFi.localIP().toString());
  return true;
#endif

  if (!hasConfiguredWifiProfiles()) {
    wifiOk = false;
    wifiConnectInProgress = false;
    wifiConnectProfileIndex = -1;
    setFooterText("Wi-Fi profile missing");
    return false;
  }

  WiFi.mode(apModeActive ? WIFI_AP_STA : WIFI_STA);
  WiFi.persistent(false);
  WiFi.setAutoReconnect(true);
  delay(300);

  int networkCount = scanWifiNetworksForProfiles();
  bool anyVisible = networkCount < 0;
  if (networkCount >= 0) {
    for (uint8_t i = 0; i < MAX_WIFI_PROFILES; i++) {
      if (wifiSsidLooksUsable(cfg.wifiProfiles[i].ssid) && wifiSsidVisibleInScan(cfg.wifiProfiles[i].ssid, networkCount)) {
        anyVisible = true;
        break;
      }
    }
  }

  if (!anyVisible) {
    wifiOk = false;
    wifiConnectInProgress = false;
    wifiConnectProfileIndex = -1;
    setFooterText("No saved Wi-Fi found");
    return false;
  }

  uint8_t attemptsPerProfile = wifiAttemptsPerProfile();

  for (uint8_t i = 0; i < MAX_WIFI_PROFILES; i++) {
    if (!wifiSsidLooksUsable(cfg.wifiProfiles[i].ssid)) continue;
    if (networkCount >= 0 && !wifiSsidVisibleInScan(cfg.wifiProfiles[i].ssid, networkCount)) {
      continue;
    }

    for (uint8_t attempt = 1; attempt <= attemptsPerProfile; attempt++) {
      setFooterText("Connecting Wi-Fi: " + cfg.wifiProfiles[i].ssid + wifiAttemptSuffix(attempt));
      requestRedraw();
      beginWifiProfileConnection(i, attempt == 1 ? "Connecting to" : "Retrying", attempt);

      unsigned long start = millis();
      wifiConnectInProgress = true;
      wifiConnectStartedAt = start;
      lastWifiRetryMillis = start;

      while (WiFi.status() != WL_CONNECTED && millis() - start < timeoutMs) {
#if DISPLAY_BACKEND_IS_DESKTOP
#else
        handleWebClientSafely();
#endif
        delay(50);
      }

      wifiConnectInProgress = false;
      wifiOk = (WiFi.status() == WL_CONNECTED);
      if (wifiOk) {
        syncTimeIfNeeded();
        if (apModeActive) stopSetupAccessPoint();
        setFooterText("Wi-Fi OK: " + WiFi.localIP().toString());
        return true;
      }

      WiFi.disconnect(false, false);
      delay(200);
    }
  }

  wifiConnectProfileIndex = -1;
  wifiOk = false;
  setFooterText("Wi-Fi failed");
  return false;
}

void syncTimeIfNeeded() {
  if (!timeConfigured) {
    String tzRule = trimSafe(cfg.timezoneTz);
    if (!tzRule.length()) tzRule = String(DEFAULT_TZ_RULE);
    configTzTime(tzRule.c_str(), "pool.ntp.org", "time.nist.gov", "time.google.com");
    timeConfigured = true;
  }
}

void beginWiFiConnectAttempt(bool stopApFirst) {
  (void)stopApFirst;

  if (!hasConfiguredWifiProfiles()) {
    wifiOk = false;
    wifiConnectInProgress = false;
    wifiConnectProfileIndex = -1;
    setupRequired = true;
    currentPage = PAGE_AP;
    setFooterText("Wi-Fi profile missing");
    startSetupAccessPoint();
    requestRedraw();
    return;
  }

  resetWifiConnectRound();
  int8_t profileIndex = findNextVisibleWifiProfileIndex(wifiNextProfileIndex);
  if (profileIndex < 0) {
    wifiOk = false;
    wifiConnectInProgress = false;
    wifiConnectProfileIndex = -1;
#if START_SETUP_AP_ON_WIFI_LOSS
    setupRequired = true;
    currentPage = PAGE_AP;
    startSetupAccessPoint();
    setFooterText(apModeActive ? ("Setup required: " + apSsid + " / http://" + WiFi.softAPIP().toString() + "/") : "No saved Wi-Fi found");
#else
    setupRequired = false;
    lastWifiRetryMillis = millis();
    setFooterText("Wi-Fi lost; retrying saved profiles...");
#endif
    requestRedraw();
    return;
  }

  if (!beginWifiProfileConnection((uint8_t)profileIndex, "Starting reconnect to", 1)) {
    wifiOk = false;
    wifiConnectInProgress = false;
    wifiConnectProfileIndex = -1;
#if START_SETUP_AP_ON_WIFI_LOSS
    setupRequired = true;
    startSetupAccessPoint();
#else
    setupRequired = false;
    lastWifiRetryMillis = millis();
    setFooterText("Wi-Fi reconnect failed; retrying...");
#endif
    requestRedraw();
    return;
  }

  wifiOk = false;
  wifiConnectInProgress = true;
  wifiConnectStartedAt = millis();
  lastWifiRetryMillis = wifiConnectStartedAt;
  setFooterText("Connecting Wi-Fi: " + cfg.wifiProfiles[profileIndex].ssid + wifiAttemptSuffix(wifiConnectAttemptNumber));
  requestRedraw();
}

void handleWiFiConnectProgress() {
  if (!wifiConnectInProgress) return;

  wl_status_t status = WiFi.status();
  if (status == WL_CONNECTED) {
    String connectedSsid = (wifiConnectProfileIndex >= 0 && wifiConnectProfileIndex < MAX_WIFI_PROFILES) ? cfg.wifiProfiles[wifiConnectProfileIndex].ssid : String("Wi-Fi");
    wifiConnectInProgress = false;
    wifiOk = true;
    setupRequired = false;
    resetWifiConnectRound();
    syncTimeIfNeeded();
    if (apModeActive) stopSetupAccessPoint();
    setFooterText("Wi-Fi OK: " + WiFi.localIP().toString());
    requestRedraw();
    return;
  }

  if (millis() - wifiConnectStartedAt >= WIFI_CONNECT_TIMEOUT_MS) {
    int8_t failedProfile = wifiConnectProfileIndex;
    uint8_t failedAttempt = wifiConnectAttemptNumber;
    uint8_t attemptsPerProfile = wifiAttemptsPerProfile();
    wifiConnectInProgress = false;
    wifiOk = false;
    WiFi.disconnect(false, false);

    if (configLooksValid()) {
      if (failedProfile >= 0 && failedProfile < MAX_WIFI_PROFILES && failedAttempt < attemptsPerProfile) {
        uint8_t nextAttempt = failedAttempt + 1;
        if (beginWifiProfileConnection((uint8_t)failedProfile, "Retrying same saved profile", nextAttempt)) {
          wifiConnectInProgress = true;
          wifiConnectStartedAt = millis();
          lastWifiRetryMillis = wifiConnectStartedAt;
          setFooterText("Connecting Wi-Fi: " + cfg.wifiProfiles[failedProfile].ssid + wifiAttemptSuffix(nextAttempt));
          requestRedraw();
          return;
        }
      }

      if (failedProfile >= 0 && failedProfile < MAX_WIFI_PROFILES) wifiProfileTriedThisRound[failedProfile] = true;
      int8_t nextProfile = findNextVisibleWifiProfileIndex(wifiNextProfileIndex, -1, true);
      if (nextProfile >= 0) {
        if (beginWifiProfileConnection((uint8_t)nextProfile, "Trying next saved profile", 1)) {
          wifiConnectInProgress = true;
          wifiConnectStartedAt = millis();
          lastWifiRetryMillis = wifiConnectStartedAt;
          setFooterText("Connecting Wi-Fi: " + cfg.wifiProfiles[nextProfile].ssid + wifiAttemptSuffix(1));
          requestRedraw();
          return;
        }
      }
    }

#if START_SETUP_AP_ON_WIFI_LOSS
    setupRequired = true;
    currentPage = PAGE_AP;
    startSetupAccessPoint();
    setFooterText(apModeActive ? ("Setup required: " + apSsid + " / http://" + WiFi.softAPIP().toString() + "/") : "Wi-Fi failed");
#else
    setupRequired = false;
    lastWifiRetryMillis = millis();
    setFooterText("Wi-Fi failed; retrying saved profiles...");
#endif
    requestRedraw();
  }
}

bool startSetupAccessPoint() {
#if DISPLAY_BACKEND_IS_DESKTOP
  if (apModeActive) {
    IPAddress ip = WiFi.softAPIP();
    setFooterText("Desktop setup: http://" + ip.toString() + "/");
    return true;
  }

  apSsid = "MMDVM-Display-DESKTOP";
  apModeActive = true;
  IPAddress ip = WiFi.softAPIP();
  setFooterText("Desktop setup: http://" + ip.toString() + "/");
  desktopTrace("[DESKTOP] Setup AP simulated at %s.\n", ip.toString().c_str());
  return true;
#else
  if (apModeActive) {
    IPAddress ip = WiFi.softAPIP();
    setFooterText("Setup AP: " + apSsid + " / " + ip.toString());
    return true;
  }

  WiFi.disconnect(false, false);
  delay(200);
  WiFi.mode(hasConfiguredWifiProfiles() ? WIFI_AP_STA : WIFI_AP);

  String chip = String((uint32_t)(ESP.getEfuseMac() & 0xFFFFFF), HEX);
  chip.toUpperCase();
  while (chip.length() < 6) chip = "0" + chip;
  apSsid = "MMDVM-Display-" + chip;

  bool ok = WiFi.softAP(apSsid.c_str(), apPass.c_str());
  apModeActive = ok;
  if (ok) {
    IPAddress ip = WiFi.softAPIP();
    setFooterText("Setup AP: " + apSsid + " / " + ip.toString());
  } else {
    setFooterText("Setup AP failed");
  }
  return ok;
#endif
}

void stopSetupAccessPoint() {
  if (!apModeActive) return;
  WiFi.softAPdisconnect(true);
  apModeActive = false;
}

int hexNibbleValue(char c) {
  if (c >= '0' && c <= '9') return c - '0';
  if (c >= 'a' && c <= 'f') return c - 'a' + 10;
  if (c >= 'A' && c <= 'F') return c - 'A' + 10;
  return -1;
}

String decodeHexFormValue(const String& hex) {
  if (hex.length() == 0 || (hex.length() % 2) != 0) return "";

  String out;
  out.reserve(hex.length() / 2);
  for (size_t i = 0; i < hex.length(); i += 2) {
    int hi = hexNibbleValue(hex.charAt(i));
    int lo = hexNibbleValue(hex.charAt(i + 1));
    if (hi < 0 || lo < 0) return "";
    out += (char)((hi << 4) | lo);
  }
  return out;
}

String wifiFormArg(const String& name) {
  String hexName = name + "_hex";
  if (server.hasArg(hexName)) {
    String decoded = decodeHexFormValue(server.arg(hexName));
    if (decoded.length() || server.arg(hexName).length() == 0) return decoded;
  }
  return server.arg(name);
}

bool webConfigProtocolV2() {
  return server.hasArg("_config_protocol") && server.arg("_config_protocol") == "2" &&
         server.hasArg("_config_form_complete") && server.arg("_config_form_complete") == "1";
}

bool webConfigSectionRequested(const char* sectionId) {
  String key = String("_save_section_") + sectionId;
  return server.hasArg(key) && server.arg(key) == "1";
}

String previousWifiPasswordForSsid(const String& ssid, const String previousSsids[], const String previousPasses[]) {
  if (!ssid.length()) return "";
  for (uint8_t i = 0; i < MAX_WIFI_PROFILES; i++) {
    if (previousSsids[i] == ssid) return previousPasses[i];
  }
  return "";
}

void readStartPageAfterBootFromForm() {
  if (!server.hasArg("start_page_after_boot")) return;
  cfg.startPageAfterBoot = canonicalStartPageAfterBootValue(server.arg("start_page_after_boot"));
  if (!startPageAfterBootChoiceAvailable(cfg.startPageAfterBoot, false)) cfg.startPageAfterBoot = "mmdvm_live";
}

static const char* WEBUI_INDEX_HTML_PATH = "/webui/index.html";
static const char* WEBUI_MESSAGE_HTML_PATH = "/webui/message.html";
static const char* WEBUI_DVSWITCH_HTML_PATH = "/webui/dvswitch.html";
static const char* WEBUI_SVXLINK_HTML_PATH = "/webui/svxlink.html";
static const char* WEBUI_FRN_HTML_PATH = "/webui/frn.html";
static const char* WEBUI_APRS_HTML_PATH = "/webui/aprs.html";
static const char* WEBUI_HAMQSL_HTML_PATH = "/webui/hamqsl.html";
static const char* WEBUI_SCREEN_MIRROR_HTML_PATH = "/webui/screen-mirror.html";
static const char* WEBUI_ADSB_HTML_PATH = "/webui/adsb.html";
static const char* WEBUI_ALERTS_HTML_PATH = "/webui/alerts.html";
static const char* WEBUI_TARGET_LISTS_HTML_PATH = "/webui/target-lists.html";
static const char* WEBUI_FILES_HTML_PATH = "/webui/files.html";
static const char* WEBUI_OTA_HTML_PATH = "/webui/ota.html";
static const char* WEBUI_APP_JS_PATH = "/webui/app.js";
static const char* WEBUI_BIND_JS_PATH = "/webui/bind.js";
static const char* WEBUI_STYLE_CSS_PATH = "/webui/styles.css";


#ifdef USE_DESKTOP
static String webChunkBuffer;
static String webChunkContentType = "text/html; charset=utf-8";
#endif

void beginChunkedWebResponse(const char* contentType, size_t desktopReserve = 32768) {
#ifdef USE_DESKTOP
  webChunkBuffer = "";
  webChunkBuffer.reserve(desktopReserve);
  webChunkContentType = contentType ? String(contentType) : String("text/plain; charset=utf-8");
#else
  server.setContentLength(CONTENT_LENGTH_UNKNOWN);
  server.send(200, contentType ? contentType : "text/plain; charset=utf-8", "");
#endif
}

void sendWebChunk(const String& chunk) {
  if (!chunk.length()) return;
#ifdef USE_DESKTOP
  webChunkBuffer += chunk;
#else
  server.sendContent(chunk);
  delay(0);
#endif
}

void sendWebChunk(const char* chunk) {
  if (!chunk || !chunk[0]) return;
#ifdef USE_DESKTOP
  webChunkBuffer += chunk;
#else
  server.sendContent(String(chunk));
  delay(0);
#endif
}

void handleWebUiAsset(const char* path, const char* mimeType, bool noCache = false) {
  File f = storageOpen(path, FILE_READ);
  if (!f) {
    server.send(404, "text/plain; charset=utf-8", String("Missing SD WebUI asset: ") + path + "\nCopy the complete supplied /webui directory to the SD-card root.");
    return;
  }
  if (noCache) {
    server.sendHeader("Cache-Control", "no-store, no-cache, must-revalidate, max-age=0");
    server.sendHeader("Pragma", "no-cache");
    server.sendHeader("Expires", "0");
  } else {
    server.sendHeader("Cache-Control", "public, max-age=300");
  }
  server.streamFile(f, mimeType);
  f.close();
}

void handleWebUiPage(const char* path) {
  handleWebUiAsset(path, "text/html; charset=utf-8", true);
}

void handleWebUiIndexPage() { handleWebUiPage(WEBUI_INDEX_HTML_PATH); }
void handleWebUiMessagePage() { handleWebUiPage(WEBUI_MESSAGE_HTML_PATH); }
void handleWebUiAppJs() { handleWebUiAsset(WEBUI_APP_JS_PATH, "application/javascript; charset=utf-8", true); }
void handleWebUiBindJs() { handleWebUiAsset(WEBUI_BIND_JS_PATH, "application/javascript; charset=utf-8", true); }
void handleWebUiStyleCSS() { handleWebUiAsset(WEBUI_STYLE_CSS_PATH, "text/css; charset=utf-8", true); }


static bool webUiCoreAssetPath(const String& path) {
  return path == WEBUI_INDEX_HTML_PATH || path == WEBUI_MESSAGE_HTML_PATH ||
         path == WEBUI_DVSWITCH_HTML_PATH || path == WEBUI_SVXLINK_HTML_PATH || path == WEBUI_FRN_HTML_PATH ||
         path == WEBUI_APRS_HTML_PATH || path == WEBUI_HAMQSL_HTML_PATH ||
         path == WEBUI_SCREEN_MIRROR_HTML_PATH || path == WEBUI_ADSB_HTML_PATH ||
         path == WEBUI_ALERTS_HTML_PATH || path == WEBUI_TARGET_LISTS_HTML_PATH ||
         path == WEBUI_FILES_HTML_PATH || path == WEBUI_OTA_HTML_PATH ||
         path == WEBUI_APP_JS_PATH || path == WEBUI_BIND_JS_PATH ||
         path == WEBUI_STYLE_CSS_PATH;
}

static String webUiMimeTypeForPath(String path) {
  path.toLowerCase();
  if (path.endsWith(".html") || path.endsWith(".htm")) return "text/html; charset=utf-8";
  if (path.endsWith(".css")) return "text/css; charset=utf-8";
  if (path.endsWith(".js") || path.endsWith(".mjs")) return "application/javascript; charset=utf-8";
  if (path.endsWith(".json") || path.endsWith(".map")) return "application/json; charset=utf-8";
  if (path.endsWith(".svg")) return "image/svg+xml";
  if (path.endsWith(".png")) return "image/png";
  if (path.endsWith(".jpg") || path.endsWith(".jpeg")) return "image/jpeg";
  if (path.endsWith(".gif")) return "image/gif";
  if (path.endsWith(".webp")) return "image/webp";
  if (path.endsWith(".ico")) return "image/x-icon";
  if (path.endsWith(".woff2")) return "font/woff2";
  if (path.endsWith(".woff")) return "font/woff";
  if (path.endsWith(".ttf")) return "font/ttf";
  if (path.endsWith(".txt")) return "text/plain; charset=utf-8";
  return "application/octet-stream";
}

static String webUiChildPath(const String& parent, const char* rawName) {
  String name = rawName ? String(rawName) : String();
  name.replace("\\", "/");
  if (!name.length()) return String();
  if (name.startsWith("/webui/")) return name;
  const int slash = name.lastIndexOf('/');
  if (slash >= 0) name = name.substring(slash + 1);
  if (!name.length() || name == "." || name == "..") return String();
  return parent.endsWith("/") ? parent + name : parent + "/" + name;
}

static void registerAdditionalWebUiAssets(const String& directory = "/webui", uint8_t depth = 0) {
  if (depth > 4) return;
  File dir = storageOpen(directory.c_str(), FILE_READ);
  if (!dir || !dir.isDirectory()) {
    if (depth == 0) Serial.println("[WEBUI] SD /webui directory is missing; static pages cannot be served.");
    if (dir) dir.close();
    return;
  }

  File entry = dir.openNextFile();
  while (entry) {
    const String path = webUiChildPath(directory, entry.name());
    const bool isDirectory = entry.isDirectory();
    entry.close();
    if (path.length()) {
      if (isDirectory) {
        registerAdditionalWebUiAssets(path, depth + 1);
      } else if (!webUiCoreAssetPath(path)) {
        const String mimeType = webUiMimeTypeForPath(path);
        server.on(path, HTTP_GET, [path, mimeType]() {
          handleWebUiAsset(path.c_str(), mimeType.c_str(), true);
        });
        Serial.printf("[WEBUI] Registered SD asset %s\n", path.c_str());
      }
    }
    entry = dir.openNextFile();
  }
  dir.close();
}

void endChunkedWebResponse() {
#ifdef USE_DESKTOP
  server.send(200, webChunkContentType, webChunkBuffer);
  webChunkBuffer = "";
#else
  server.sendContent("");
  delay(0);
#endif
}

String jsonEscape(const String& s) {
  String out;
  out.reserve(s.length() + 8);
  for (size_t i = 0; i < s.length(); i++) {
    char c = s.charAt(i);
    switch (c) {
      case '\\': out += "\\\\"; break;
      case '"': out += "\\\""; break;
      case '\n': out += "\\n"; break;
      case '\r': out += "\\r"; break;
      case '\t': out += "\\t"; break;
      default: out += c; break;
    }
  }
  return out;
}

String formatMillisAgoBrief(unsigned long sinceMs) {
  if (!sinceMs) return "Never";
  unsigned long delta = millis() - sinceMs;
  if (delta < 1000UL) return "Just now";
  if (delta < 60000UL) return String(delta / 1000UL) + "s ago";
  if (delta < 3600000UL) return String(delta / 60000UL) + "m ago";
  if (delta < 86400000UL) return String(delta / 3600000UL) + "h ago";
  return String(delta / 86400000UL) + "d ago";
}

String otaFormatBytes(size_t bytes) {
  if (bytes >= 1048576UL) {
    float mb = (float)bytes / 1048576.0f;
    return String(mb, 2) + " MB";
  }
  if (bytes >= 1024UL) {
    float kb = (float)bytes / 1024.0f;
    return String(kb, 1) + " KB";
  }
  return String((uint32_t)bytes) + " B";
}


static void sendWebJsonStringField(const char* name, const String& value, bool& first) {
  if (!first) sendWebChunk(",");
  first = false;
  sendWebChunk(String("\"") + name + "\":\"" + jsonEscape(value) + "\"");
}

static void sendWebJsonBoolField(const char* name, bool value, bool& first) {
  if (!first) sendWebChunk(",");
  first = false;
  sendWebChunk(String("\"") + name + "\":" + (value ? "true" : "false"));
}

static bool sendRawConfigJson() {
  File f = storageOpen(CONFIG_FILE, FILE_READ);
  if (!f) return false;
  char buffer[1025];
  while (f.available() > 0) {
    size_t count = f.read((uint8_t*)buffer, sizeof(buffer) - 1);
    if (!count) break;
    buffer[count] = 0;
    sendWebChunk(buffer);
  }
  f.close();
  return true;
}

void handleWebUiState() {
  sendNoCacheHeaders();
  beginChunkedWebResponse("application/json; charset=utf-8", 49152);
  sendWebChunk("{\"config\":");
  if (!sendRawConfigJson()) sendWebChunk("{}");
  sendWebChunk(",\"runtime\":{");

  bool first = true;
  const String ip = wifiOk ? WiFi.localIP().toString() : (apModeActive ? WiFi.softAPIP().toString() : String("not connected"));
  String backend = canonicalBackendValue(cfg.backend);
  if (!backend.length()) backend = "Pi-Star";
  sendWebJsonStringField("version", String(DISPLAY_VERSION), first);
  sendWebJsonStringField("ip", ip, first);
  sendWebJsonStringField("device", getDisplayDeviceLabel(), first);
  sendWebJsonStringField("backend", backend, first);
  sendWebJsonBoolField("mcp_control_configured", PiStarAdmin::ready(), first);
  sendWebJsonStringField("build", getBuildStamp(), first);
  sendWebJsonStringField("callsign", getDeviceCallsign(), first);
  sendWebJsonBoolField("traffic_supported", MMDVM_ENABLE_AUTOBAHN_TRAFFIC != 0, first);
#if MMDVM_ENABLE_AUTOBAHN_TRAFFIC
  sendWebJsonStringField("traffic_text", trafficFooterDisplayText(), first);
  sendWebJsonStringField("traffic_location_source", trafficState.locationSource.length() ? trafficState.locationSource : String("Waiting"), first);
#endif
  sendWebJsonBoolField("setup_required", setupRequired, first);
  sendWebJsonBoolField("config_ok", configOkState, first);
  sendWebJsonBoolField("wifi_connected", WiFi.status() == WL_CONNECTED, first);
  sendWebJsonBoolField("config_present", storageExists(CONFIG_FILE), first);
  sendWebJsonStringField("frn_status", frnState.statusText, first);
  sendWebJsonBoolField("frn_connected", frnState.connected, first);
  sendWebJsonBoolField("frn_logged_in", frnState.loggedIn, first);
  sendWebJsonStringField("frn_clients", String(frnState.totalClientCount), first);
  sendWebJsonStringField("frn_active", frnActiveName(), first);

  if (!first) sendWebChunk(",");
  first = false;
  sendWebChunk("\"alert_coordinates\":{");
  bool alertFirst = true;
  float alertLat = 0.0f;
  float alertLon = 0.0f;
  String alertSource;
  const bool haveAlertCoordinates = alertConfiguredCoordinates(alertLat, alertLon, &alertSource);
  sendWebJsonBoolField("valid", haveAlertCoordinates, alertFirst);
  if (haveAlertCoordinates) {
    sendWebJsonStringField("source", alertSource, alertFirst);
    sendWebJsonStringField("lat", String(alertLat, 6), alertFirst);
    sendWebJsonStringField("lon", String(alertLon, 6), alertFirst);
  }
  sendWebChunk("}");

  sendWebChunk(",\"ota\":{");
  bool otaFirst = true;
#ifdef USE_DESKTOP
  sendWebJsonBoolField("desktop", true, otaFirst);
#else
  sendWebJsonBoolField("desktop", false, otaFirst);
  const size_t flashChipSize = ESP.getFlashChipSize();
  const size_t sketchSize = ESP.getSketchSize();
  const size_t freeSketch = ESP.getFreeSketchSpace();
  sendWebJsonStringField("flash_chip", otaFormatBytes(flashChipSize), otaFirst);
  sendWebJsonStringField("sketch_size", otaFormatBytes(sketchSize), otaFirst);
  sendWebJsonStringField("free_space", otaFormatBytes(freeSketch), otaFirst);
  sendWebJsonStringField("partition", freeSketch ? String("Detected") : String("Not detected"), otaFirst);
#endif
  sendWebChunk("}");
  sendWebChunk("}}");
  endChunkedWebResponse();
}

String otaErrorText() {
  switch (Update.getError()) {
    case UPDATE_ERROR_OK: return "";
    case UPDATE_ERROR_WRITE: return "Flash write failed.";
    case UPDATE_ERROR_ERASE: return "Flash erase failed.";
    case UPDATE_ERROR_READ: return "Flash read failed.";
    case UPDATE_ERROR_SPACE: return "Not enough free space for this firmware image.";
    case UPDATE_ERROR_SIZE: return "Firmware image size is invalid.";
    case UPDATE_ERROR_STREAM: return "Firmware upload stream failed.";
    case UPDATE_ERROR_MD5: return "Firmware checksum validation failed.";
    case UPDATE_ERROR_MAGIC_BYTE: return "Uploaded file is not a valid ESP firmware image.";
    case UPDATE_ERROR_ACTIVATE: return "Updated firmware could not be activated.";
    case UPDATE_ERROR_NO_PARTITION: return "No OTA app partition available. Flash once by USB with an OTA partition table (ota_0 + ota_1).";
    case UPDATE_ERROR_BAD_ARGUMENT: return "Bad OTA argument.";
    case UPDATE_ERROR_ABORT: return "OTA update aborted.";
    default: return "OTA update failed with error " + String(Update.getError()) + ".";
  }
}

void noteApiFetchResult(bool ok, int statusCode, unsigned long latencyMs) {
  diagnosticsState.lastApiLatencyMs = latencyMs;
  diagnosticsState.lastApiStatusCode = statusCode;
  diagnosticsState.lastFetchMillis = millis();
  if (ok) {
    diagnosticsState.fetchOk++;
    diagnosticsState.consecutiveFetchFailures = 0;
    diagnosticsState.lastFetchSuccessMillis = diagnosticsState.lastFetchMillis;
  } else {
    diagnosticsState.fetchFail++;
    diagnosticsState.consecutiveFetchFailures++;
  }
}

void noteWeatherFetchResult(bool ok, int statusCode) {
  diagnosticsState.lastWeatherAttemptMillis = millis();
  diagnosticsState.lastWeatherHttpCode = statusCode;
  if (ok) {
    diagnosticsState.weatherOk++;
    diagnosticsState.lastWeatherSuccessMillis = diagnosticsState.lastWeatherAttemptMillis;
  } else {
    diagnosticsState.weatherFail++;
  }
}


static void redrawCurrentPageImmediate(bool fullRedraw = true) {
  requestRedraw();
  redrawCurrentPage(fullRedraw);
  footerDirty = false;
  headerClockDirty = false;
  scrollingTextDirty = false;
  uiDirty = false;
}


void noteHamqslFetchResult(bool ok, int statusCode) {
  (void)ok;
  (void)statusCode;
}

void handleOtaPage() {
  handleWebUiPage(WEBUI_OTA_HTML_PATH);
}

void handleOtaUpload() {
  HTTPUpload& upload = server.upload();

  if (upload.status == UPLOAD_FILE_START) {
    otaUpdateSuccessful = false;
    otaRestartAt = 0;
    otaLastError = "";
    otaHeaderChecked = false;
    otaBytesWritten = 0;
    otaExpectedSize = 0;
    if (server.hasArg("size")) {
      uint64_t parsedSize = strtoull(server.arg("size").c_str(), nullptr, 10);
      if (parsedSize > 0 && parsedSize <= (uint64_t)((size_t)-1)) {
        otaExpectedSize = (size_t)parsedSize;
      }
    }

    String fn = upload.filename;
    fn.toLowerCase();

    if (!fn.endsWith(".bin")) {
      otaLastError = "Invalid OTA file. Upload only the application .bin file, not .ino, .zip, .bin.gz, bootloader, partitions, or merged-flash files.";
      return;
    }
    if (fn.indexOf("bootloader") >= 0 || fn.indexOf("partitions") >= 0 || fn.indexOf(".boot.") >= 0) {
      otaLastError = "Invalid OTA component image. Select the main application .bin, not bootloader, partitions or boot_app0.";
      return;
    }
    if (fn.indexOf("-factory") >= 0) {
      otaLastError = "Factory firmware is for USB flashing and must not be uploaded through OTA. Select the matching -ota application .bin.";
      return;
    }
#ifndef USE_DESKTOP
    size_t runningOtaSpace = ESP.getFreeSketchSpace();
    if (fn.indexOf("ota8mb") >= 0 && (runningOtaSpace < 3000000UL || runningOtaSpace > 6000000UL)) {
      otaLastError = "The selected ota8mb image does not match the currently installed OTA partition layout. USB-flash the matching 8MB factory/OTA partition set first.";
      return;
    }
    if (fn.indexOf("ota16mb") >= 0 && runningOtaSpace < 6000000UL) {
      otaLastError = "The selected ota16mb image does not match the currently installed OTA partition layout. USB-flash the matching 16MB factory/OTA partition set first.";
      return;
    }
#endif

#if DISPLAY_BACKEND == DISPLAY_BACKEND_2432S028R
  #if CYD_TFT_CONTROLLER == CYD_TFT_CONTROLLER_ST7789
    if (fn.indexOf("ili9341") >= 0) {
      otaLastError = "Wrong CYD firmware: this device uses ST7789, but the selected filename says ILI9341. Upload the esp32-2432S028R-ST7789 OTA application image.";
      return;
    }
  #elif CYD_TFT_CONTROLLER == CYD_TFT_CONTROLLER_ILI9341
    if (fn.indexOf("st7789") >= 0) {
      otaLastError = "Wrong CYD firmware: this device uses ILI9341, but the selected filename says ST7789. Upload the matching esp32-2432S028R-ILI9341 OTA application image.";
      return;
    }
    #if CYD_ILI9341_V2
      if (fn.indexOf("ili9341") >= 0 && fn.indexOf("v2") < 0) {
        otaLastError = "Wrong CYD ILI9341 variant: this device is the ILI9341-2/V2 build. Select the firmware filename containing ILI9341-V2.";
        return;
      }
    #else
      if (fn.indexOf("ili9341-v2") >= 0 || fn.indexOf("ili9341_v2") >= 0) {
        otaLastError = "Wrong CYD ILI9341 variant: this device uses the standard ILI9341 build, not ILI9341-V2.";
        return;
      }
    #endif
  #endif
#endif

    size_t otaBeginSize = otaExpectedSize ? otaExpectedSize : UPDATE_SIZE_UNKNOWN;
#ifndef USE_DESKTOP
    bool otaBeginOk = Update.begin(otaBeginSize, U_FLASH);
#else
    bool otaBeginOk = Update.begin(otaBeginSize);
#endif
    if (!otaBeginOk) {
      otaLastError = otaErrorText();
#ifndef USE_DESKTOP
      if (!otaLastError.length() && ESP.getFreeSketchSpace() == 0) {
        otaLastError = "No OTA app partition/free sketch space detected. Flash once by USB with an OTA partition table.";
      }
#endif
    }
  } else if (upload.status == UPLOAD_FILE_WRITE) {
    if (!otaLastError.length()) {
      if (!otaHeaderChecked) {
        otaHeaderChecked = true;
        if (upload.currentSize < 1 || upload.buf[0] != 0xE9) {
          otaLastError = "Invalid ESP32 application image. The first byte is not 0xE9. Do not upload source, zip, gzip, bootloader, partition-table, or merged-flash images via OTA.";
          Update.abort();
          return;
        }
      }

      size_t written = Update.write(upload.buf, upload.currentSize);
      otaBytesWritten += written;
      if (written != upload.currentSize) {
        otaLastError = otaErrorText();
      }
    }
  } else if (upload.status == UPLOAD_FILE_END) {
    if (!otaLastError.length()) {
      if (otaBytesWritten == 0) {
        otaLastError = "OTA upload ended with zero bytes written.";
        Update.abort();
      } else if (otaExpectedSize && otaBytesWritten != otaExpectedSize) {
        otaLastError = "OTA upload size mismatch. Expected " + otaFormatBytes(otaExpectedSize) + ", wrote " + otaFormatBytes(otaBytesWritten) + ".";
        Update.abort();
      } else if (Update.end(true)) {
        otaUpdateSuccessful = true;
        otaRestartAt = millis() + 3500UL;
      } else {
        otaLastError = otaErrorText();
      }
    }
  } else if (upload.status == UPLOAD_FILE_ABORTED) {
    otaLastError = "Upload aborted.";
    Update.abort();
  }
}

void handleOtaUpdate() {
  server.sendHeader("Connection", "close");
  if (otaUpdateSuccessful) {
    sendWebMessagePage("Firmware updated", "The firmware image was written successfully.", "The device will reboot automatically in a few seconds. Reload the web UI after the reboot finishes.", false);
  } else {
    sendWebMessagePage("OTA update failed", otaLastError.length() ? otaLastError : String("The firmware upload could not be applied."), "Verify that the uploaded .bin matches this board and try again.", true);
  }
}


void handleRoot() {
  handleWebUiIndexPage();
}

void applyThemeFromWebForm() {
  struct ThemeField {
    const char* name;
    uint16_t* value;
  } fields[] = {
    { "bg", &theme.bg }, { "panel", &theme.panel }, { "panel2", &theme.panel2 },
    { "border", &theme.border }, { "text", &theme.text }, { "subtext", &theme.subtext },
    { "accent", &theme.accent }, { "good", &theme.good }, { "warn", &theme.warn },
    { "bad", &theme.bad }, { "live", &theme.live }, { "rx", &theme.rx },
    { "tx", &theme.tx }, { "tabIdle", &theme.tabIdle }, { "tabActive", &theme.tabActive }
  };

  for (ThemeField& field : fields) {
    if (!server.hasArg(field.name)) continue;
    uint16_t parsed;
    if (parseHexColor(server.arg(field.name), parsed)) *field.value = parsed;
  }
}

void handleSave() {
  if (!webConfigProtocolV2()) {
    sendWebMessagePage(
        "Configuration not saved",
        "The WebUI save request was incomplete or came from an older cached page.",
        "No settings were changed. Refresh the page so the current app.js/bind.js load, then try again.",
        true);
    return;
  }

  if (!loadConfig() && storageExists(CONFIG_FILE)) {
    File verify = storageOpen(CONFIG_FILE, FILE_READ);
    if (!verify) {
      sendWebMessagePage("Configuration not saved", "The existing config could not be opened.", "No settings were changed.", true);
      return;
    }
    DynamicJsonDocument verifyDoc(CONFIG_JSON_DOC_CAPACITY);
    DeserializationError verifyErr = deserializeJson(verifyDoc, verify);
    verify.close();
    if (verifyErr || !verifyDoc.is<JsonObject>()) {
      sendWebMessagePage("Configuration not saved", "The existing config.json is not valid JSON.", "Repair or import a valid config before saving from the WebUI.", true);
      return;
    }
  }

  const bool saveSystem = webConfigSectionRequested("system");
  const bool saveMmdvm = webConfigSectionRequested("mmdvm");
  const bool saveQuick = webConfigSectionRequested("quick_actions");
  const bool saveNetwork = webConfigSectionRequested("network");
  const bool saveWifi = webConfigSectionRequested("wifi");
  const bool saveDisplay = webConfigSectionRequested("display");
  const bool saveWeather = webConfigSectionRequested("weather");
#if MMDVM_ENABLE_AUTOBAHN_TRAFFIC
  const bool saveTraffic = webConfigSectionRequested("traffic");
#else
  const bool saveTraffic = false;
#endif
  const bool saveLookup = webConfigSectionRequested("lookup");
  const bool saveTheme = webConfigSectionRequested("theme");
  const bool anySection = saveSystem || saveMmdvm || saveQuick || saveNetwork || saveWifi ||
                          saveDisplay || saveWeather || saveTraffic || saveLookup || saveTheme;

  if (!anySection) {
    sendWebMessagePage("No changes to save", "No configuration section was edited.", "Your saved configuration was left unchanged.", false);
    return;
  }

  if (saveSystem) {
    cfg.backend = canonicalBackendValue(server.arg("backend"));
    if (!cfg.backend.length()) cfg.backend = "Pi-Star";
    cfg.deviceCallsign = trimSafe(server.arg("device_callsign"));
    readStartPageAfterBootFromForm();
  }

  if (saveMmdvm) {
    cfg.pistarHost = trimSafe(server.arg("pistar_host"));
    cfg.touchModeSshEnabled = server.hasArg("touch_mode_ssh_enabled");
    cfg.pistarSshUser = trimSafe(server.arg("pistar_ssh_user"));
    if (!cfg.pistarSshUser.length()) cfg.pistarSshUser = "pi-star";
    cfg.pistarSshPass = server.arg("pistar_ssh_pass");
    int sshPortValue = server.arg("pistar_ssh_port").toInt();
    cfg.pistarSshPort = (sshPortValue <= 0) ? 22 : constrain(sshPortValue, 1, 65535);
  }

  if (saveQuick) {
    for (uint8_t i = 0; i < QUICK_ACTION_SLOT_COUNT; i++) {
      String prefix = String("quick_action_") + String(i + 1) + String("_");
      cfg.quickActions[i].enabled = server.hasArg(prefix + "enabled");
      cfg.quickActions[i].useSudo = server.hasArg(prefix + "use_sudo");
      cfg.quickActions[i].label = trimSafe(server.arg(prefix + "label"));
      cfg.quickActions[i].command = trimSafe(server.arg(prefix + "command"));
      if (!cfg.quickActions[i].label.length() || !cfg.quickActions[i].command.length()) cfg.quickActions[i].enabled = false;
    }
  }

  if (saveNetwork) {
    cfg.refreshMs = server.arg("refresh_ms").toInt();
    cfg.callsignHoldMs = server.arg("callsign_hold_ms").toInt();
    cfg.apiUtcToLocalTime = server.hasArg("api_utc_to_local_time");
    cfg.timezoneTz = trimSafe(server.arg("timezone_tz"));
    if (!cfg.timezoneTz.length()) cfg.timezoneTz = String(DEFAULT_TZ_RULE);
  }

  if (saveWifi) {
    String previousSsids[MAX_WIFI_PROFILES];
    String previousPasses[MAX_WIFI_PROFILES];
    for (uint8_t i = 0; i < MAX_WIFI_PROFILES; i++) {
      previousSsids[i] = cfg.wifiProfiles[i].ssid;
      previousPasses[i] = cfg.wifiProfiles[i].pass;
    }

    clearWifiProfiles();
    for (uint8_t i = 0; i < MAX_WIFI_PROFILES; i++) {
      String n = String(i + 1);
      String ssid = wifiFormArg(String("wifi_ssid_") + n);
      String pass = wifiFormArg(String("wifi_pass_") + n);
      ssid = trimSafe(ssid);
      if (ssid.length() && !pass.length()) pass = previousWifiPasswordForSsid(ssid, previousSsids, previousPasses);
      addWifiProfile(ssid, pass);
    }
    syncLegacyWifiFieldsFromProfiles();
    int wifiRetryCount = server.hasArg("wifi_retries_per_profile") ? server.arg("wifi_retries_per_profile").toInt() : cfg.wifiRetriesPerProfile;
    cfg.wifiRetriesPerProfile = constrain(wifiRetryCount, WIFI_PROFILE_RETRY_COUNT_MIN, WIFI_PROFILE_RETRY_COUNT_MAX);
  }

  if (saveDisplay) {
    cfg.themeColor = server.arg("theme_color");
    cfg.brightness = constrain(server.arg("brightness").toInt(), 0, 255);
    cfg.flipScreen = server.hasArg("flip_screen");
    cfg.desktopCursorVisible = server.hasArg("desktop_cursor_visible");
    cfg.scrollingTextEnabled = server.hasArg("scrolling_text_enabled");
    cfg.screensaverEnabled = server.hasArg("screensaver_enabled");
    cfg.wxscreensaverEnabled = server.hasArg("wx_screensaver_enabled"); /* DL3EL */
    cfg.screensaverTimeoutMs = max(5000L, server.arg("screensaver_timeout_ms").toInt());
    cfg.screensaverDimBrightness = constrain(server.arg("screensaver_dim_brightness").toInt(), 0, 255);
  }

  if (saveWeather) {
    cfg.weatherEnabled = server.hasArg("weather_enabled");
    cfg.weatherRefreshMinutes = constrain((uint16_t)server.arg("weather_refresh_minutes").toInt(), (uint16_t)1, (uint16_t)1440);
    cfg.weatherLat = trimSafe(server.arg("weather_lat"));
    cfg.weatherLon = trimSafe(server.arg("weather_lon"));
    cfg.weatherApiKey = trimSafe(server.arg("weather_api_key"));
  }

#if MMDVM_ENABLE_AUTOBAHN_TRAFFIC
  if (saveTraffic) {
    cfg.trafficEnabled = server.hasArg("traffic_enabled");
    cfg.trafficRefreshMinutes = constrain((uint16_t)server.arg("traffic_refresh_minutes").toInt(), TRAFFIC_REFRESH_MINUTES_MIN, TRAFFIC_REFRESH_MINUTES_MAX);
    cfg.trafficRadiusKm = constrain((uint16_t)server.arg("traffic_radius_km").toInt(), TRAFFIC_RADIUS_KM_MIN, TRAFFIC_RADIUS_KM_MAX);
    cfg.trafficLocationSource = canonicalTrafficLocationSource(server.arg("traffic_location_source"));
    cfg.trafficLat = trimSafe(server.arg("traffic_lat"));
    cfg.trafficLon = trimSafe(server.arg("traffic_lon"));
    cfg.trafficRoads = trimSafe(server.arg("traffic_roads"));
    if (!cfg.trafficRoads.length()) cfg.trafficRoads = String(TRAFFIC_DEFAULT_ROADS);
  }
#endif

  if (saveLookup) {
    cfg.radioIdLookupEnabled = server.hasArg("radioid_lookup_enabled");
    cfg.radioIdUsersApiBase = trimSafe(server.arg("radioid_users_api_base"));
    if (!cfg.radioIdUsersApiBase.length()) cfg.radioIdUsersApiBase = String(RADIOID_USERS_API_BASE_DEFAULT);
  }

  if (saveTheme) applyThemeFromWebForm();

  bool saveOk = saveConfigToFile(!saveWifi);
  if (!saveOk) {
    server.send(500, "text/plain", "Failed to save config safely; previous config was kept");
    return;
  }

  applyConfigAfterLoad();

  sendWebMessagePage(
      "Configuration saved",
      "Only the configuration sections you edited were updated.",
      saveWifi ? "Wi-Fi profiles were updated together with the selected settings." : "Saved Wi-Fi profiles were left untouched.",
      false);
}

void sendWebMessagePage(const String& title, const String& lead, const String& detail, bool isError) {
  String location = "/webui/index.html?message=1&error=" + String(isError ? "1" : "0");
  location += "&title=" + urlEncodeComponent(title);
  location += "&lead=" + urlEncodeComponent(lead);
  if (detail.length()) location += "&detail=" + urlEncodeComponent(detail);
  server.sendHeader("Location", location);
  server.send(303, "text/plain; charset=utf-8", "");
}

void sendNoCacheHeaders() {
  server.sendHeader("Cache-Control", "no-store, no-cache, must-revalidate, max-age=0");
  server.sendHeader("Pragma", "no-cache");
  server.sendHeader("Expires", "0");
}

#ifndef FILE_MANAGER_MAX_EDIT_BYTES
  #define FILE_MANAGER_MAX_EDIT_BYTES 65536UL
#endif

static File fileManagerUploadFile;
static String fileManagerUploadPath;
static String fileManagerUploadDir;
static String fileManagerUploadName;
static String fileManagerUploadError;
static size_t fileManagerUploadBytes = 0;
static bool fileManagerUploadExtractZip = false;

#ifndef FILE_MANAGER_ZIP_MAX_ENTRIES
  #define FILE_MANAGER_ZIP_MAX_ENTRIES 512
#endif
#ifndef FILE_MANAGER_ZIP_MAX_EXTRACT_BYTES
  #define FILE_MANAGER_ZIP_MAX_EXTRACT_BYTES (32UL * 1024UL * 1024UL)
#endif
#ifndef FILE_MANAGER_ZIP_BUFFER_BYTES
  #define FILE_MANAGER_ZIP_BUFFER_BYTES 2048
#endif

String fileManagerBaseName(const String& path) {
  int slash = path.lastIndexOf('/');
  if (slash >= 0) return path.substring(slash + 1);
  return path;
}

String fileManagerParentPath(const String& path) {
  String p = path;
  if (!p.length() || p == "/") return "/";
  while (p.length() > 1 && p.endsWith("/")) p.remove(p.length() - 1);
  int slash = p.lastIndexOf('/');
  if (slash <= 0) return "/";
  return p.substring(0, slash);
}

String fileManagerNormalizePath(String path, bool allowRoot = true) {
  path.trim();
  path.replace('\\', '/');
  if (!path.length()) path = "/";
  if (!path.startsWith("/")) path = "/" + path;
  while (path.indexOf("//") >= 0) path.replace("//", "/");
  if (path.indexOf("/../") >= 0 || path.endsWith("/..") || path.startsWith("/..") || path.indexOf("/./") >= 0 || path.endsWith("/.")) return "";
  while (path.length() > 1 && path.endsWith("/")) path.remove(path.length() - 1);
  if (!allowRoot && path == "/") return "";
  return path;
}

String fileManagerSafeName(String name) {
  name.trim();
  name.replace('\\', '_');
  name.replace('/', '_');
  name.replace(':', '_');
  name.replace('*', '_');
  name.replace('?', '_');
  name.replace('"', '_');
  name.replace('<', '_');
  name.replace('>', '_');
  name.replace('|', '_');
  while (name.indexOf("..") >= 0) name.replace("..", "_");
  return name;
}

String fileManagerJoinPath(const String& dir, const String& name) {
  String base = fileManagerNormalizePath(dir);
  String safeName = fileManagerSafeName(name);
  if (!base.length() || !safeName.length()) return "";
  if (base == "/") return "/" + safeName;
  return base + "/" + safeName;
}

String fileManagerByteText(size_t bytes) {
  if (bytes >= 1048576UL) return String((float)bytes / 1048576.0f, 2) + " MB";
  if (bytes >= 1024UL) return String((float)bytes / 1024.0f, 1) + " KB";
  return String((uint32_t)bytes) + " B";
}

String fileManagerMimeType(const String& path) {
  String p = path;
  p.toLowerCase();
  if (p.endsWith(".html") || p.endsWith(".htm")) return "text/html";
  if (p.endsWith(".css")) return "text/css";
  if (p.endsWith(".js")) return "application/javascript";
  if (p.endsWith(".json")) return "application/json";
  if (p.endsWith(".txt") || p.endsWith(".log") || p.endsWith(".csv") || p.endsWith(".ini") || p.endsWith(".cfg")) return "text/plain";
  if (p.endsWith(".png")) return "image/png";
  if (p.endsWith(".jpg") || p.endsWith(".jpeg")) return "image/jpeg";
  if (p.endsWith(".gif")) return "image/gif";
  if (p.endsWith(".svg")) return "image/svg+xml";
  if (p.endsWith(".ico")) return "image/x-icon";
  if (p.endsWith(".pdf")) return "application/pdf";
  if (p.endsWith(".zip")) return "application/zip";
  return "application/octet-stream";
}

void fileManagerSendJson(int code, const String& json) {
  server.sendHeader("Cache-Control", "no-store, no-cache, must-revalidate, max-age=0");
  server.send(code, "application/json", json);
}

void fileManagerSendError(int code, const String& message) {
  fileManagerSendJson(code, String("{\"ok\":false,\"error\":\"") + jsonEscape(message) + "\"}");
}

bool fileManagerRemoveRecursive(const String& path) {
  String p = fileManagerNormalizePath(path, false);
  if (!p.length()) return false;

  File f = storageOpen(p.c_str(), FILE_READ);
  if (!f) return storageRemove(p.c_str());

  if (!f.isDirectory()) {
    f.close();
    return storageRemove(p.c_str());
  }

  File child = f.openNextFile();
  while (child) {
    String childName = String(child.name());
    String childPath = childName.startsWith("/") ? childName : fileManagerJoinPath(p, childName);
    child.close();
    if (!fileManagerRemoveRecursive(childPath)) {
      f.close();
      return false;
    }
    child = f.openNextFile();
    delay(0);
  }
  f.close();
  return storageRmdir(p.c_str());
}

void handleFileManagerList() {
  String path = fileManagerNormalizePath(server.hasArg("p") ? server.arg("p") : String("/"));
  if (!path.length()) { fileManagerSendError(400, "Invalid path."); return; }

  File dir = storageOpen(path.c_str(), FILE_READ);
  if (!dir || !dir.isDirectory()) {
    if (dir) dir.close();
    fileManagerSendError(404, "Folder not found.");
    return;
  }

  String json;
  json.reserve(12000);
  json += "{\"ok\":true";
  json += ",\"path\":\"" + jsonEscape(path) + "\"";
  json += ",\"parent\":\"" + jsonEscape(fileManagerParentPath(path)) + "\"";
  json += ",\"items\":[";

  bool first = true;
  File entry = dir.openNextFile();
  while (entry) {
    String rawName = String(entry.name());
    String entryPath = rawName.startsWith("/") ? fileManagerNormalizePath(rawName) : fileManagerJoinPath(path, rawName);
    String name = fileManagerBaseName(entryPath);
    bool isDir = entry.isDirectory();
    size_t size = isDir ? 0 : entry.size();
    if (name.length() && entryPath.length()) {
      if (!first) json += ",";
      first = false;
      json += "{";
      json += "\"name\":\"" + jsonEscape(name) + "\",";
      json += "\"path\":\"" + jsonEscape(entryPath) + "\",";
      json += "\"dir\":" + String(isDir ? "true" : "false") + ",";
      json += "\"size\":" + String((uint32_t)size) + ",";
      json += "\"sizeText\":\"" + jsonEscape(isDir ? String("Folder") : fileManagerByteText(size)) + "\"";
      json += "}";
    }
    entry.close();
    entry = dir.openNextFile();
    delay(0);
  }
  dir.close();
  json += "]}";
  fileManagerSendJson(200, json);
}

void handleFileManagerDownload() {
  String path = fileManagerNormalizePath(server.hasArg("p") ? server.arg("p") : String(""), false);
  if (!path.length()) { server.send(400, "text/plain", "Invalid path"); return; }

  File f = storageOpen(path.c_str(), FILE_READ);
  if (!f || f.isDirectory()) {
    if (f) f.close();
    server.send(404, "text/plain", "File not found");
    return;
  }

  String downloadName = fileManagerBaseName(path);
  if (!downloadName.length()) downloadName = "download.bin";
  server.sendHeader("Cache-Control", "no-store");
  server.sendHeader("Content-Disposition", "attachment; filename=\"" + downloadName + "\"");
  server.streamFile(f, fileManagerMimeType(path));
  f.close();
}

void handleFileManagerRead() {
  String path = fileManagerNormalizePath(server.hasArg("p") ? server.arg("p") : String(""), false);
  if (!path.length()) { server.send(400, "text/plain", "Invalid path"); return; }

  File f = storageOpen(path.c_str(), FILE_READ);
  if (!f || f.isDirectory()) {
    if (f) f.close();
    server.send(404, "text/plain", "File not found");
    return;
  }
  size_t bytes = f.size();
  if (bytes > FILE_MANAGER_MAX_EDIT_BYTES) {
    f.close();
    server.send(413, "text/plain", "File is too large for browser editing on the ESP32. Download it instead.");
    return;
  }
  String body = f.readString();
  f.close();
  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "text/plain; charset=utf-8", body);
}

void handleFileManagerSave() {
  String path = fileManagerNormalizePath(server.hasArg("p") ? server.arg("p") : String(""), false);
  if (!path.length()) { fileManagerSendError(400, "Invalid path."); return; }
  if (!server.hasArg("content")) { fileManagerSendError(400, "Missing file content."); return; }

  String content = server.arg("content");
  if (content.length() > FILE_MANAGER_MAX_EDIT_BYTES) {
    fileManagerSendError(413, "File is too large for browser editing on this ESP32.");
    return;
  }

  String tmpPath = path + ".tmpwrite";
  storageRemove(tmpPath.c_str());
  File out = storageOpen(tmpPath.c_str(), FILE_WRITE);
  if (!out) { fileManagerSendError(500, "Could not open temporary file for writing."); return; }
  size_t written = out.print(content);
  out.close();
  if (written != content.length()) {
    storageRemove(tmpPath.c_str());
    fileManagerSendError(500, "Could not write the full file.");
    return;
  }

  storageRemove(path.c_str());
  if (!storageRename(tmpPath.c_str(), path.c_str())) {
    storageRemove(tmpPath.c_str());
    fileManagerSendError(500, "Could not replace the original file.");
    return;
  }

  fileManagerSendJson(200, "{\"ok\":true}");
}

void handleFileManagerDelete() {
  String path = fileManagerNormalizePath(server.hasArg("p") ? server.arg("p") : String(""), false);
  if (!path.length()) { fileManagerSendError(400, "Invalid path."); return; }
  if (path == CONFIG_FILE || path == IMPORT_CONFIG_TEMP_FILE) {
    fileManagerSendError(403, "This protected system file cannot be deleted from the file manager.");
    return;
  }

  if (!fileManagerRemoveRecursive(path)) {
    fileManagerSendError(500, "Delete failed.");
    return;
  }
  fileManagerSendJson(200, "{\"ok\":true}");
}

void handleFileManagerMkdir() {
  String dir = fileManagerNormalizePath(server.hasArg("dir") ? server.arg("dir") : String("/"));
  String name = fileManagerSafeName(server.hasArg("name") ? server.arg("name") : String(""));
  String path = fileManagerJoinPath(dir, name);
  if (!dir.length() || !name.length() || !path.length()) { fileManagerSendError(400, "Invalid folder name."); return; }
  if (!storageMkdir(path.c_str())) { fileManagerSendError(500, "Could not create folder."); return; }
  fileManagerSendJson(200, "{\"ok\":true}");
}

void handleFileManagerRename() {
  String path = fileManagerNormalizePath(server.hasArg("p") ? server.arg("p") : String(""), false);
  String name = fileManagerSafeName(server.hasArg("name") ? server.arg("name") : String(""));
  String toPath = fileManagerJoinPath(fileManagerParentPath(path), name);
  if (!path.length() || !name.length() || !toPath.length()) { fileManagerSendError(400, "Invalid rename request."); return; }
  if (storageExists(toPath.c_str())) { fileManagerSendError(409, "A file or folder with that name already exists."); return; }
  if (!storageRename(path.c_str(), toPath.c_str())) { fileManagerSendError(500, "Rename failed."); return; }
  fileManagerSendJson(200, String("{\"ok\":true,\"path\":\"") + jsonEscape(toPath) + "\"}");
}


#if FILE_MANAGER_ENABLE_ZIP
uint16_t fileManagerZipReadLe16(const uint8_t* p) {
  return (uint16_t)p[0] | ((uint16_t)p[1] << 8);
}

uint32_t fileManagerZipReadLe32(const uint8_t* p) {
  return (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

bool fileManagerSeekRead(fs::File& f, uint32_t pos, uint8_t* buf, size_t len) {
  if (!f.seek(pos)) return false;
  return (size_t)f.read(buf, len) == len;
}

bool fileManagerPathIsDirectory(const String& path) {
  String p = fileManagerNormalizePath(path);
  if (!p.length()) return false;
  if (p == "/") return true;
  File f = storageOpen(p.c_str(), FILE_READ);
  bool ok = f && f.isDirectory();
  if (f) f.close();
  return ok;
}

bool fileManagerEnsureDirectory(const String& path, String& err) {
  String p = fileManagerNormalizePath(path);
  if (!p.length()) { err = "Invalid folder path in ZIP."; return false; }
  if (p == "/") return true;

  String cur = "";
  int start = 1;
  while (start <= (int)p.length()) {
    int slash = p.indexOf('/', start);
    String part = slash < 0 ? p.substring(start) : p.substring(start, slash);
    if (part.length()) {
      cur += "/" + part;
      if (storageExists(cur.c_str())) {
        if (!fileManagerPathIsDirectory(cur)) {
          err = "A file blocks ZIP folder " + cur + ".";
          return false;
        }
      } else if (!storageMkdir(cur.c_str())) {
        err = "Could not create ZIP folder " + cur + ".";
        return false;
      }
    }
    if (slash < 0) break;
    start = slash + 1;
    delay(0);
  }
  return true;
}

bool fileManagerZipNameLooksSafe(const String& rel) {
  if (!rel.length()) return false;
  if (rel.startsWith("/") || rel.startsWith("\\")) return false;
  if (rel.indexOf(':') >= 0) return false;
  for (int i = 0; i < (int)rel.length(); i++) {
    char c = rel.charAt(i);
    if ((uint8_t)c < 32) return false;
  }
  return true;
}

bool fileManagerZipShouldSkip(String rel) {
  rel.replace('\\', '/');
  String low = rel;
  low.toLowerCase();
  return low.startsWith("__macosx/") || low.endsWith("/.ds_store") || low == ".ds_store";
}

bool fileManagerZipTargetPath(const String& destDir, const String& zipName, String& outPath, bool& isDir, String& err) {
  String rel = zipName;
  rel.replace('\\', '/');
  isDir = rel.endsWith("/");
  if (!fileManagerZipNameLooksSafe(rel)) {
    err = "ZIP entry uses an unsafe path: " + zipName;
    return false;
  }

  String base = fileManagerNormalizePath(destDir);
  if (!base.length()) { err = "Invalid destination folder."; return false; }
  String cur = base;
  int start = 0;
  bool added = false;
  while (start <= (int)rel.length()) {
    int slash = rel.indexOf('/', start);
    String part = slash < 0 ? rel.substring(start) : rel.substring(start, slash);
    part.trim();
    if (part.length() && part != ".") {
      if (part == "..") {
        err = "ZIP entry tries to leave the destination folder: " + zipName;
        return false;
      }
      String safe = fileManagerSafeName(part);
      if (!safe.length()) {
        err = "ZIP entry has an invalid name: " + zipName;
        return false;
      }
      cur = (cur == "/") ? ("/" + safe) : (cur + "/" + safe);
      added = true;
    }
    if (slash < 0) break;
    start = slash + 1;
  }

  if (!added) {
    err = "ZIP entry has an empty path.";
    return false;
  }
  outPath = fileManagerNormalizePath(cur, false);
  if (!outPath.length()) { err = "ZIP entry resolved to an invalid SD path."; return false; }
  return true;
}

bool fileManagerZipPrepareOutput(const String& targetPath, fs::File& out, String& err) {
  if (!fileManagerEnsureDirectory(fileManagerParentPath(targetPath), err)) return false;
  if (storageExists(targetPath.c_str())) {
    File existing = storageOpen(targetPath.c_str(), FILE_READ);
    bool isDir = existing && existing.isDirectory();
    if (existing) existing.close();
    if (isDir) {
      err = "A folder already exists where ZIP wants to write " + targetPath + ".";
      return false;
    }
    storageRemove(targetPath.c_str());
  }
  out = storageOpen(targetPath.c_str(), FILE_WRITE);
  if (!out) {
    err = "Could not create extracted file " + targetPath + ".";
    return false;
  }
  return true;
}

bool fileManagerZipExtractStored(fs::File& zip, uint32_t dataOffset, uint32_t compSize, uint32_t expectedCrc, const String& targetPath, uint32_t& writtenBytes, String& err) {
  File out;
  if (!fileManagerZipPrepareOutput(targetPath, out, err)) return false;
  uint8_t* buf = (uint8_t*)malloc(FILE_MANAGER_ZIP_BUFFER_BYTES);
  if (!buf) {
    out.close();
    storageRemove(targetPath.c_str());
    err = "Not enough RAM for ZIP extraction.";
    return false;
  }

  uint32_t remaining = compSize;
  uint32_t pos = dataOffset;
  uint32_t crc = (uint32_t)crc32(0L, Z_NULL, 0);
  writtenBytes = 0;
  while (remaining > 0) {
    size_t want = remaining > FILE_MANAGER_ZIP_BUFFER_BYTES ? FILE_MANAGER_ZIP_BUFFER_BYTES : remaining;
    if (!zip.seek(pos)) { err = "Could not seek inside ZIP file."; break; }
    size_t got = zip.read(buf, want);
    if (got != want) { err = "ZIP file ended unexpectedly."; break; }
    size_t wr = out.write(buf, got);
    if (wr != got) { err = "Could not write extracted file to SD card."; break; }
    crc = (uint32_t)crc32(crc, buf, got);
    writtenBytes += got;
    remaining -= got;
    pos += got;
    delay(0);
  }
  free(buf);
  out.close();

  if (err.length()) {
    storageRemove(targetPath.c_str());
    return false;
  }
  if (crc != expectedCrc) {
    storageRemove(targetPath.c_str());
    err = "CRC check failed for " + targetPath + ".";
    return false;
  }
  return true;
}

bool fileManagerZipExtractDeflated(fs::File& zip, uint32_t dataOffset, uint32_t compSize, uint32_t uncompSize, uint32_t expectedCrc, const String& targetPath, uint32_t& writtenBytes, String& err) {
  File out;
  if (!fileManagerZipPrepareOutput(targetPath, out, err)) return false;
  uint8_t* inBuf = (uint8_t*)malloc(FILE_MANAGER_ZIP_BUFFER_BYTES);
  uint8_t* outBuf = (uint8_t*)malloc(FILE_MANAGER_ZIP_BUFFER_BYTES);
  if (!inBuf || !outBuf) {
    if (inBuf) free(inBuf);
    if (outBuf) free(outBuf);
    out.close();
    storageRemove(targetPath.c_str());
    err = "Not enough RAM for ZIP extraction.";
    return false;
  }

  z_stream zs;
  memset(&zs, 0, sizeof(zs));
  int zret = inflateInit2(&zs, -MAX_WBITS);
  if (zret != Z_OK) {
    free(inBuf);
    free(outBuf);
    out.close();
    storageRemove(targetPath.c_str());
    err = "Could not start ZIP deflate decoder.";
    return false;
  }

  uint32_t remaining = compSize;
  uint32_t pos = dataOffset;
  uint32_t crc = (uint32_t)crc32(0L, Z_NULL, 0);
  writtenBytes = 0;
  bool ok = true;
  bool streamEnded = false;

  while (remaining > 0 && ok && !streamEnded) {
    size_t want = remaining > FILE_MANAGER_ZIP_BUFFER_BYTES ? FILE_MANAGER_ZIP_BUFFER_BYTES : remaining;
    if (!zip.seek(pos)) { err = "Could not seek inside ZIP file."; ok = false; break; }
    size_t got = zip.read(inBuf, want);
    if (got != want) { err = "ZIP file ended unexpectedly."; ok = false; break; }
    remaining -= got;
    pos += got;

    zs.next_in = inBuf;
    zs.avail_in = got;
    while (zs.avail_in > 0 && ok && !streamEnded) {
      zs.next_out = outBuf;
      zs.avail_out = FILE_MANAGER_ZIP_BUFFER_BYTES;
#ifdef USE_DESKTOP
      zret = inflate(&zs, Z_NO_FLUSH);
#else
      zret = inflate(&zs, Z_NO_FLUSH, 0);
#endif
      if (zret == Z_STREAM_END) streamEnded = true;
      else if (zret != Z_OK) {
        err = "ZIP deflate decode failed for " + targetPath + ".";
        ok = false;
      }
      size_t produced = FILE_MANAGER_ZIP_BUFFER_BYTES - zs.avail_out;
      if (produced) {
        size_t wr = out.write(outBuf, produced);
        if (wr != produced) { err = "Could not write extracted file to SD card."; ok = false; break; }
        crc = (uint32_t)crc32(crc, outBuf, produced);
        writtenBytes += produced;
        if (writtenBytes > uncompSize) { err = "ZIP entry expanded larger than expected."; ok = false; break; }
      }
      delay(0);
    }
  }

  inflateEnd(&zs);
  free(inBuf);
  free(outBuf);
  out.close();

  if (!ok || !streamEnded || writtenBytes != uncompSize) {
    storageRemove(targetPath.c_str());
    if (!err.length()) err = "ZIP deflate stream ended early for " + targetPath + ".";
    return false;
  }
  if (crc != expectedCrc) {
    storageRemove(targetPath.c_str());
    err = "CRC check failed for " + targetPath + ".";
    return false;
  }
  return true;
}

bool fileManagerExtractZipPackage(const String& zipPath, const String& destDir, uint16_t& filesOut, uint16_t& dirsOut, uint32_t& bytesOut, String& err) {
  filesOut = 0;
  dirsOut = 0;
  bytesOut = 0;

  File zip = storageOpen(zipPath.c_str(), FILE_READ);
  if (!zip || zip.isDirectory()) {
    if (zip) zip.close();
    err = "Uploaded ZIP file could not be opened.";
    return false;
  }

  uint32_t zipSize = zip.size();
  if (zipSize < 22) {
    zip.close();
    err = "Uploaded ZIP file is too small.";
    return false;
  }

  uint32_t scanLen = zipSize > 65557UL ? 65557UL : zipSize;
  uint8_t* tail = (uint8_t*)malloc(scanLen);
  if (!tail) {
    zip.close();
    err = "Not enough RAM to inspect ZIP file.";
    return false;
  }
  uint32_t tailStart = zipSize - scanLen;
  if (!fileManagerSeekRead(zip, tailStart, tail, scanLen)) {
    free(tail);
    zip.close();
    err = "Could not read ZIP directory.";
    return false;
  }

  int32_t eocd = -1;
  for (int32_t i = (int32_t)scanLen - 22; i >= 0; i--) {
    if (tail[i] == 0x50 && tail[i + 1] == 0x4B && tail[i + 2] == 0x05 && tail[i + 3] == 0x06) {
      eocd = i;
      break;
    }
  }
  if (eocd < 0) {
    free(tail);
    zip.close();
    err = "ZIP end directory was not found.";
    return false;
  }

  uint16_t diskNo = fileManagerZipReadLe16(tail + eocd + 4);
  uint16_t cdDisk = fileManagerZipReadLe16(tail + eocd + 6);
  uint16_t entriesThisDisk = fileManagerZipReadLe16(tail + eocd + 8);
  uint16_t totalEntries = fileManagerZipReadLe16(tail + eocd + 10);
  uint32_t cdSize = fileManagerZipReadLe32(tail + eocd + 12);
  uint32_t cdOffset = fileManagerZipReadLe32(tail + eocd + 16);
  free(tail);

  if (diskNo != 0 || cdDisk != 0 || entriesThisDisk != totalEntries) {
    zip.close();
    err = "Multi-part ZIP files are not supported.";
    return false;
  }
  if (totalEntries == 0 || totalEntries == 0xFFFF || cdOffset == 0xFFFFFFFFUL || cdSize == 0xFFFFFFFFUL) {
    zip.close();
    err = "ZIP64 or empty ZIP packages are not supported.";
    return false;
  }
  if (totalEntries > FILE_MANAGER_ZIP_MAX_ENTRIES) {
    zip.close();
    err = "ZIP package contains too many entries for this ESP32.";
    return false;
  }
  if (cdOffset + cdSize > zipSize || cdOffset + cdSize < cdOffset) {
    zip.close();
    err = "ZIP central directory is invalid.";
    return false;
  }

  String dirErr;
  if (!fileManagerEnsureDirectory(destDir, dirErr)) {
    zip.close();
    err = dirErr;
    return false;
  }

  uint32_t pos = cdOffset;
  uint8_t fixed[46];
  for (uint16_t n = 0; n < totalEntries; n++) {
    if (!fileManagerSeekRead(zip, pos, fixed, sizeof(fixed))) {
      zip.close();
      err = "Could not read ZIP entry directory.";
      return false;
    }
    if (fileManagerZipReadLe32(fixed) != 0x02014B50UL) {
      zip.close();
      err = "ZIP central directory entry is invalid.";
      return false;
    }

    uint16_t flags = fileManagerZipReadLe16(fixed + 8);
    uint16_t method = fileManagerZipReadLe16(fixed + 10);
    uint32_t expectedCrc = fileManagerZipReadLe32(fixed + 16);
    uint32_t compSize = fileManagerZipReadLe32(fixed + 20);
    uint32_t uncompSize = fileManagerZipReadLe32(fixed + 24);
    uint16_t nameLen = fileManagerZipReadLe16(fixed + 28);
    uint16_t extraLen = fileManagerZipReadLe16(fixed + 30);
    uint16_t commentLen = fileManagerZipReadLe16(fixed + 32);
    uint32_t localOffset = fileManagerZipReadLe32(fixed + 42);

    if (!nameLen || nameLen > 384) {
      zip.close();
      err = "ZIP entry name is invalid or too long.";
      return false;
    }
    char* nameBuf = (char*)malloc(nameLen + 1);
    if (!nameBuf) {
      zip.close();
      err = "Not enough RAM to read ZIP entry names.";
      return false;
    }
    if (!fileManagerSeekRead(zip, pos + 46, (uint8_t*)nameBuf, nameLen)) {
      free(nameBuf);
      zip.close();
      err = "Could not read ZIP entry name.";
      return false;
    }
    nameBuf[nameLen] = 0;
    String zipName = String(nameBuf);
    free(nameBuf);

    pos += 46UL + nameLen + extraLen + commentLen;

    if (fileManagerZipShouldSkip(zipName)) {
      delay(0);
      continue;
    }
    if (flags & 0x0001) {
      zip.close();
      err = "Encrypted ZIP entries are not supported.";
      return false;
    }
    if (uncompSize == 0xFFFFFFFFUL || compSize == 0xFFFFFFFFUL || localOffset == 0xFFFFFFFFUL) {
      zip.close();
      err = "ZIP64 entries are not supported.";
      return false;
    }
    if (bytesOut + uncompSize < bytesOut || bytesOut + uncompSize > FILE_MANAGER_ZIP_MAX_EXTRACT_BYTES) {
      zip.close();
      err = "ZIP package expands beyond the safety limit.";
      return false;
    }

    String targetPath;
    bool isDir = false;
    String pathErr;
    if (!fileManagerZipTargetPath(destDir, zipName, targetPath, isDir, pathErr)) {
      zip.close();
      err = pathErr;
      return false;
    }

    if (isDir) {
      if (!fileManagerEnsureDirectory(targetPath, err)) {
        zip.close();
        return false;
      }
      dirsOut++;
      delay(0);
      continue;
    }

    uint8_t localHdr[30];
    if (!fileManagerSeekRead(zip, localOffset, localHdr, sizeof(localHdr)) || fileManagerZipReadLe32(localHdr) != 0x04034B50UL) {
      zip.close();
      err = "ZIP local file header is invalid.";
      return false;
    }
    uint16_t localNameLen = fileManagerZipReadLe16(localHdr + 26);
    uint16_t localExtraLen = fileManagerZipReadLe16(localHdr + 28);
    uint32_t dataOffset = localOffset + 30UL + localNameLen + localExtraLen;
    if (dataOffset > zipSize || compSize > zipSize || dataOffset + compSize > zipSize || dataOffset + compSize < dataOffset) {
      zip.close();
      err = "ZIP entry points outside the uploaded file.";
      return false;
    }

    uint32_t wrote = 0;
    bool extracted = false;
    if (method == 0) {
      if (compSize != uncompSize) {
        zip.close();
        err = "Stored ZIP entry has invalid sizes.";
        return false;
      }
      extracted = fileManagerZipExtractStored(zip, dataOffset, compSize, expectedCrc, targetPath, wrote, err);
    } else if (method == 8) {
      extracted = fileManagerZipExtractDeflated(zip, dataOffset, compSize, uncompSize, expectedCrc, targetPath, wrote, err);
    } else {
      zip.close();
      err = "Unsupported ZIP compression method " + String(method) + " in " + zipName + ".";
      return false;
    }
    if (!extracted) {
      zip.close();
      return false;
    }
    filesOut++;
    bytesOut += wrote;
    delay(0);
  }

  zip.close();
  return true;
}

#endif

void handleFileManagerUploadData() {
  HTTPUpload& upload = server.upload();
  if (upload.status == UPLOAD_FILE_START) {
    fileManagerUploadError = "";
    fileManagerUploadBytes = 0;
    fileManagerUploadPath = "";
    fileManagerUploadDir = fileManagerNormalizePath(server.hasArg("dir") ? server.arg("dir") : String("/"));
    fileManagerUploadName = fileManagerSafeName(upload.filename);
#if FILE_MANAGER_ENABLE_ZIP
    fileManagerUploadExtractZip = server.hasArg("extract") && (server.arg("extract") == "1" || server.arg("extract") == "true" || server.arg("extract") == "yes");

    String lowerName = fileManagerUploadName;
    lowerName.toLowerCase();
    if (fileManagerUploadExtractZip && !lowerName.endsWith(".zip")) {
      fileManagerUploadError = "ZIP extraction was selected, but the uploaded file is not a .zip file.";
      return;
    }
#else
    fileManagerUploadExtractZip = false;
#endif

    String writeName = fileManagerUploadExtractZip ? (String(".upload_") + fileManagerUploadName) : fileManagerUploadName;
    fileManagerUploadPath = fileManagerJoinPath(fileManagerUploadDir, writeName);
    if (!fileManagerUploadDir.length() || !fileManagerUploadName.length() || !fileManagerUploadPath.length()) {
      fileManagerUploadError = "Invalid upload path.";
      return;
    }
    storageRemove(fileManagerUploadPath.c_str());
    fileManagerUploadFile = storageOpen(fileManagerUploadPath.c_str(), FILE_WRITE);
    if (!fileManagerUploadFile) fileManagerUploadError = "Could not create uploaded file.";
  } else if (upload.status == UPLOAD_FILE_WRITE) {
    if (fileManagerUploadFile && !fileManagerUploadError.length()) {
      size_t written = fileManagerUploadFile.write(upload.buf, upload.currentSize);
      fileManagerUploadBytes += written;
      if (written != upload.currentSize) fileManagerUploadError = "Could not write the full upload chunk.";
    }
  } else if (upload.status == UPLOAD_FILE_END) {
    if (fileManagerUploadFile) fileManagerUploadFile.close();
    if (!fileManagerUploadError.length()) {
    }
  } else if (upload.status == UPLOAD_FILE_ABORTED) {
    if (fileManagerUploadFile) fileManagerUploadFile.close();
    fileManagerUploadError = "Upload aborted.";
  }
}

void handleFileManagerUploadDone() {
  if (fileManagerUploadError.length()) {
    if (fileManagerUploadPath.length()) storageRemove(fileManagerUploadPath.c_str());
    fileManagerSendError(500, fileManagerUploadError);
    return;
  }

#if FILE_MANAGER_ENABLE_ZIP
  if (fileManagerUploadExtractZip) {
    uint16_t files = 0;
    uint16_t dirs = 0;
    uint32_t bytes = 0;
    String err;
    bool ok = fileManagerExtractZipPackage(fileManagerUploadPath, fileManagerUploadDir, files, dirs, bytes, err);
    storageRemove(fileManagerUploadPath.c_str());
    if (!ok) {
      fileManagerSendError(500, err.length() ? err : String("ZIP extraction failed."));
      return;
    }
    fileManagerSendJson(200, String("{\"ok\":true,\"extracted\":true,\"name\":\"") + jsonEscape(fileManagerUploadName) + "\",\"dir\":\"" + jsonEscape(fileManagerUploadDir) + "\",\"files\":" + String(files) + ",\"dirs\":" + String(dirs) + ",\"bytes\":" + String(bytes) + "}");
    return;
  }

#endif

  fileManagerSendJson(200, String("{\"ok\":true,\"path\":\"") + jsonEscape(fileManagerUploadPath) + "\",\"bytes\":" + String((uint32_t)fileManagerUploadBytes) + "}");
}

void handleFileManagerPage() {
  handleWebUiPage(WEBUI_FILES_HTML_PATH);
}


void readSvxlinkActionRowsFromForm() {
  const char* prefix = "svxlink_action_";
  QuickActionSlotConfig* slots = cfg.svxlinkActions;
  const uint8_t count = SVXLINK_ACTION_SLOT_COUNT;
  for (uint8_t i = 0; i < count; i++) {
    String base = String(prefix) + String(i + 1) + "_";
    slots[i].enabled = server.hasArg(base + "enabled");
    slots[i].useSudo = server.hasArg(base + "sudo");
    slots[i].label = trimSafe(server.arg(base + "label"));
    slots[i].command = trimSafe(server.arg(base + "command"));
    if (!slots[i].label.length() || !slots[i].command.length()) slots[i].enabled = false;
  }
}


void readActionRowsFromForm(const char* prefix, QuickActionSlotConfig* slots, uint8_t count) {
  for (uint8_t i = 0; i < count; i++) {
    String base = String(prefix) + String(i + 1) + "_";
    slots[i].enabled = server.hasArg(base + "enabled");
    slots[i].useSudo = server.hasArg(base + "sudo");
    slots[i].label = trimSafe(server.arg(base + "label"));
    slots[i].command = trimSafe(server.arg(base + "command"));
    if (!slots[i].label.length() || !slots[i].command.length()) slots[i].enabled = false;
  }
}



void handleDvswitchPage() {
  handleWebUiPage(WEBUI_DVSWITCH_HTML_PATH);
}

void handleSaveDvswitch() {
  loadConfig();
  cfg.dvswitchEnabled = server.hasArg("dvswitch_enabled");
  cfg.dvswitchHost = trimSafe(server.arg("dvswitch_host"));
  cfg.dvswitchLastHeardPath = ensureLeadingSlash(server.arg("dvswitch_last_heard_path"));
  cfg.dvswitchStatusPath = ensureLeadingSlash(server.arg("dvswitch_status_path"));
  cfg.dvswitchSshEnabled = server.hasArg("dvswitch_ssh_enabled");
  cfg.dvswitchSshUser = trimSafe(server.arg("dvswitch_ssh_user")); if (!cfg.dvswitchSshUser.length()) cfg.dvswitchSshUser = "root";
  cfg.dvswitchSshPass = server.arg("dvswitch_ssh_pass");
  int dvsPort = server.arg("dvswitch_ssh_port").toInt(); cfg.dvswitchSshPort = dvsPort > 0 ? constrain(dvsPort,1,65535) : 22;
  cfg.dvswitchSwitchScript = trimSafe(server.arg("dvswitch_switch_script")); if (!cfg.dvswitchSwitchScript.length()) cfg.dvswitchSwitchScript = "/opt/MMDVM_Bridge/dvswitch.sh";
  readActionRowsFromForm("dvswitch_action_", cfg.dvswitchActions, DVSWITCH_ACTION_SLOT_COUNT);
  if (!cfg.dvswitchLastHeardPath.length()) cfg.dvswitchLastHeardPath = "/include/lh.php";
  if (!cfg.dvswitchStatusPath.length()) cfg.dvswitchStatusPath = "/include/status.php";

  if (!dvswitchFeatureEnabled() && currentWatchSource == WATCH_DVSWITCH) setCurrentWatchSource(WATCH_MMDVM);

  const bool postedEnabled = server.hasArg("dvswitch_enabled");
  const String postedHost = cfg.dvswitchHost;
  const String postedLastHeardPath = cfg.dvswitchLastHeardPath;
  const String postedStatusPath = cfg.dvswitchStatusPath;
  bool ok = saveConfigToFile(true);
  if (ok) {
    applyConfigAfterLoad();
    ok = cfg.dvswitchEnabled == postedEnabled &&
         cfg.dvswitchHost == postedHost &&
         cfg.dvswitchLastHeardPath == postedLastHeardPath &&
         cfg.dvswitchStatusPath == postedStatusPath;
  }

  sendWebMessagePage(ok ? "DVSwitch saved" : "DVSwitch save failed",
                     ok ? "The DVSwitch application settings were saved." : "The DVSwitch settings could not be written.",
                     ok ? "DVSwitch now has its own Application page and independent save action." : "Check storage availability and try again.",
                     !ok);
}

void handleFrnPage() {
  handleWebUiPage(WEBUI_FRN_HTML_PATH);
}

void handleSaveFrn() {
  loadConfig();
  cfg.frnEnabled = server.hasArg("frn_enabled");
  cfg.frnServer = trimSafe(server.arg("frn_server"));
  int port = server.arg("frn_port").toInt();
  cfg.frnPort = port > 0 ? (uint16_t)constrain(port, 1, 65535) : 10024;
  cfg.frnNet = trimSafe(server.arg("frn_net"));
  cfg.frnEmail = trimSafe(server.arg("frn_email"));
  cfg.frnPassword = server.arg("frn_password");
  cfg.frnCallsignUser = trimSafe(server.arg("frn_callsign_user"));
  cfg.frnCountry = trimSafe(server.arg("frn_country"));
  cfg.frnCity = trimSafe(server.arg("frn_city"));
  cfg.frnDescription = trimSafe(server.arg("frn_description"));
  if (!cfg.frnDescription.length()) cfg.frnDescription = "MMDVM Display monitor";
  if (!frnFeatureEnabled() && currentWatchSource == WATCH_FRN) setCurrentWatchSource(WATCH_MMDVM);
  bool ok = saveConfigToFile(true);
  if (ok) {
    applyConfigAfterLoad();
    frnResetConnection(true);
  }
  sendWebMessagePage(ok ? "FRN configuration saved" : "FRN configuration not saved",
                     ok ? "The direct FRN monitor settings were written to the device." : "The settings could not be written to storage.",
                     ok ? "The monitor will connect as a PC-only receive client when Wi-Fi is available." : "Check storage and try again.",
                     !ok);
}

void handleSvxlinkPage() {
  handleWebUiPage(WEBUI_SVXLINK_HTML_PATH);
}

void handleSaveSvxlink() {
  loadConfig();
  const String oldDashboard = cfg.svxlinkDashboard;
  const String oldEndpoint = svxlinkApiUrl();
  cfg.svxlinkEnabled = server.hasArg("svxlink_enabled");
  if (server.hasArg("svxlink_dashboard")) cfg.svxlinkDashboard = canonicalSvxlinkDashboard(server.arg("svxlink_dashboard"));
  if (server.hasArg("svxlink_dc9vq_host")) cfg.svxlinkDc9vqHost = trimSafe(server.arg("svxlink_dc9vq_host"));
  if (server.hasArg("svxlink_dl3el_host")) cfg.svxlinkDl3elHost = trimSafe(server.arg("svxlink_dl3el_host"));
  if (server.hasArg("svxlink_source")) cfg.svxlinkSource = canonicalSvxlinkSourceValue(server.arg("svxlink_source"));
  if (!cfg.svxlinkSource.length()) cfg.svxlinkSource = "url";
  if (server.hasArg("svxlink_host")) cfg.svxlinkHost = trimSafe(server.arg("svxlink_host"));
  if (server.hasArg("svxlink_api_path")) cfg.svxlinkApiPath = normalizedSvxlinkPathForBackend(server.arg("svxlink_api_path"));
  cfg.svxlinkSshEnabled = server.hasArg("svxlink_ssh_enabled");
  cfg.svxlinkSshUser = trimSafe(server.arg("svxlink_ssh_user"));
  if (!cfg.svxlinkSshUser.length()) cfg.svxlinkSshUser = "svxlink";
  cfg.svxlinkSshPass = server.arg("svxlink_ssh_pass");
  int svxlinkPortValue = server.arg("svxlink_ssh_port").toInt();
  cfg.svxlinkSshPort = (svxlinkPortValue <= 0) ? 22 : (uint16_t)constrain(svxlinkPortValue, 1, 65535);
  readSvxlinkActionRowsFromForm();

  if (!svxlinkFeatureEnabled() && currentWatchSource == WATCH_SVXLINK) setCurrentWatchSource(WATCH_MMDVM);
  bool ok = saveConfigToFile(true);
  if (ok) {
    if (oldDashboard != cfg.svxlinkDashboard || oldEndpoint != svxlinkApiUrl()) {
      resetSvxlinkState();
      svxlinkLat = svxlinkLon = "";
      svxlinkLastSuccessMillis = 0;
      svxlinkHeardCount = 0;
      svxlinkLiveRecord = HeardRecord();
      svxlinkLiveRecordMillis = 0;
      if (currentWatchSource == WATCH_SVXLINK) {
        clearHeard();
        liveRecord = HeardRecord();
        liveRecordMillis = 0;
      }
    }
    applyConfigAfterLoad();
  }

  sendWebMessagePage(
      ok ? String("SVXLink configuration saved") : String("SVXLink configuration not saved"),
      ok ? String("The SVXLink settings were written to the device.") : String("The settings could not be written to storage."),
      ok ? String("The WATCH source and SSH action settings are active now.") : String("Check that the SD card is mounted and writable, then try again."),
      !ok);
}

void handleRunQuickAction() {
  int slot = server.arg("slot").toInt() - 1;
  if (slot < 0 || slot >= QUICK_ACTION_SLOT_COUNT) {
    sendWebMessagePage("Quick action failed", "The selected preset slot is invalid.", "Open the configuration page and try again.", true);
    return;
  }

  String msg;
  bool ok = runQuickActionSlotNow((uint8_t)slot, &msg, false);
  sendWebMessagePage(ok ? String("Quick action sent") : String("Quick action failed"),
                     msg.length() ? msg : (ok ? String("The remote preset was executed.") : String("The remote preset could not be executed.")),
                     ok ? String("The live page will refresh again on its next poll.") : String("Check the SSH settings, command text and hotspot host configuration."),
                     !ok);
}

void handleExportConfig() {
  if (!saveConfigToFile(true)) {
    server.send(500, "text/plain", "Failed to prepare config export");
    return;
  }

  File f = storageOpen(CONFIG_FILE, FILE_READ);
  if (!f) {
    server.send(404, "text/plain", "Config file not found");
    return;
  }

  server.sendHeader("Cache-Control", "no-store");
  server.sendHeader("Content-Disposition", "attachment; filename=\"mmdvm-display-config.json\"");
  server.streamFile(f, "application/json");
  f.close();
}

void handleImportConfigUpload() {
  HTTPUpload& upload = server.upload();
  static File uploadFile;

  if (upload.status == UPLOAD_FILE_START) {
    storageRemove(IMPORT_CONFIG_TEMP_FILE);
    uploadFile = storageOpen(IMPORT_CONFIG_TEMP_FILE, FILE_WRITE);
    if (!uploadFile) {
      if (uploadFile) uploadFile.close();
    }
  } else if (upload.status == UPLOAD_FILE_WRITE) {
    if (uploadFile) {
      if (uploadFile.write(upload.buf, upload.currentSize) != upload.currentSize) {
        uploadFile.close();
        storageRemove(IMPORT_CONFIG_TEMP_FILE);
      }
    }
  } else if (upload.status == UPLOAD_FILE_END) {
    if (uploadFile) uploadFile.close();
  } else if (upload.status == UPLOAD_FILE_ABORTED) {
    if (uploadFile) uploadFile.close();
    storageRemove(IMPORT_CONFIG_TEMP_FILE);
  }
}

void handleImportConfig() {
  if (!storageExists(IMPORT_CONFIG_TEMP_FILE)) {
    sendWebMessagePage("Config import failed", "No config file was uploaded.", "Choose an exported JSON config and try again.", true);
    return;
  }

  String err;
  bool ok = applyConfigFromFile(IMPORT_CONFIG_TEMP_FILE, &err);
  storageRemove(IMPORT_CONFIG_TEMP_FILE);

  if (!ok) {
    sendWebMessagePage("Config import failed", err.length() ? err : String("The uploaded config could not be applied."), "Use a JSON file exported by this device UI.", true);
    return;
  }

  sendWebMessagePage("Config imported", "The uploaded configuration was applied and the device is refreshing its network and runtime settings.", "If Wi-Fi credentials changed, reconnect using the new device address or use the setup AP again if the station connection cannot be established.", false);
}


void handleHamqslPage() {
  handleWebUiPage(WEBUI_HAMQSL_HTML_PATH);
}

void handleSaveHamqsl() {
  loadConfig();
  cfg.hamqslEnabled = server.hasArg("hamqsl_enabled");
  cfg.hamqslUrl = trimSafe(server.arg("hamqsl_url"));
  if (!cfg.hamqslUrl.length()) cfg.hamqslUrl = String(HAMQSL_SOLAR_XML_URL_DEFAULT);
  cfg.hamqslRefreshMinutes = constrain((uint16_t)server.arg("hamqsl_refresh_minutes").toInt(), HAMQSL_REFRESH_MINUTES_MIN, HAMQSL_REFRESH_MINUTES_MAX);
  clearHamqslData();

  if (!hamqslFeatureEnabled() && currentWatchSource == WATCH_HAMQSL) setCurrentWatchSource(WATCH_MMDVM);
  bool ok = saveConfigToFile(true);
  if (ok) applyConfigAfterLoad();

  sendWebMessagePage(ok ? "HAMQSL settings saved" : "HAMQSL save failed",
                     ok ? "HAMQSL WATCH source settings were saved." : "The HAMQSL settings could not be saved.",
                     ok ? "Tap WATCH on the display and choose HAMQSL to view propagation conditions." : "Check storage and try again.",
                     !ok);
}


void handleScreenMirrorPage() {
  handleWebUiPage(WEBUI_SCREEN_MIRROR_HTML_PATH);
}

void handleSaveScreenMirror() {
  loadConfig();
  const bool wasEnabled = cfg.screenMirrorEnabled;
  const uint16_t oldPort = cfg.screenMirrorPort;

  cfg.screenMirrorEnabled = server.hasArg("screen_mirror_enabled");
  cfg.screenMirrorPort = constrain((uint16_t)server.arg("screen_mirror_port").toInt(), SCREEN_MIRROR_PORT_MIN, SCREEN_MIRROR_PORT_MAX);
  if (cfg.screenMirrorPort == 80) cfg.screenMirrorPort = SCREEN_MIRROR_PORT_DEFAULT;
  cfg.screenMirrorFrameWidth = constrain((uint16_t)server.arg("screen_mirror_frame_width").toInt(), SCREEN_MIRROR_FRAME_WIDTH_MIN, SCREEN_MIRROR_FRAME_WIDTH_MAX);
  cfg.screenMirrorFrameHeight = constrain((uint16_t)server.arg("screen_mirror_frame_height").toInt(), SCREEN_MIRROR_FRAME_HEIGHT_MIN, SCREEN_MIRROR_FRAME_HEIGHT_MAX);
  cfg.screenMirrorMaxJpegKb = constrain((uint16_t)server.arg("screen_mirror_max_jpeg_kb").toInt(), SCREEN_MIRROR_MAX_JPEG_KB_MIN, SCREEN_MIRROR_MAX_JPEG_KB_MAX);
  cfg.screenMirrorRefreshMs = constrain((uint16_t)server.arg("screen_mirror_refresh_ms").toInt(), SCREEN_MIRROR_REFRESH_MS_MIN, SCREEN_MIRROR_REFRESH_MS_MAX);

  if (!screenMirrorFeatureEnabled() && currentWatchSource == WATCH_SCREEN_MIRROR) setCurrentWatchSource(WATCH_MMDVM);
  bool ok = saveConfigToFile(true);
  if (ok) {
    if (!cfg.screenMirrorEnabled) screenMirrorStop();
    else if (!wasEnabled || oldPort != cfg.screenMirrorPort) {
      screenMirrorStop();
      screenMirrorBeginIfNeeded();
    }
    applyConfigAfterLoad();
  }

  sendWebMessagePage(ok ? "Screen Mirror settings saved" : "Screen Mirror save failed",
                     ok ? "Screen Mirror WATCH source settings were saved." : "The Screen Mirror settings could not be saved.",
                     ok ? "Tap WATCH on the display and choose MIRROR. Point the PC sender at the WebSocket URL shown on the Screen Mirror page." : "Check storage and try again.",
                     !ok);
}


void handleAdsbPage() {
  handleWebUiPage(WEBUI_ADSB_HTML_PATH);
}

void handleSaveAdsb() {
  loadConfig();
  cfg.adsbEnabled = server.hasArg("adsb_enabled");
  cfg.adsbHost = trimSafe(server.arg("adsb_host"));
  cfg.adsbPath = adsbNormalizePath(server.arg("adsb_path"));
  int refreshValue = server.arg("adsb_refresh_seconds").toInt();
  if (refreshValue <= 0) refreshValue = ADSB_REFRESH_SECONDS_DEFAULT;
  cfg.adsbRefreshSeconds = constrain((uint16_t)refreshValue, ADSB_REFRESH_SECONDS_MIN, ADSB_REFRESH_SECONDS_MAX);
  int rangeValue = server.arg("adsb_range_km").toInt();
  if (rangeValue <= 0) rangeValue = ADSB_RANGE_KM_DEFAULT;
  cfg.adsbRangeKm = constrain((uint16_t)rangeValue, ADSB_RANGE_KM_MIN, ADSB_RANGE_KM_MAX);
  cfg.adsbCenterLat = trimSafe(server.arg("adsb_center_lat"));
  cfg.adsbCenterLon = trimSafe(server.arg("adsb_center_lon"));
  clearAdsbData();

  if (!adsbFeatureEnabled() && currentWatchSource == WATCH_ADSB) setCurrentWatchSource(WATCH_MMDVM);
  bool ok = saveConfigToFile(true);
  if (ok) applyConfigAfterLoad();

  sendWebMessagePage(ok ? "ADSB settings saved" : "ADSB save failed",
                     ok ? "ADSB WATCH source settings were saved." : "The ADSB settings could not be saved.",
                     ok ? "Tap WATCH on the display and choose ADSB to view aircraft radar." : "Check storage and try again.",
                     !ok);
}

void handleAlertsPage() {
  handleWebUiPage(WEBUI_ALERTS_HTML_PATH);
}

void handleSaveAlerts() {
  loadConfig();
  cfg.katwarnEnabled = server.hasArg("katwarn_enabled");
  cfg.katwarnLocationId = trimSafe(server.arg("katwarn_location_id"));
  cfg.ninaDashboardBaseUrl = trimSafe(server.arg("nina_dashboard_base_url"));
  if (!cfg.ninaDashboardBaseUrl.length()) cfg.ninaDashboardBaseUrl = String(NINA_DASHBOARD_BASE_URL_DEFAULT);
  cfg.meteoalarmEnabled = server.hasArg("meteoalarm_enabled");
  cfg.meteoalarmMode = trimSafe(server.arg("meteoalarm_mode"));
  cfg.meteoalarmMode.toLowerCase();
  if (cfg.meteoalarmMode != "edr" && cfg.meteoalarmMode != "atom") cfg.meteoalarmMode = "edr";
  cfg.meteoalarmCountryCode = trimSafe(server.arg("meteoalarm_country_code"));
  cfg.meteoalarmCountryCode.toUpperCase();
  if (!cfg.meteoalarmCountryCode.length()) cfg.meteoalarmCountryCode = "DE";
  cfg.meteoalarmApiToken = trimSafe(server.arg("meteoalarm_api_token"));
  cfg.meteoalarmEdrQuery = trimSafe(server.arg("meteoalarm_edr_query"));
  if (!cfg.meteoalarmEdrQuery.length()) cfg.meteoalarmEdrQuery = String(METEOALARM_EDR_QUERY_DEFAULT);
  cfg.meteoalarmFilterByCoordinates = server.hasArg("meteoalarm_filter_by_coordinates");
  cfg.meteoalarmFeed = trimSafe(server.arg("meteoalarm_feed"));
  if (!cfg.meteoalarmFeed.length()) cfg.meteoalarmFeed = "germany";
  cfg.meteoalarmAtomBaseUrl = trimSafe(server.arg("meteoalarm_atom_base_url"));
  if (!cfg.meteoalarmAtomBaseUrl.length()) cfg.meteoalarmAtomBaseUrl = String(METEOALARM_ATOM_BASE_URL_DEFAULT);
  cfg.meteoalarmEdrBaseUrl = trimSafe(server.arg("meteoalarm_edr_base_url"));
  if (!cfg.meteoalarmEdrBaseUrl.length()) cfg.meteoalarmEdrBaseUrl = String(METEOALARM_EDR_LOCATIONS_BASE_URL_DEFAULT);
  cfg.noaaEnabled = server.hasArg("noaa_enabled");
  cfg.noaaZone = trimSafe(server.arg("noaa_zone"));
  cfg.noaaAlertsBaseUrl = trimSafe(server.arg("noaa_alerts_base_url"));
  if (!cfg.noaaAlertsBaseUrl.length()) cfg.noaaAlertsBaseUrl = String(NOAA_ALERTS_BASE_URL_DEFAULT);
  int refreshValue = server.arg("alert_refresh_minutes").toInt();
  if (refreshValue <= 0) refreshValue = ALERT_REFRESH_MINUTES_DEFAULT;
  cfg.alertRefreshMinutes = constrain((uint16_t)refreshValue, ALERT_REFRESH_MINUTES_MIN, ALERT_REFRESH_MINUTES_MAX);
  clearAlertToast();

  bool ok = saveConfigToFile(true);
  if (ok) applyConfigAfterLoad();

  sendWebMessagePage(ok ? "Alert settings saved" : "Alert save failed",
                     ok ? "Civil warning popup settings were saved." : "The alert settings could not be saved.",
                     ok ? "The display checks enabled alert sources hourly or at the configured interval." : "Check storage and try again.",
                     !ok);
}

void handleAprsPage() {
  handleWebUiPage(WEBUI_APRS_HTML_PATH);
}

void handleSaveAprs() {
  loadConfig();
  cfg.aprsEnabled = server.hasArg("aprs_enabled");
  cfg.aprsApiKey = trimSafe(server.arg("aprs_api_key"));
  cfg.aprsRefreshMinutes = constrain((uint16_t)server.arg("aprs_refresh_minutes").toInt(), APRS_REFRESH_MINUTES_MIN, APRS_REFRESH_MINUTES_MAX);
  int aprsRangeValue = server.arg("aprs_range_km").toInt();
  if (aprsRangeValue <= 0) aprsRangeValue = APRS_RANGE_KM_DEFAULT;
  cfg.aprsRangeKm = constrain((uint16_t)aprsRangeValue, APRS_RANGE_KM_MIN, APRS_RANGE_KM_MAX);
  cfg.aprsCenterLat = trimSafe(server.arg("aprs_center_lat"));
  cfg.aprsCenterLon = trimSafe(server.arg("aprs_center_lon"));
  resetAprsState();

  if (!aprsFeatureEnabled() && currentWatchSource == WATCH_APRS) setCurrentWatchSource(WATCH_MMDVM);
  bool ok = saveConfigToFile(true);
  if (ok) applyConfigAfterLoad();

  sendWebMessagePage(ok ? "APRS settings saved" : "APRS save failed",
                     ok ? "APRS.fi WATCH source settings were saved." : "The APRS settings could not be saved.",
                     ok ? "Tap WATCH on the display and choose APRS after a callsign appears on LIVE." : "Check storage and try again.",
                     !ok);
}

void handleTargetListsPage() {
  handleWebUiPage(WEBUI_TARGET_LISTS_HTML_PATH);
}

void handleSaveTargetLists() {
  loadConfig();
  cfg.targetListLookupEnabled = server.hasArg("target_list_lookup_enabled");
  cfg.targetListBaseUrl = trimSafe(server.arg("target_list_base_url"));
  if (!cfg.targetListBaseUrl.length()) cfg.targetListBaseUrl = String(TARGET_LIST_BASE_URL_DEFAULT);
  cfg.targetListDmrUrl = trimSafe(server.arg("target_list_dmr_url"));
  cfg.targetListDstarUrl = trimSafe(server.arg("target_list_dstar_url"));
  cfg.targetListYsfUrl = trimSafe(server.arg("target_list_ysf_url"));
  cfg.targetListP25Url = trimSafe(server.arg("target_list_p25_url"));
  cfg.targetListNxdnUrl = trimSafe(server.arg("target_list_nxdn_url"));

  if (!saveConfigToFile(true)) {
    sendWebMessagePage("Target-list settings not saved", "The settings could not be written to the SD card.", "Check that the SD card is mounted and writable.", true);
    return;
  }

  clearTargetNameLookupCache();
  sendWebMessagePage("Target-list settings saved", "The source URL settings were saved.", "Open the Target lists page again to update files when you choose.", false);
}

void handleUpdateTargetLists() {
#if ENABLE_TARGET_LIST_SD_LOOKUP
  if (WiFi.status() != WL_CONNECTED) {
    sendWebMessagePage("Target-list update failed", "WiFi is not connected, so the device cannot download target lists right now.", "Connect WiFi first, then run the update again.", true);
    return;
  }

  struct UpdateChoice { const char* mode; const char* arg; } choices[] = {
    { "DMR", "mode_dmr" }, { "DSTAR", "mode_dstar" }, { "YSF", "mode_ysf" }, { "P25", "mode_p25" }, { "NXDN", "mode_nxdn" }
  };

  bool any = false;
  bool allOk = true;
  String detail = "";
  for (uint8_t i = 0; i < 5; ++i) {
    if (!server.hasArg(choices[i].arg)) continue;
    any = true;
    String msg;
    bool ok = downloadTargetListForMode(String(choices[i].mode), &msg);
    if (!ok) allOk = false;
    if (detail.length()) detail += " | ";
    detail += String(choices[i].mode) + ": " + msg;
  }

  if (!any) {
    sendWebMessagePage("No target lists selected", "Choose at least one mode to update.", "Nothing was downloaded or changed.", true);
    return;
  }

  clearTargetNameLookupCache();
  sendWebMessagePage(allOk ? "Target lists updated" : "Target-list update finished with errors",
                     allOk ? "The selected list files were downloaded and saved to the SD card." : "At least one selected list could not be downloaded or converted.",
                     detail, !allOk);
#else
  sendWebMessagePage("Target-list update unavailable", "Target-list SD lookup is disabled at compile time.", "Enable ENABLE_TARGET_LIST_SD_LOOKUP and rebuild the firmware.", true);
#endif
}

void setupWebServer() {
  if (PiStarAdmin::importBlocked) return;

  server.on("/webui/index.html", HTTP_GET, handleWebUiIndexPage);
  server.on("/webui/message.html", HTTP_GET, handleWebUiMessagePage);
  server.on("/webui/dvswitch.html", HTTP_GET, handleDvswitchPage);
  server.on("/webui/svxlink.html", HTTP_GET, handleSvxlinkPage);
  server.on("/webui/frn.html", HTTP_GET, handleFrnPage);
  server.on("/webui/aprs.html", HTTP_GET, handleAprsPage);
  server.on("/webui/hamqsl.html", HTTP_GET, handleHamqslPage);
  server.on("/webui/screen-mirror.html", HTTP_GET, handleScreenMirrorPage);
  server.on("/webui/adsb.html", HTTP_GET, handleAdsbPage);
  server.on("/webui/alerts.html", HTTP_GET, handleAlertsPage);
  server.on("/webui/target-lists.html", HTTP_GET, handleTargetListsPage);
  server.on("/webui/files.html", HTTP_GET, handleFileManagerPage);
  server.on("/webui/ota.html", HTTP_GET, handleOtaPage);
  server.on("/webui/app.js", HTTP_GET, handleWebUiAppJs);
  server.on("/webui/bind.js", HTTP_GET, handleWebUiBindJs);
  server.on("/webui/styles.css", HTTP_GET, handleWebUiStyleCSS);
  registerAdditionalWebUiAssets();
  server.on("/", HTTP_GET, handleRoot);
  server.on("/api/webui/state", HTTP_GET, handleWebUiState);
  server.on("/save", HTTP_POST, handleSave);
  server.on("/app/dvswitch", HTTP_GET, handleDvswitchPage);
  server.on("/app/dvswitch", HTTP_POST, handleSaveDvswitch);
  server.on("/app/svxlink", HTTP_GET, handleSvxlinkPage);
  server.on("/app/svxlink", HTTP_POST, handleSaveSvxlink);
  server.on("/app/frn", HTTP_GET, handleFrnPage);
  server.on("/app/frn", HTTP_POST, handleSaveFrn);
  server.on("/app/aprs", HTTP_GET, handleAprsPage);
  server.on("/app/aprs", HTTP_POST, handleSaveAprs);
  server.on("/app/hamqsl", HTTP_GET, handleHamqslPage);
  server.on("/app/hamqsl", HTTP_POST, handleSaveHamqsl);
  server.on("/app/screen-mirror", HTTP_GET, handleScreenMirrorPage);
  server.on("/app/screen-mirror", HTTP_POST, handleSaveScreenMirror);
  server.on("/app/adsb", HTTP_GET, handleAdsbPage);
  server.on("/app/adsb", HTTP_POST, handleSaveAdsb);
  server.on("/app/alerts", HTTP_GET, handleAlertsPage);
  server.on("/app/alerts", HTTP_POST, handleSaveAlerts);
  server.on("/app/target-lists", HTTP_GET, handleTargetListsPage);
  server.on("/app/target-lists/save", HTTP_POST, handleSaveTargetLists);
  server.on("/app/target-lists/update", HTTP_POST, handleUpdateTargetLists);
  server.on("/app/files", HTTP_GET, handleFileManagerPage);
  server.on("/api/files/list", HTTP_GET, handleFileManagerList);
  server.on("/api/files/download", HTTP_GET, handleFileManagerDownload);
  server.on("/api/files/read", HTTP_GET, handleFileManagerRead);
  server.on("/api/files/save", HTTP_POST, handleFileManagerSave);
  server.on("/api/files/delete", HTTP_POST, handleFileManagerDelete);
  server.on("/api/files/mkdir", HTTP_POST, handleFileManagerMkdir);
  server.on("/api/files/rename", HTTP_POST, handleFileManagerRename);
  server.on("/api/files/upload", HTTP_POST, handleFileManagerUploadDone, handleFileManagerUploadData);
  server.on("/quick-action", HTTP_GET, handleRunQuickAction);
  server.on("/export", HTTP_GET, handleExportConfig);
  server.on("/import", HTTP_POST, handleImportConfig, handleImportConfigUpload);
  server.on("/app/ota", HTTP_GET, handleOtaPage);
  server.on("/app/ota", HTTP_POST, handleOtaUpdate, handleOtaUpload);
  server.begin();
}

void clearHeard() {
  heardCount = 0;
  lastHeardPageIndex = 0;
  for (int i = 0; i < MAX_HEARD; i++) heardList[i] = HeardRecord();
}

void copyCurrentHeardStateTo(HeardRecord* dstList, int& dstCount, HeardRecord& dstLive, unsigned long& dstLiveMillis) {
  dstCount = heardCount;
  for (int i = 0; i < MAX_HEARD; i++) dstList[i] = heardList[i];
  dstLive = liveRecord;
  dstLiveMillis = liveRecordMillis;
}

void restoreHeardStateFrom(HeardRecord* srcList, int srcCount, const HeardRecord& srcLive, unsigned long srcLiveMillis) {
  heardCount = constrain(srcCount, 0, MAX_HEARD);
  for (int i = 0; i < MAX_HEARD; i++) heardList[i] = (i < heardCount) ? srcList[i] : HeardRecord();
  liveRecord = srcLive;
  liveRecordMillis = srcLiveMillis;
  normalizeLastHeardBrowseState();
}

void saveActiveHeardCache() {
  if (currentWatchSource == WATCH_SVXLINK) copyCurrentHeardStateTo(svxlinkHeardList, svxlinkHeardCount, svxlinkLiveRecord, svxlinkLiveRecordMillis);
  else if (currentWatchSource == WATCH_MMDVM) copyCurrentHeardStateTo(mmdvmHeardList, mmdvmHeardCount, mmdvmLiveRecord, mmdvmLiveRecordMillis);
}

void loadActiveHeardCache() {
  if (currentWatchSource == WATCH_SVXLINK) restoreHeardStateFrom(svxlinkHeardList, svxlinkHeardCount, svxlinkLiveRecord, svxlinkLiveRecordMillis);
  else if (currentWatchSource == WATCH_MMDVM) restoreHeardStateFrom(mmdvmHeardList, mmdvmHeardCount, mmdvmLiveRecord, mmdvmLiveRecordMillis);
}

void setCurrentWatchSource(WatchSource source) {
  if (source == WATCH_DVSWITCH && !dvswitchFeatureEnabled()) source = WATCH_MMDVM;
  if (source == WATCH_SVXLINK && !svxlinkFeatureEnabled()) source = WATCH_MMDVM;
  if (source == WATCH_FRN && !frnFeatureEnabled()) source = WATCH_MMDVM;
  if (source == WATCH_APRS && !aprsFeatureEnabled()) source = WATCH_MMDVM;
  if (source == WATCH_WEATHER && !weatherFeatureEnabled()) source = WATCH_MMDVM;
  if (source == WATCH_HAMQSL && !hamqslFeatureEnabled()) source = WATCH_MMDVM;
  if (source == WATCH_ADSB && !adsbFeatureEnabled()) source = WATCH_MMDVM;
  if (source == WATCH_SCREEN_MIRROR && !screenMirrorFeatureEnabled()) source = WATCH_MMDVM;
  if (source == currentWatchSource) {
    loadActiveHeardCache();
    return;
  }
  saveActiveHeardCache();
  currentWatchSource = source;
  loadActiveHeardCache();
  if (currentWatchSource == WATCH_APRS || currentWatchSource == WATCH_WEATHER || currentWatchSource == WATCH_HAMQSL || currentWatchSource == WATCH_ADSB || currentWatchSource == WATCH_SCREEN_MIRROR) currentPage = PAGE_LIVE;
  lastPoll = 0;
  nextFetchHeard = false;
  requestRedraw();
}

void applyStartPageAfterBoot() {
  String choice = normalizedStartPageAfterBoot(true);

  if (choice == "dvswitch_live") {
    setCurrentWatchSource(WATCH_DVSWITCH);
    currentPage = PAGE_LIVE;
  } else if (choice == "dvswitch_last") {
    setCurrentWatchSource(WATCH_DVSWITCH);
    currentPage = PAGE_LAST;
  } else if (choice == "svxlink_live") {
    setCurrentWatchSource(WATCH_SVXLINK);
    currentPage = PAGE_LIVE;
  } else if (choice == "svxlink_last") {
    setCurrentWatchSource(WATCH_SVXLINK);
    currentPage = PAGE_LAST;
  } else if (choice == "frn_live") {
    setCurrentWatchSource(WATCH_FRN);
    currentPage = PAGE_LIVE;
  } else if (choice == "frn_clients") {
    setCurrentWatchSource(WATCH_FRN);
    currentPage = PAGE_LAST;
  } else if (choice == "aprs_live") {
    setCurrentWatchSource(WATCH_APRS);
    currentPage = PAGE_LIVE;
  } else if (choice == "weather_live") {
    setCurrentWatchSource(WATCH_WEATHER);
    currentPage = PAGE_LIVE;
  } else if (choice == "hamqsl_live") {
    setCurrentWatchSource(WATCH_HAMQSL);
    currentPage = PAGE_LIVE;
  } else if (choice == "adsb_live") {
    setCurrentWatchSource(WATCH_ADSB);
    currentPage = PAGE_LIVE;
  } else if (choice == "screen_mirror") {
    setCurrentWatchSource(WATCH_SCREEN_MIRROR);
    currentPage = PAGE_LIVE;
  } else if (choice == "mmdvm_last") {
    setCurrentWatchSource(WATCH_MMDVM);
    currentPage = PAGE_LAST;
  } else {
    setCurrentWatchSource(WATCH_MMDVM);
    currentPage = PAGE_LIVE;
  }

  previousPage = currentPage;
  requestRedraw();
}


bool heardListsEqual(const HeardRecord* a, int aCount, const HeardRecord* b, int bCount) {
  if (aCount != bCount) return false;
  for (int i = 0; i < aCount; i++) {
    if (!sameRecord(a[i], b[i])) return false;
  }
  return true;
}

String firstNonEmpty(const String& a, const String& b, const String& c, const String& d, const String& e, const String& f) {
  if (trimSafe(a).length()) return trimSafe(a);
  if (trimSafe(b).length()) return trimSafe(b);
  if (trimSafe(c).length()) return trimSafe(c);
  if (trimSafe(d).length()) return trimSafe(d);
  if (trimSafe(e).length()) return trimSafe(e);
  return trimSafe(f);
}

String prettyMetricValue(const String& value, const char* suffix, bool keepPercent) {
  String out = trimSafe(value);
  if (!out.length()) return "-";
  if (out.equalsIgnoreCase("n/a") || out.equalsIgnoreCase("nan") || out.equalsIgnoreCase("null")) return "-";
  if (!keepPercent) out.replace("%", "");
  if (suffix && strlen(suffix) > 0) {
    String suf = String(suffix);
    if (!out.endsWith(suf)) out += suf;
  }
  return out;
}


String uppercaseTrimmed(String value) {
  value = trimSafe(value);
  value.toUpperCase();
  return value;
}

String htmlEntityDecode(String value) {
  value.replace("&amp;", "&");
  value.replace("&quot;", "\"");
  value.replace("&#39;", "'");
  value.replace("&apos;", "'");
  value.replace("&nbsp;", " ");
  value.replace("&ndash;", "-");
  value.replace("&mdash;", "-");
  value.replace("&lt;", "<");
  value.replace("&gt;", ">");
  value.replace("&auml;", "ae"); value.replace("&Auml;", "AE"); value.replace("&AUML;", "AE");
  value.replace("&ouml;", "oe"); value.replace("&Ouml;", "OE"); value.replace("&OUML;", "OE");
  value.replace("&uuml;", "ue"); value.replace("&Uuml;", "UE"); value.replace("&UUML;", "UE");
  value.replace("&szlig;", "ss"); value.replace("&SZLIG;", "SS"); value.replace("&deg;", "deg");
  return trimSafe(value);
}

String readableAsciiText(String value) {
  value = trimSafe(value);
  value.replace("Ä", "AE"); value.replace("Ö", "OE"); value.replace("Ü", "UE");
  value.replace("ä", "ae"); value.replace("ö", "oe"); value.replace("ü", "ue");
  value.replace("ß", "ss"); value.replace("°", "deg");
  return value;
}

String stripHtmlTags(String html) {
  String out = "";
  out.reserve(html.length());
  bool inTag = false;
  bool pendingSpace = false;

  for (int i = 0; i < (int)html.length(); ++i) {
    char c = html.charAt(i);
    if (c == '<') {
      inTag = true;
      pendingSpace = true;
      continue;
    }
    if (c == '>') {
      inTag = false;
      pendingSpace = true;
      continue;
    }
    if (inTag) continue;

    if (c == '\r' || c == '\n' || c == '\t' || c == ' ') {
      pendingSpace = true;
      continue;
    }
    if (pendingSpace && out.length()) out += ' ';
    out += c;
    pendingSpace = false;
  }

  return htmlEntityDecode(out);
}

String targetDigitsOnly(const String& value) {
  String out = "";
  for (int i = 0; i < (int)value.length(); ++i) {
    char c = value.charAt(i);
    if (c >= '0' && c <= '9') out += c;
  }
  return out;
}

String trimLeadingZeros(String value) {
  value = trimSafe(value);
  int pos = 0;
  while (pos < (int)value.length() - 1 && value.charAt(pos) == '0') pos++;
  return value.substring(pos);
}

String normalizeW0chpMode(const String& rawMode) {
  String mode = normalizeModeName(rawMode);
  if (mode == "D-STAR") mode = "DSTAR";
  if (mode == "FUSION") mode = "YSF";
  if (mode == "DMR" || mode == "DSTAR" || mode == "YSF" || mode == "P25" || mode == "NXDN") return mode;
  return "";
}

bool targetListLookupSupported(const String& mode) {
#if ENABLE_TARGET_LIST_SD_LOOKUP
  return mode == "DMR" || mode == "DSTAR" || mode == "YSF" || mode == "P25" || mode == "NXDN";
#else
  (void)mode;
  return false;
#endif
}

String normalizeDstarReflectorKey(String value) {
  value = uppercaseTrimmed(value);
  if (!value.length()) return "";

  if (!value.startsWith("XLX")) return "";
  value = value.substring(3);

  String digits = targetDigitsOnly(value);
  if (!digits.length()) return "";
  while (digits.length() < 3) digits = "0" + digits;
  if (digits.length() > 3) digits = digits.substring(0, 3);
  return "XLX" + digits;
}

String normalizeTargetLookupKey(const String& mode, const String& target) {
  String m = normalizeW0chpMode(mode);
  String t = trimSafe(target);
  if (!m.length() || !t.length()) return "";

  if (m == "DSTAR") return normalizeDstarReflectorKey(t);

  String digits = targetDigitsOnly(t);
  if (!digits.length()) return "";
  return trimLeadingZeros(digits);
}

bool targetNumericCellMatches(const String& cell, const String& key) {
  String digits = trimLeadingZeros(targetDigitsOnly(cell));
  return digits.length() && key.length() && digits == key;
}

bool targetDstarCellMatches(const String& cell, const String& key) {
  return normalizeDstarReflectorKey(cell) == key;
}

const char* targetListDefaultPathForMode(const String& mode) {
  if (mode == "DMR")   return TARGET_LIST_DMR_PATH_DEFAULT;
  if (mode == "DSTAR") return TARGET_LIST_DSTAR_PATH_DEFAULT;
  if (mode == "YSF")   return TARGET_LIST_YSF_PATH_DEFAULT;
  if (mode == "P25")   return TARGET_LIST_P25_PATH_DEFAULT;
  if (mode == "NXDN")  return TARGET_LIST_NXDN_PATH_DEFAULT;
  return "";
}

String targetListOverrideUrlForMode(const String& mode) {
  if (mode == "DMR")   return trimSafe(cfg.targetListDmrUrl);
  if (mode == "DSTAR") return trimSafe(cfg.targetListDstarUrl);
  if (mode == "YSF")   return trimSafe(cfg.targetListYsfUrl);
  if (mode == "P25")   return trimSafe(cfg.targetListP25Url);
  if (mode == "NXDN")  return trimSafe(cfg.targetListNxdnUrl);
  return "";
}

String targetListUrlForMode(const String& mode) {
  String m = normalizeW0chpMode(mode);
  if (!targetListLookupSupported(m)) return "";

  String url = targetListOverrideUrlForMode(m);
  if (url.length()) return url;

  String base = trimSafe(cfg.targetListBaseUrl);
  if (!base.length()) base = String(TARGET_LIST_BASE_URL_DEFAULT);

  String path = String(targetListDefaultPathForMode(m));
  String lowerMode = m;
  lowerMode.toLowerCase();

  if (base.indexOf("%MODE%") >= 0 || base.indexOf("%PATH%") >= 0) {
    base.replace("%MODE%", lowerMode);
    base.replace("%PATH%", path);
    return base;
  }

  if (!base.endsWith("/")) base += "/";
  return base + path;
}

String targetListModeFieldName(const String& mode) {
  if (mode == "DMR") return "target_list_dmr_url";
  if (mode == "DSTAR") return "target_list_dstar_url";
  if (mode == "YSF") return "target_list_ysf_url";
  if (mode == "P25") return "target_list_p25_url";
  if (mode == "NXDN") return "target_list_nxdn_url";
  return "";
}

String targetListFileSizeText(const String& mode) {
  const char* path = targetListFilePathForMode(mode);
  if (!path || !strlen(path) || !storageExists(path)) return "Missing";
  File f = storageOpen(path, FILE_READ);
  if (!f) return "Unreadable";
  size_t bytes = f.size();
  f.close();
  if (bytes >= 1048576UL) return String((float)bytes / 1048576.0f, 2) + " MB";
  if (bytes >= 1024UL) return String((float)bytes / 1024.0f, 1) + " KB";
  return String((uint32_t)bytes) + " bytes";
}

const char* targetListFilePathForMode(const String& mode) {
  if (mode == "DMR")   return "/lookup/dmr.txt";
  if (mode == "DSTAR") return "/lookup/dstar.txt";
  if (mode == "YSF")   return "/lookup/ysf.txt";
  if (mode == "P25")   return "/lookup/p25.txt";
  if (mode == "NXDN")  return "/lookup/nxdn.txt";
  return "";
}

const char* targetListTempFilePathForMode(const String& mode) {
  if (mode == "DMR")   return "/lookup/dmr.tmp";
  if (mode == "DSTAR") return "/lookup/dstar.tmp";
  if (mode == "YSF")   return "/lookup/ysf.tmp";
  if (mode == "P25")   return "/lookup/p25.tmp";
  if (mode == "NXDN")  return "/lookup/nxdn.tmp";
  return "";
}

const char* targetListRawTempFilePathForMode(const String& mode) {
  if (mode == "DMR")   return "/lookup/dmr.raw";
  if (mode == "DSTAR") return "/lookup/dstar.raw";
  if (mode == "YSF")   return "/lookup/ysf.raw";
  if (mode == "P25")   return "/lookup/p25.raw";
  if (mode == "NXDN")  return "/lookup/nxdn.raw";
  return "";
}

int targetNameLookupCacheIndex(const String& mode, const String& key) {
  for (int i = 0; i < TARGET_LIST_LOOKUP_CACHE_SIZE; ++i) {
    if (targetNameLookupCache[i].valid && targetNameLookupCache[i].mode == mode && targetNameLookupCache[i].target == key) return i;
  }
  return -1;
}

struct TargetNameLookupCacheEntry* targetNameLookupCacheSlot(const String& mode, const String& key, bool createIfMissing) {
  int idx = targetNameLookupCacheIndex(mode, key);
  if (idx >= 0) return &targetNameLookupCache[idx];
  if (!createIfMissing) return nullptr;

  int slot = targetNameLookupCacheWriteIndex++ % TARGET_LIST_LOOKUP_CACHE_SIZE;
  targetNameLookupCache[slot] = TargetNameLookupCacheEntry();
  targetNameLookupCache[slot].mode = mode;
  targetNameLookupCache[slot].target = key;
  targetNameLookupCache[slot].valid = true;
  return &targetNameLookupCache[slot];
}

void clearTargetNameLookupCache() {
  for (int i = 0; i < TARGET_LIST_LOOKUP_CACHE_SIZE; ++i) targetNameLookupCache[i] = TargetNameLookupCacheEntry();
  targetNameLookupCacheWriteIndex = 0;
}

bool extractHtmlCellsFromRow(const String& row, String* cells, int maxCells, int& cellCount) {
  cellCount = 0;
  int pos = 0;
  while (pos >= 0 && pos < (int)row.length() && cellCount < maxCells) {
    int td = row.indexOf("<td", pos);
    int th = row.indexOf("<th", pos);
    int start = -1;
    bool header = false;

    if (td >= 0 && (th < 0 || td < th)) start = td;
    else if (th >= 0) { start = th; header = true; }
    else break;

    int gt = row.indexOf('>', start);
    if (gt < 0) break;
    String closeTag = header ? "</th>" : "</td>";
    int end = row.indexOf(closeTag, gt + 1);
    if (end < 0) break;

    String cell = stripHtmlTags(row.substring(gt + 1, end));
    if (cell.length()) cells[cellCount++] = cell;
    pos = end + closeTag.length();
  }
  return cellCount > 0;
}

String sanitizeTargetListName(String name) {
  name = readableAsciiText(htmlEntityDecode(name));
  name.replace("\r", " ");
  name.replace("\n", " ");
  name.replace("\t", " ");
  name.replace("|", "-");
  while (name.indexOf("  ") >= 0) name.replace("  ", " ");
  return trimSafe(name);
}

bool writeTargetListLine(Print& out, const String& mode, const String& rawKey, const String& rawName, int& writtenCount) {
  String key = normalizeTargetLookupKey(mode, rawKey);
  String name = sanitizeTargetListName(rawName);
  if (!key.length() || !name.length()) return false;

  out.print(key);
  out.print('|');
  out.println(name);
  writtenCount++;
  return true;
}

void writeTargetListEntriesFromCells(Print& out, const String& mode, String* cells, int cellCount, int& writtenCount) {
  if (cellCount < 2) return;

  if (mode == "DSTAR") {
    writeTargetListLine(out, mode, cells[0], cells[1], writtenCount);
    return;
  }

  if (mode == "YSF") {
    writeTargetListLine(out, mode, cells[0], cells[1], writtenCount);
    if (cellCount >= 6) writeTargetListLine(out, mode, cells[5], cells[1], writtenCount);
    return;
  }

  writeTargetListLine(out, mode, cells[0], cells[1], writtenCount);
}

bool writeTargetListFileFromW0chpHtml(const String& mode, const String& payload, const char* finalPath, const char* tmpPath, int& entryCount) {
  entryCount = 0;
  if (!ensureLookupDirectory()) return false;
  storageRemove(tmpPath);

  File out = storageOpen(tmpPath, FILE_WRITE);
  if (!out) return false;

  out.println("# MMDVM Display target-name list");
  out.println("# Format: target|name");
  out.println(String("# Mode: ") + mode);

  int pos = 0;
  while (pos >= 0 && pos < (int)payload.length()) {
    int rowStart = payload.indexOf("<tr", pos);
    if (rowStart < 0) break;
    int rowBodyStart = payload.indexOf('>', rowStart);
    if (rowBodyStart < 0) break;
    int rowEnd = payload.indexOf("</tr>", rowBodyStart + 1);
    if (rowEnd < 0) break;

    String row = payload.substring(rowBodyStart + 1, rowEnd);
    String cells[10];
    int cellCount = 0;
    if (extractHtmlCellsFromRow(row, cells, 10, cellCount)) {
      writeTargetListEntriesFromCells(out, mode, cells, cellCount, entryCount);
    }
    pos = rowEnd + 5;
  }

  out.close();

  if (entryCount <= 0) {
    storageRemove(tmpPath);
    return false;
  }

  storageRemove(finalPath);
  if (!storageRename(tmpPath, finalPath)) {
    storageRemove(tmpPath);
    return false;
  }
  return true;
}

bool writeTargetListFileFromPlainText(const String& mode, const String& payload, const char* finalPath, const char* tmpPath, int& entryCount) {
  entryCount = 0;
  if (!ensureLookupDirectory()) return false;
  storageRemove(tmpPath);

  File out = storageOpen(tmpPath, FILE_WRITE);
  if (!out) return false;

  out.println("# MMDVM Display target-name list");
  out.println("# Format: target|name");
  out.println(String("# Mode: ") + mode);

  int pos = 0;
  while (pos <= (int)payload.length()) {
    int end = payload.indexOf('\n', pos);
    if (end < 0) end = payload.length();
    String line = payload.substring(pos, end);
    String keyPart, namePart;
    if (splitTargetListLine(line, keyPart, namePart)) {
      writeTargetListLine(out, mode, keyPart, namePart, entryCount);
    }
    pos = end + 1;
    if (end >= (int)payload.length()) break;
  }

  out.close();

  if (entryCount <= 0) {
    storageRemove(tmpPath);
    return false;
  }

  storageRemove(finalPath);
  if (!storageRename(tmpPath, finalPath)) {
    storageRemove(tmpPath);
    return false;
  }
  return true;
}


bool httpDownloadToSdFile(const String& url, const char* path, int& codeOut, size_t& bytesOut, String* errorOut) {
  codeOut = 0;
  bytesOut = 0;
  if (errorOut) *errorOut = "";

  if (!path || !strlen(path)) {
    if (errorOut) *errorOut = "No temporary file path is configured.";
    return false;
  }
  if (!ensureLookupDirectory()) {
    if (errorOut) *errorOut = "Could not create /lookup on the SD card.";
    return false;
  }

  storageRemove(path);
  File out = storageOpen(path, FILE_WRITE);
  if (!out) {
    if (errorOut) *errorOut = String("Could not open ") + path + " for writing.";
    return false;
  }

  NetworkGuard net(NETWORK_LOCK_TIMEOUT_MS);
  if (!net) {
    out.close();
    storageRemove(path);
    codeOut = -98;
    if (errorOut) *errorOut = "Network is busy.";
    return false;
  }

  HTTPClient http;
  http.setConnectTimeout(HTTP_CONNECT_TIMEOUT_MS);
  http.setTimeout(HTTP_READ_TIMEOUT_MS);
  http.useHTTP10(true);
  http.setReuse(false);

  bool began = false;
  String lowerUrl = trimSafe(url);
  lowerUrl.toLowerCase();

  WiFiClient plainClient;
  WiFiClientSecure secureClient;
  if (lowerUrl.startsWith("https://")) {
    secureClient.setInsecure();
    began = http.begin(secureClient, url);
  } else {
    began = http.begin(plainClient, url);
  }

  if (!began) {
    out.close();
    storageRemove(path);
    codeOut = -1;
    plainClient.stop();
    secureClient.stop();
    if (errorOut) *errorOut = "HTTP begin failed.";
    return false;
  }

  http.setUserAgent(String("MMDVM-Display/") + DISPLAY_VERSION + " (operator=" + getDeviceCallsign() + ")");
  http.addHeader("Connection", "close");
  http.addHeader("Accept", "text/html,text/plain,*/*");

  codeOut = http.GET();
  if (codeOut != 200) {
    http.end();
    plainClient.stop();
    secureClient.stop();
    out.close();
    storageRemove(path);
    if (errorOut) *errorOut = String("HTTP ") + String(codeOut);
    return false;
  }

  Stream* stream = http.getStreamPtr();
  if (!stream) {
    http.end();
    plainClient.stop();
    secureClient.stop();
    out.close();
    storageRemove(path);
    if (errorOut) *errorOut = "HTTP stream unavailable.";
    return false;
  }
  int remaining = http.getSize();
  uint8_t buf[512];
  unsigned long lastProgress = millis();

  while (http.connected() && (remaining > 0 || remaining == -1)) {
    size_t avail = stream->available();
    if (avail) {
      int toRead = (int)((avail > sizeof(buf)) ? sizeof(buf) : avail);
      int readCount = stream->readBytes(buf, toRead);
      if (readCount > 0) {
        size_t written = out.write(buf, readCount);
        if (written != (size_t)readCount) {
          http.end();
          plainClient.stop();
          secureClient.stop();
          out.close();
          storageRemove(path);
          if (errorOut) *errorOut = "SD write failed while downloading.";
          return false;
        }
        bytesOut += (size_t)readCount;
        if (remaining > 0) remaining -= readCount;
        lastProgress = millis();
      }
    } else {
      if (millis() - lastProgress > (unsigned long)HTTP_READ_TIMEOUT_MS + 1000UL) break;
      delay(1);
    }
  }

  http.end();
  plainClient.stop();
  secureClient.stop();
  out.close();

  if (bytesOut == 0) {
    storageRemove(path);
    if (errorOut) *errorOut = "HTTP 200 but no response body was received.";
    return false;
  }
  return true;
}

void processTargetListHtmlRows(Print& out, const String& mode, String& buffer, int& entryCount, bool finalFlush) {
  while (buffer.length()) {
    String lower = buffer;
    lower.toLowerCase();

    int rowStart = lower.indexOf("<tr");
    if (rowStart < 0) {
      if (finalFlush) buffer = "";
      else if (buffer.length() > 32) buffer = buffer.substring(buffer.length() - 32);
      break;
    }

    if (rowStart > 0) {
      buffer.remove(0, rowStart);
      continue;
    }

    int rowBodyStart = lower.indexOf('>');
    if (rowBodyStart < 0) {
      if (buffer.length() > 8192) buffer = buffer.substring(buffer.length() - 32);
      break;
    }

    int rowEnd = lower.indexOf("</tr>", rowBodyStart + 1);
    if (rowEnd < 0) {
      if (buffer.length() > 16384) buffer = buffer.substring(buffer.length() - 32);
      break;
    }

    String row = buffer.substring(rowBodyStart + 1, rowEnd);
    String cells[10];
    int cellCount = 0;
    if (extractHtmlCellsFromRow(row, cells, 10, cellCount)) {
      writeTargetListEntriesFromCells(out, mode, cells, cellCount, entryCount);
    }
    buffer.remove(0, rowEnd + 5);
  }
}

bool writeTargetListFileFromW0chpHtmlFile(const String& mode, const char* rawPath, const char* finalPath, const char* tmpPath, int& entryCount) {
  entryCount = 0;
  if (!rawPath || !strlen(rawPath) || !ensureLookupDirectory()) return false;
  storageRemove(tmpPath);

  File in = storageOpen(rawPath, FILE_READ);
  if (!in) return false;

  File out = storageOpen(tmpPath, FILE_WRITE);
  if (!out) {
    in.close();
    return false;
  }

  out.println("# MMDVM Display target-name list");
  out.println("# Format: target|name");
  out.println(String("# Mode: ") + mode);

  String buffer;
  buffer.reserve(4096);
  char chunk[257];
  while (in.available()) {
    size_t n = in.readBytes(chunk, 256);
    if (n == 0) break;
    chunk[n] = 0;
    buffer += chunk;
    processTargetListHtmlRows(out, mode, buffer, entryCount, false);
  }
  processTargetListHtmlRows(out, mode, buffer, entryCount, true);

  in.close();
  out.close();

  if (entryCount <= 0) {
    storageRemove(tmpPath);
    return false;
  }

  storageRemove(finalPath);
  if (!storageRename(tmpPath, finalPath)) {
    storageRemove(tmpPath);
    return false;
  }
  return true;
}

bool writeTargetListFileFromPlainTextFile(const String& mode, const char* rawPath, const char* finalPath, const char* tmpPath, int& entryCount) {
  entryCount = 0;
  if (!rawPath || !strlen(rawPath) || !ensureLookupDirectory()) return false;
  storageRemove(tmpPath);

  File in = storageOpen(rawPath, FILE_READ);
  if (!in) return false;

  File out = storageOpen(tmpPath, FILE_WRITE);
  if (!out) {
    in.close();
    return false;
  }

  out.println("# MMDVM Display target-name list");
  out.println("# Format: target|name");
  out.println(String("# Mode: ") + mode);

  while (in.available()) {
    String line = in.readStringUntil('\n');
    String keyPart, namePart;
    if (splitTargetListLine(line, keyPart, namePart)) {
      writeTargetListLine(out, mode, keyPart, namePart, entryCount);
    }
  }

  in.close();
  out.close();

  if (entryCount <= 0) {
    storageRemove(tmpPath);
    return false;
  }

  storageRemove(finalPath);
  if (!storageRename(tmpPath, finalPath)) {
    storageRemove(tmpPath);
    return false;
  }
  return true;
}

bool downloadTargetListForMode(const String& mode, String* detailOut) {
#if ENABLE_TARGET_LIST_SD_LOOKUP
  String m = normalizeW0chpMode(mode);
  String url = targetListUrlForMode(m);
  const char* finalPath = targetListFilePathForMode(m);
  const char* tmpPath = targetListTempFilePathForMode(m);
  const char* rawPath = targetListRawTempFilePathForMode(m);
  if (detailOut) *detailOut = "";
  if (!url.length() || !finalPath || !strlen(finalPath) || !tmpPath || !strlen(tmpPath) || !rawPath || !strlen(rawPath)) {
    if (detailOut) *detailOut = "No source URL or file path is configured.";
    return false;
  }

  int code = 0;
  size_t bytes = 0;
  String downloadError;
  bool downloaded = httpDownloadToSdFile(url, rawPath, code, bytes, &downloadError);
  if (!downloaded) {
    String msg = "Target list download failed for " + m + " (HTTP " + String(code) + ")";
    if (downloadError.length()) msg += ": " + downloadError;
    msg += ".";
    if (detailOut) *detailOut = msg;
    return false;
  }

  int entries = 0;
  bool wrote = writeTargetListFileFromW0chpHtmlFile(m, rawPath, finalPath, tmpPath, entries);
  if (!wrote) {
    wrote = writeTargetListFileFromPlainTextFile(m, rawPath, finalPath, tmpPath, entries);
  }
  storageRemove(rawPath);

  if (!wrote) {
    String msg = "Could not convert target list for " + m + " to SD format. Downloaded " + String((uint32_t)bytes) + " bytes. Expected W0CHP HTML or text lines like 262|Germany.";
    if (detailOut) *detailOut = msg;
    return false;
  }

  clearTargetNameLookupCache();
  String msg = "Saved " + String(entries) + " " + m + " target names to " + String(finalPath) + " from " + String((uint32_t)bytes) + " downloaded bytes.";
  if (detailOut) *detailOut = msg;
  return true;
#else
  (void)mode;
  if (detailOut) *detailOut = "Target-list SD lookup is disabled at compile time.";
  return false;
#endif
}

bool splitTargetListLine(const String& line, String& keyPart, String& namePart) {
  String s = trimSafe(line);
  if (!s.length() || s.startsWith("#")) return false;

  int sep = s.indexOf('|');
  if (sep < 0) sep = s.indexOf('\t');
  if (sep < 0) sep = s.indexOf(';');
  if (sep < 0) sep = s.indexOf(',');
  if (sep < 0) {
    int p = 0;
    while (p < (int)s.length() && !isSpace((unsigned char)s.charAt(p))) p++;
    if (p <= 0 || p >= (int)s.length()) return false;
    sep = p;
  }

  keyPart = trimSafe(s.substring(0, sep));
  namePart = trimSafe(s.substring(sep + 1));
  return keyPart.length() && namePart.length();
}

bool lookupTargetNameInSdFile(const String& mode, const String& key, String& outName) {
#if ENABLE_TARGET_LIST_SD_LOOKUP
  outName = "";
  const char* path = targetListFilePathForMode(mode);
  if (!path || !strlen(path) || !storageExists(path)) return false;

  File f = storageOpen(path, FILE_READ);
  if (!f) return false;

  while (f.available()) {
    String line = f.readStringUntil('\n');
    String keyPart, namePart;
    if (!splitTargetListLine(line, keyPart, namePart)) continue;

    String lineKey = normalizeTargetLookupKey(mode, keyPart);
    if (lineKey.length() && lineKey == key) {
      outName = sanitizeTargetListName(namePart);
      f.close();
      return outName.length();
    }
  }

  f.close();
  return false;
#else
  (void)mode; (void)key; (void)outName;
  return false;
#endif
}

String targetNameLookupCached(const String& mode, const String& target) {
  if (!cfg.targetListLookupEnabled) return "";
  String m = normalizeW0chpMode(mode);
  String key = normalizeTargetLookupKey(m, target);
  if (!targetListLookupSupported(m) || !key.length()) return "";

  TargetNameLookupCacheEntry* entry = targetNameLookupCacheSlot(m, key, false);
  if (entry && entry->valid) return entry->found ? trimSafe(entry->name) : String("");

  String name;
  bool found = lookupTargetNameInSdFile(m, key, name);
  TargetNameLookupCacheEntry* slot = targetNameLookupCacheSlot(m, key, true);
  if (slot) {
    slot->mode = m;
    slot->target = key;
    slot->name = found ? name : String("");
    slot->valid = true;
    slot->found = found;
    slot->lastFetchMillis = millis();
  }
  return found ? name : String("");
}

bool targetListMissingForAnyMode() {
  const char* modes[] = { "DMR", "DSTAR", "YSF", "P25", "NXDN" };
  for (uint8_t i = 0; i < 5; ++i) {
    const char* path = targetListFilePathForMode(String(modes[i]));
    if (!path || !strlen(path) || !storageExists(path)) return true;
  }
  return false;
}

void processTargetNameLookups() {
#if ENABLE_TARGET_LIST_SD_LOOKUP && ENABLE_TARGET_LIST_AUTO_DOWNLOAD
  if (WiFi.status() != WL_CONNECTED) return;

  unsigned long now = millis();
  if (lastTargetListDownloadFailureMillis && now - lastTargetListDownloadFailureMillis < TARGET_LIST_AUTO_RETRY_MS) return;
  if (now - lastTargetListDownloadMillis < TARGET_LIST_DOWNLOAD_MIN_INTERVAL_MS) return;

  bool shouldDownload = targetListForceUpdateRequested || (!targetListBootUpdateFinished && (TARGET_LIST_REFRESH_EVERY_BOOT || targetListMissingForAnyMode()));
  if (!shouldDownload) {
    targetListBootUpdateFinished = true;
    return;
  }

  const char* modes[] = { "DMR", "DSTAR", "YSF", "P25", "NXDN" };
  for (uint8_t checked = 0; checked < 5; ++checked) {
    String mode = String(modes[targetListDownloadIndex % 5]);
    targetListDownloadIndex = (targetListDownloadIndex + 1) % 5;
    const char* path = targetListFilePathForMode(mode);
    if (!targetListForceUpdateRequested && path && strlen(path) && storageExists(path)) continue;

    lastTargetListDownloadMillis = now;
    bool ok = downloadTargetListForMode(mode);
    if (!ok) lastTargetListDownloadFailureMillis = now;

    if (!targetListForceUpdateRequested && !targetListMissingForAnyMode()) targetListBootUpdateFinished = true;
    if (targetListForceUpdateRequested && targetListDownloadIndex == 0) {
      targetListForceUpdateRequested = false;
      targetListBootUpdateFinished = true;
    }
    return;
  }

  targetListForceUpdateRequested = false;
  targetListBootUpdateFinished = true;
#endif
}

String lookupCommonTalkgroupName(const String& target) {
  String tg = trimSafe(target);
  if (!tg.length()) return "";
  if (tg == "9") return "Local";
  if (tg == "91") return "World-Wide";
  if (tg == "92") return "Europe";
  if (tg == "262") return "Germany";
  if (tg == "9990") return "Parrot";
  return "";
}

String resolveTargetLabel(const HeardRecord& rec) {
  String mode = normalizeModeName(rec.mode);
  if (mode == "DMR") return "TG";
  if (mode == "DSTAR" || mode == "D-STAR") return "REF";
  if (mode == "YSF" || mode == "FUSION") return "";
  if (mode == "P25" || mode == "NXDN") return "NET";
  if (mode == "SVXLINK") return "";
  return "DST";
}

bool targetPrefixSeparator(char c) {
  return c == ' ' || c == ':' || c == '-' || c == '#' || c == '\t';
}

String stripTargetLabelPrefix(String value, const String& label) {
  value = trimSafe(value);
  String cleanLabel = trimSafe(label);
  if (!value.length() || !cleanLabel.length()) return value;

  String upperValue = value;
  String upperLabel = cleanLabel;
  upperValue.toUpperCase();
  upperLabel.toUpperCase();

  if (upperValue == upperLabel) return "";
  if (!upperValue.startsWith(upperLabel)) return value;

  int pos = cleanLabel.length();
  if (pos >= (int)value.length()) return "";

  char nextChar = value.charAt(pos);
  if (targetPrefixSeparator(nextChar)) {
    while (pos < (int)value.length() && targetPrefixSeparator(value.charAt(pos))) pos++;
  } else if (!(nextChar >= '0' && nextChar <= '9')) {
    return value;
  }

  return trimSafe(value.substring(pos));
}

String cleanSvxlinkTargetValue(String value) {
  value = trimSafe(value);
  if (!value.length()) return value;

  value = stripTargetLabelPrefix(value, "DST TG");
  value = stripTargetLabelPrefix(value, "DST");
  value = stripTargetLabelPrefix(value, "TG");
  return trimSafe(value);
}

String cleanTargetValueForMode(String value, const String& mode) {
  value = trimSafe(value);
  if (!value.length()) return value;

  if (mode == "DMR") return stripTargetLabelPrefix(value, "TG");
  if (mode == "DSTAR" || mode == "D-STAR") return stripTargetLabelPrefix(value, "REF");
  if (mode == "YSF" || mode == "FUSION") return stripTargetLabelPrefix(value, "ROOM");
  if (mode == "P25" || mode == "NXDN") return stripTargetLabelPrefix(value, "NET");
  if (mode == "SVXLINK") return cleanSvxlinkTargetValue(value);
  return stripTargetLabelPrefix(value, "DST");
}

String joinTargetDisplay(const String& label, const String& target, const String& name) {
  String cleanLabel = trimSafe(label);
  String cleanTarget = trimSafe(target);
  String cleanName = trimSafe(name);

  String upperTarget = cleanTarget;
  String upperName = cleanName;
  upperTarget.toUpperCase();
  upperName.toUpperCase();
  if (upperTarget.length() && upperName == upperTarget) cleanName = "";

  String out = "";

  if (cleanLabel.length()) out += cleanLabel;
  if (cleanTarget.length()) {
    if (out.length()) out += " ";
    out += cleanTarget;
  }
  if (cleanName.length()) {
    if (out.length()) out += " ";
    out += cleanName;
  }
  return out.length() ? out : String("-");
}

String resolveTargetDisplay(const HeardRecord& rec) {
  String mode = normalizeModeName(rec.mode);
  String label = resolveTargetLabel(rec);
  String rawTarget = cleanTargetValueForMode(rec.target, mode);
  String explicitName = cleanTargetValueForMode(rec.targetName, mode);

  if (mode == "SVXLINK") {
    if (explicitName.length()) return explicitName;
    return rawTarget.length() ? rawTarget : String("-");
  }

  if (!explicitName.length()) {
    String cachedName = targetNameLookupCached(mode, rawTarget);
    if (cachedName.length()) explicitName = cachedName;
  }

  if (mode == "DMR") {
    String mapped = lookupCommonTalkgroupName(rawTarget);
    if (!explicitName.length() && mapped.length()) explicitName = mapped;
    return joinTargetDisplay(label, rawTarget, explicitName);
  }

  return joinTargetDisplay(label, rawTarget, explicitName);
}


String normalizeDmrTimeslot(String raw) {
  raw = trimSafe(raw);
  if (!raw.length()) return "";

  String upper = raw;
  upper.toUpperCase();
  upper.replace("TIME SLOT", "");
  upper.replace("TIMESLOT", "");
  upper.replace("SLOT", "");
  upper.replace("TS", "");
  upper.replace("#", "");
  upper.replace(":", "");
  upper.replace("-", "");
  upper.trim();

  if (upper == "1" || upper == "01") return "1";
  if (upper == "2" || upper == "02") return "2";
  return "";
}

String extractDmrTimeslotFromText(const String& text) {
  String upper = trimSafe(text);
  if (!upper.length()) return "";
  upper.toUpperCase();
  upper.replace("_", " ");
  upper.replace("/", " ");
  upper.replace(":", " ");
  upper.replace("-", " ");
  while (upper.indexOf("  ") >= 0) upper.replace("  ", " ");
  upper = " " + upper + " ";

  if (upper.indexOf(" TS1 ") >= 0 || upper.indexOf(" TS 1 ") >= 0 ||
      upper.indexOf(" SLOT1 ") >= 0 || upper.indexOf(" SLOT 1 ") >= 0 ||
      upper.indexOf(" TIME SLOT 1 ") >= 0 || upper.indexOf(" TIMESLOT 1 ") >= 0) return "1";

  if (upper.indexOf(" TS2 ") >= 0 || upper.indexOf(" TS 2 ") >= 0 ||
      upper.indexOf(" SLOT2 ") >= 0 || upper.indexOf(" SLOT 2 ") >= 0 ||
      upper.indexOf(" TIME SLOT 2 ") >= 0 || upper.indexOf(" TIMESLOT 2 ") >= 0) return "2";

  return "";
}

String dmrTimeslotLabel(const HeardRecord& rec) {
  if (normalizeModeName(rec.mode) != "DMR") return "";
  String ts = normalizeDmrTimeslot(rec.timeslot);
  return ts.length() ? String("TS") + ts : String("");
}

const HeardRecord& dmrTimeslotRecord(uint8_t slot) {
  return slot == 2 ? dmrTs2LiveRecord : dmrTs1LiveRecord;
}

unsigned long dmrTimeslotRecordMillis(uint8_t slot) {
  return slot == 2 ? dmrTs2LiveRecordMillis : dmrTs1LiveRecordMillis;
}

bool isDmrTimeslotLiveActive(uint8_t slot) {
  const HeardRecord& rec = dmrTimeslotRecord(slot);
  unsigned long tsMillis = dmrTimeslotRecordMillis(slot);
  if (!rec.valid || tsMillis == 0) return false;
  return (millis() - tsMillis) <= cfg.callsignHoldMs;
}

bool shouldShowDmrTimeslotLivePanel(bool active, const HeardRecord& rec) {
  (void)active;
  (void)rec;
  if (isSvxlinkBackend()) return false;

  return isDmrTimeslotLiveActive(1) && isDmrTimeslotLiveActive(2);
}

void clearDmrTimeslotLiveRecords() {
  dmrTs1LiveRecord = HeardRecord();
  dmrTs1LiveRecordMillis = 0;
  dmrTs2LiveRecord = HeardRecord();
  dmrTs2LiveRecordMillis = 0;
}

void noteDmrTimeslotLiveRecord(uint8_t slot, const HeardRecord& rec) {
  HeardRecord& dst = (slot == 2) ? dmrTs2LiveRecord : dmrTs1LiveRecord;
  unsigned long& dstMillis = (slot == 2) ? dmrTs2LiveRecordMillis : dmrTs1LiveRecordMillis;

  if (!sameRecord(dst, rec) || dstMillis == 0) {
    dst = rec;
    dstMillis = millis();
  }
}

void updateDmrTimeslotLiveRecordsFromList(const HeardRecord* list, int count) {
  bool foundTs1 = false;
  bool foundTs2 = false;

  for (int i = 0; i < count; i++) {
    const HeardRecord& rec = list[i];
    if (!rec.valid || normalizeModeName(rec.mode) != "DMR") continue;

    String ts = normalizeDmrTimeslot(rec.timeslot);
    if (ts == "1" && !foundTs1) {
      noteDmrTimeslotLiveRecord(1, rec);
      foundTs1 = true;
    } else if (ts == "2" && !foundTs2) {
      noteDmrTimeslotLiveRecord(2, rec);
      foundTs2 = true;
    }

    if (foundTs1 && foundTs2) break;
  }
}

void updateSessionInfoFromRecord(const HeardRecord& rec) {
  if (!rec.valid) return;
  sessionInfo.totalLiveHits++;
  sessionInfo.totalQsos++;
  String mode = normalizeModeName(rec.mode);
  if (mode == "DMR") sessionInfo.modeDMR++;
  else if (mode == "DSTAR" || mode == "D-STAR") sessionInfo.modeDSTAR++;
  else if (mode == "YSF" || mode == "FUSION") sessionInfo.modeYSF++;
  else if (mode == "P25") sessionInfo.modeP25++;
  else if (mode == "NXDN") sessionInfo.modeNXDN++;
  else if (mode == "POCSAG") sessionInfo.modePOCSAG++;

  String rssiText = trimSafe(rec.rssi);
  if (rssiText.length()) {
    int rssi = rssiText.toInt();
    if (rssi != 0 || rssiText == "0") {
      if (!sessionInfo.hasRssi) {
        sessionInfo.bestRssi = rssi;
        sessionInfo.worstRssi = rssi;
        sessionInfo.hasRssi = true;
      } else {
        if (rssi > sessionInfo.bestRssi) sessionInfo.bestRssi = rssi;
        if (rssi < sessionInfo.worstRssi) sessionInfo.worstRssi = rssi;
      }
    }
  }
}

#include "PiStarOS.h"

bool parseHeardArray(const String& payload) {
  if (!parsingSvxlinkData && normalizedBackend() == "pistaros") return PiStarOS::parse(payload);
#if DISPLAY_BACKEND_IS_DESKTOP
  return desktopParseHeardArrayRaw(payload);
#endif

  DynamicJsonDocument doc(32768);
  auto err = deserializeJson(doc, payload);
  if (err) {
    lastError = String("JSON: ") + err.c_str();
    return false;
  }

  JsonArray arr;
  if (doc.is<JsonArray>()) {
    arr = doc.as<JsonArray>();
  } else if (doc.is<JsonObject>()) {
    JsonObject root = doc.as<JsonObject>();
    parseSvxlinkStatusFromObject(root);
    parseModeStatusesFromObject(root);

    if (root["last_heard"].is<JsonArray>()) arr = root["last_heard"].as<JsonArray>();
    else if (root["traffic"].is<JsonArray>()) arr = root["traffic"].as<JsonArray>();
    else if (root["data"].is<JsonArray>()) arr = root["data"].as<JsonArray>();
    else if (root["results"].is<JsonArray>()) arr = root["results"].as<JsonArray>();
    else {
      lastError = "JSON object missing heard array";
      return false;
    }
  } else {
    lastError = "JSON root invalid";
    return false;
  }

  HeardRecord newList[MAX_HEARD];
  int newCount = 0;

  for (JsonObject obj : arr) {
    if (newCount >= MAX_HEARD) break;

    HeardRecord r;
    r.timeUtc   = normalizeHeardTimeDisplay(firstNonEmpty(String(obj["time_utc"] | ""), String(obj["timestamp"] | ""), String(obj["time"] | ""), String(obj["time_local"] | "")));
    r.mode      = firstNonEmpty(String(obj["mode"] | ""), String(obj["module"] | ""), String(obj["source_mode"] | ""));
    r.callsign  = normalizeHamCallsign(firstNonEmpty(String(obj["callsign"] | ""), String(obj["callsign_long"] | ""), String(obj["call"] | ""), String(obj["station"] | "")));
    String apiName = firstNonEmpty(
                      String(obj["name"] | ""),
                      String(obj["display_name"] | ""),
                      String(obj["full_name"] | ""),
                      String(obj["fullname"] | "")
                    );
    String apiFirstName = firstNonEmpty(String(obj["fname"] | ""), String(obj["first_name"] | ""), String(obj["firstname"] | ""), String(obj["forename"] | ""));
    String apiLastName  = firstNonEmpty(String(obj["lname"] | ""), String(obj["last_name"] | ""), String(obj["lastname"] | ""), String(obj["surname"] | ""));
    r.name      = trimSafe(apiName.length() ? apiName : buildOperatorName(apiFirstName, apiLastName));
    r.country   = firstNonEmpty(String(obj["country"] | ""), String(obj["country_name"] | ""));
    r.grid      = firstNonEmpty(String(obj["grid"] | ""), String(obj["locator"] | ""), String(obj["maidenhead"] | ""), String(obj["qth_locator"] | ""));
    r.target    = firstNonEmpty(String(obj["target"] | ""), String(obj["talkgroup"] | ""), String(obj["destination"] | ""), String(obj["reflector"] | ""));
    r.targetName= firstNonEmpty(String(obj["target_name"] | ""), String(obj["talkgroup_name"] | ""), String(obj["room_name"] | ""), String(obj["reflector_name"] | ""), String(obj["tg_name"] | ""));
    r.timeslot  = normalizeDmrTimeslot(firstNonEmpty(String(obj["timeslot"] | ""), String(obj["time_slot"] | ""), String(obj["timeSlot"] | ""), String(obj["slot"] | ""), String(obj["ts"] | "")));
    if (!r.timeslot.length()) r.timeslot = normalizeDmrTimeslot(firstNonEmpty(String(obj["TS"] | ""), String(obj["dmr_slot"] | ""), String(obj["dmrSlot"] | ""), String(obj["DMRSlot"] | ""), String(obj["TimeSlot"] | "")));
    if (!r.timeslot.length()) r.timeslot = extractDmrTimeslotFromText(firstNonEmpty(r.mode, r.target, r.targetName, String(obj["src"] | ""), String(obj["source"] | "")));
    r.src       = firstNonEmpty(String(obj["src"] | ""), String(obj["source"] | ""), String(obj["source_system"] | ""));
    r.duration  = firstNonEmpty(String(obj["duration"] | ""), String(obj["length"] | ""));
    r.loss      = firstNonEmpty(String(obj["loss"] | ""), String(obj["packet_loss"] | ""));
    r.ber       = firstNonEmpty(String(obj["bit_error_rate"] | ""), String(obj["ber"] | ""));
    r.rssi      = firstNonEmpty(String(obj["rssi"] | ""), String(obj["signal"] | ""));
    r.rxFreq    = firstNonEmpty(String(obj["rxFreq"] | ""), String(obj["rx_freq"] | ""), String(obj["RXFrequency"] | ""), String(obj["rx_frequency"] | ""));
    r.txFreq    = firstNonEmpty(String(obj["txFreq"] | ""), String(obj["tx_freq"] | ""), String(obj["TXFrequency"] | ""), String(obj["tx_frequency"] | ""));
    if (parsingSvxlinkData && !r.mode.length()) r.mode = "SVXLink";
    if (parsingSvxlinkData && !r.src.length()) r.src = "SVXRef";
    r.valid     = r.callsign.length() > 0;

    if (r.valid) {
      newList[newCount] = r;
      newCount++;
    }
  }

  applyRadioIdCacheToList(newList, newCount);
  inferModeStatusesFromHeard(newList, newCount);

  bool listChanged = !heardListsEqual(heardList, heardCount, newList, newCount);

  if (!parsingSvxlinkData) updateDmrTimeslotLiveRecordsFromList(newList, newCount);

  if (arr.size() == 0 || newCount == 0) {
    if (!parsingSvxlinkData) clearDmrTimeslotLiveRecords();
    if (heardCount != 0) {
      clearHeard();
      requestRedraw();
    }
    setFooterText(parsingSvxlinkData ? String("SVXLink API OK, no entries") : String("API OK, no entries"), !parsingSvxlinkData);
    return true;
  }

  if (listChanged) {
    clearHeard();
    for (int i = 0; i < newCount; i++) heardList[i] = newList[i];
    heardCount = newCount;
    requestRedraw();
  }

  if (newCount > 0) {
    if (newList[0].rxFreq.length()) currentRxFreq = newList[0].rxFreq;
    if (newList[0].txFreq.length()) currentTxFreq = newList[0].txFreq;
    queueRadioIdLookupForRecord(newList[0]);
    if (!sameRecord(liveRecord, newList[0])) {
      notifyCydNewHeardStation(liveRecord.callsign, newList[0].callsign);
      liveRecord = newList[0];
      updateSessionInfoFromRecord(liveRecord);
      liveRecordMillis = millis();
      requestRedraw();
      noteScreenActivity(false);
    } else if (!parsingSvxlinkData) {
      liveRecordMillis = millis();
    }
  }

  String okFooter = parsingSvxlinkData ? (String("SVXLink API updated from ") + displayBackendHost()) : (String("Updated from ") + displayBackendHost());
  setFooterText(okFooter, !parsingSvxlinkData);
  return true;
}

String htmlDecodeBasic(String s) {
  s.replace("&nbsp;", " ");
  s.replace("&amp;", "&");
  s.replace("&quot;", "\"");
  s.replace("&#39;", "'");
  s.replace("&lt;", "<");
  s.replace("&gt;", ">");
  return s;
}

String hamqslXmlTagValue(const String& xml, const String& tag, int from = 0, int* endOut = nullptr) {
  String openNeedle = "<" + tag;
  int open = xml.indexOf(openNeedle, from);
  while (open >= 0) {
    int after = open + openNeedle.length();
    if (after < (int)xml.length()) {
      char c = xml.charAt(after);
      if (c != '>' && c != ' ' && c != '\t' && c != '\r' && c != '\n') {
        open = xml.indexOf(openNeedle, after);
        continue;
      }
    }
    int gt = xml.indexOf(">", open);
    if (gt < 0) return "";
    String closeNeedle = "</" + tag + ">";
    int close = xml.indexOf(closeNeedle, gt + 1);
    if (close < 0) return "";
    if (endOut) *endOut = close + closeNeedle.length();
    String v = xml.substring(gt + 1, close);
    v = htmlDecodeBasic(v);
    v.trim();
    return v;
  }
  return "";
}

String hamqslXmlAttrValue(const String& openTag, const String& attr) {
  String needle = attr + "=";
  int p = openTag.indexOf(needle);
  if (p < 0) return "";
  p += needle.length();
  if (p >= (int)openTag.length()) return "";
  char q = openTag.charAt(p);
  if (q != '\"' && q != '\'') return "";
  int e = openTag.indexOf(String(q), p + 1);
  if (e < 0) return "";
  String v = openTag.substring(p + 1, e);
  v = htmlDecodeBasic(v);
  v.trim();
  return v;
}

bool hamqslBandConditionValue(const String& xml, const String& bandName, const String& dayNight, String& out) {
  int pos = 0;
  while (true) {
    int open = xml.indexOf("<band", pos);
    if (open < 0) return false;
    int gt = xml.indexOf(">", open);
    if (gt < 0) return false;
    String openTag = xml.substring(open, gt + 1);
    String name = hamqslXmlAttrValue(openTag, "name");
    String time = hamqslXmlAttrValue(openTag, "time");
    int close = xml.indexOf("</band>", gt + 1);
    if (close < 0) return false;
    if (name == bandName && time == dayNight) {
      out = htmlDecodeBasic(xml.substring(gt + 1, close));
      out.trim();
      return out.length() > 0;
    }
    pos = close + 7;
  }
}

String hamqslFriendlyVhfName(String name) {
  name.trim();
  if (name == "vhf-aurora") return "VHF Aurora";
  if (name == "E-Skip") return "E-Skip";
  if (name == "2m-Es") return "2m Es";
  if (name == "4m-Es") return "4m Es";
  return name;
}

uint16_t hamqslConditionColor(String value) {
  value.toLowerCase();
  if (value.indexOf("good") >= 0 || value.indexOf("open") >= 0 || value.indexOf("strong") >= 0 || value.indexOf("high") >= 0) return theme.good;
  if (value.indexOf("fair") >= 0 || value.indexOf("moderate") >= 0 || value.indexOf("active") >= 0 || value.indexOf("possible") >= 0) return theme.warn;
  if (value.indexOf("poor") >= 0 || value.indexOf("closed") >= 0 || value.indexOf("low") >= 0 || value.indexOf("none") >= 0 || value.indexOf("quiet") >= 0) return theme.bad;
  return theme.text;
}

bool parseHamqslXml(const String& payload) {
  if (payload.indexOf("<solar") < 0 || payload.indexOf("<solardata") < 0) return false;

  HamqslState data;
  data.updated = hamqslXmlTagValue(payload, "updated");
  data.solarFlux = hamqslXmlTagValue(payload, "solarflux");
  data.aIndex = hamqslXmlTagValue(payload, "aindex");
  data.kIndex = hamqslXmlTagValue(payload, "kindexnt");
  if (!data.kIndex.length()) data.kIndex = hamqslXmlTagValue(payload, "kindex");
  data.xray = hamqslXmlTagValue(payload, "xray");
  data.sunspots = hamqslXmlTagValue(payload, "sunspots");
  data.solarWind = hamqslXmlTagValue(payload, "solarwind");
  data.magneticField = hamqslXmlTagValue(payload, "magneticfield");
  data.geomagField = hamqslXmlTagValue(payload, "geomagfield");
  data.signalNoise = hamqslXmlTagValue(payload, "signalnoise");
  data.aurora = hamqslXmlTagValue(payload, "aurora");
  data.auroraLatitude = hamqslXmlTagValue(payload, "latdegree");
  data.muf = hamqslXmlTagValue(payload, "muf");
  data.fof2 = hamqslXmlTagValue(payload, "fof2");

  const char* hfNames[4] = { "80m-40m", "30m-20m", "17m-15m", "12m-10m" };
  for (uint8_t i = 0; i < 4; i++) {
    HamqslBandCondition band;
    band.name = hfNames[i];
    hamqslBandConditionValue(payload, band.name, "day", band.day);
    hamqslBandConditionValue(payload, band.name, "night", band.night);
    if (band.day.length() || band.night.length()) data.hfBands[data.hfBandCount++] = band;
  }

  int pos = 0;
  while (data.vhfConditionCount < 6) {
    int open = payload.indexOf("<phenomenon", pos);
    if (open < 0) break;
    int gt = payload.indexOf(">", open);
    if (gt < 0) break;
    int close = payload.indexOf("</phenomenon>", gt + 1);
    if (close < 0) break;
    String openTag = payload.substring(open, gt + 1);
    HamqslVhfCondition item;
    item.name = hamqslFriendlyVhfName(hamqslXmlAttrValue(openTag, "name"));
    item.location = hamqslXmlAttrValue(openTag, "location");
    item.condition = htmlDecodeBasic(payload.substring(gt + 1, close));
    item.condition.trim();
    if (item.name.length() || item.condition.length()) data.vhfConditions[data.vhfConditionCount++] = item;
    pos = close + 13;
  }

  data.valid = data.solarFlux.length() || data.sunspots.length() || data.aIndex.length() || data.kIndex.length() || data.hfBandCount > 0;
  if (!data.valid) return false;
  hamqslState = data;
  return true;
}

String extractHtmlText(const String& html) {
  String out;
  out.reserve(html.length());
  bool inTag = false;
  for (size_t i = 0; i < html.length(); i++) {
    char c = html[i];
    if (c == '<') { inTag = true; continue; }
    if (c == '>') { inTag = false; continue; }
    if (!inTag) out += c;
  }
  out = htmlDecodeBasic(out);
  out.replace("\n", " ");
  out.replace("\r", " ");
  out.trim();
  while (out.indexOf("  ") >= 0) out.replace("  ", " ");
  return out;
}

bool extractTableCellAfterHeader(const String& html, const String& headerLabel, String& valueOut) {
  int h = html.indexOf(">" + headerLabel + "</th>");
  if (h < 0) return false;
  int tdStart = html.indexOf("<td", h);
  if (tdStart < 0) return false;
  int gt = html.indexOf(">", tdStart);
  if (gt < 0) return false;
  int tdEnd = html.indexOf("</td>", gt);
  if (tdEnd < 0) return false;
  valueOut = extractHtmlText(html.substring(gt + 1, tdEnd));
  return valueOut.length() > 0;
}

bool extractDivCellAfterHeader(const String& html, const String& headerLabel, String& valueOut) {
  int h = html.indexOf(">" + headerLabel + "</div>");
  if (h < 0) return false;
  int cell = html.indexOf("divTableCell", h);
  if (cell < 0) return false;
  int gt = html.indexOf(">", cell);
  if (gt < 0) return false;
  int end = html.indexOf("</div>", gt);
  if (end < 0) return false;
  valueOut = extractHtmlText(html.substring(gt + 1, end));
  return valueOut.length() > 0;
}

bool extractWpsdTableFirstCellValue(const String& html, String& valueOut) {
  int tableStart = html.indexOf("<div class=\"divTable\"");
  if (tableStart < 0) return false;
  int bodyStart = html.indexOf("<div class=\"divTableBody\"", tableStart);
  if (bodyStart < 0) return false;
  int row2 = html.indexOf("<div class=\"divTableRow", bodyStart);
  if (row2 < 0) return false;
  row2 = html.indexOf("<div class=\"divTableRow", row2 + 1);
  if (row2 < 0) return false;

  int cell = html.indexOf("divTableCell", row2);
  if (cell < 0) return false;
  int gt = html.indexOf(">", cell);
  if (gt < 0) return false;
  int end = html.indexOf("</div>", gt);
  if (end < 0) return false;

  valueOut = extractHtmlText(html.substring(gt + 1, end));
  return valueOut.length() > 0;
}

bool extractPiStarTrxValue(const String& html, String& valueOut) {
  return extractTableCellAfterHeader(html, "Trx", valueOut);
}

bool extractWpsdStatusPill(const String& html, const String& label, ModeStatus& st) {
  int searchFrom = 0;
  while (true) {
    int pill = html.indexOf("<div class='status-pill ", searchFrom);
    if (pill < 0) return false;
    int pillEnd = html.indexOf("</div>", pill);
    if (pillEnd < 0) return false;

    int labelSpan = html.indexOf("<span>", pill);
    if (labelSpan < 0 || labelSpan > pillEnd) {
      searchFrom = pill + 10;
      continue;
    }
    int labelEnd = html.indexOf("</span>", labelSpan);
    if (labelEnd < 0 || labelEnd > pillEnd) {
      searchFrom = pill + 10;
      continue;
    }

    String pillLabel = extractHtmlText(html.substring(labelSpan, labelEnd + 7));
    if (pillLabel != label) {
      searchFrom = pillEnd + 6;
      continue;
    }

    st.known = true;
    String openTag = html.substring(pill, min(pill + 80, (int)html.length()));
    if (openTag.indexOf(" paused") >= 0 || openTag.indexOf(" inactive") >= 0) st.enabled = false;
    else st.enabled = true;
    return true;
  }
}

bool extractWpsdRadioInfoValue(const String& html, const String& headerLabel, String& valueOut) {
  int tableStart = html.indexOf("<div class=\"divTable\"");
  if (tableStart < 0) return false;
  int bodyStart = html.indexOf("<div class=\"divTableBody\"", tableStart);
  if (bodyStart < 0) return false;

  int row1 = html.indexOf("<div class=\"divTableRow", bodyStart);
  if (row1 < 0) return false;
  int row1End = html.indexOf("</div>", row1);
  if (row1End < 0) return false;
  int row2 = html.indexOf("<div class=\"divTableRow", row1End);
  if (row2 < 0) return false;

  String headers[16];
  int headerCount = 0;
  int pos = row1;
  while (headerCount < 16) {
    int cell = html.indexOf("divTableHeadCell", pos);
    if (cell < 0 || cell > row2) break;
    int gt = html.indexOf(">", cell);
    if (gt < 0 || gt > row2) break;
    int end = html.indexOf("</div>", gt);
    if (end < 0 || end > row2) break;
    headers[headerCount++] = extractHtmlText(html.substring(gt + 1, end));
    pos = end + 6;
  }

  String values[16];
  int valueCount = 0;
  pos = row2;
  while (valueCount < 16) {
    int cell = html.indexOf("divTableCell", pos);
    if (cell < 0) break;
    int gt = html.indexOf(">", cell);
    if (gt < 0) break;
    int end = html.indexOf("</div>", gt);
    if (end < 0) break;
    values[valueCount++] = extractHtmlText(html.substring(gt + 1, end));
    pos = end + 6;
    if (valueCount >= headerCount) break;
  }

  for (int i = 0; i < headerCount && i < valueCount; i++) {
    if (headers[i] == headerLabel) {
      valueOut = values[i];
      return valueOut.length() > 0;
    }
  }
  return false;
}

void parseModeCellWPSD(const String& html, const String& label, ModeStatus& st) {
  int pos = html.indexOf(">" + label + "</div>");
  if (pos < 0) return;
  int divStart = html.lastIndexOf("<div", pos);
  if (divStart < 0) return;
  String snippet = html.substring(divStart, min(pos + (int)label.length() + 20, (int)html.length()));
  st.known = true;
  if (snippet.indexOf("disabled-mode-cell") >= 0) st.enabled = false;
  else st.enabled = true;
}

void parseModeCellPiStar(const String& html, const String& label, ModeStatus& st) {
  int pos = html.indexOf(">" + label + "</td>");
  if (pos < 0) return;
  int tdStart = html.lastIndexOf("<td", pos);
  if (tdStart < 0) return;
  int gt = html.indexOf(">", tdStart);
  if (gt < 0 || gt > pos) return;
  String openTag = html.substring(tdStart, gt + 1);
  st.known = true;
  if (openTag.indexOf("#606060") >= 0 || openTag.indexOf("aria-disabled") >= 0) st.enabled = false;
  else st.enabled = true;
}

bool parseDashboardStatusHtml(const String& payload) {
  ModeStatus oldDMR = modeDMR;
  ModeStatus oldDSTAR = modeDSTAR;
  ModeStatus oldYSF = modeYSF;
  ModeStatus oldP25 = modeP25;
  ModeStatus oldNXDN = modeNXDN;
  ModeStatus oldPOCSAG = modePOCSAG;
  String oldHotspotRxFreq = hotspotRxFreq;
  String oldHotspotTxFreq = hotspotTxFreq;
  String oldHotspotStatusText = hotspotStatusText;

  bool hadKnownModes = modeDMR.known || modeDSTAR.known || modeYSF.known || modeP25.known || modeNXDN.known || modePOCSAG.known;
  resetModeStatuses();

  String rx, tx, statusText;
  if (normalizedBackend() == "wpsd") {
    extractWpsdStatusPill(payload, "DMR", modeDMR);
    extractWpsdStatusPill(payload, "D-Star", modeDSTAR);
    extractWpsdStatusPill(payload, "YSF", modeYSF);
    extractWpsdStatusPill(payload, "P25", modeP25);
    extractWpsdStatusPill(payload, "NXDN", modeNXDN);
    extractWpsdStatusPill(payload, "POCSAG", modePOCSAG);

    extractWpsdRadioInfoValue(payload, "TX Freq.", tx);
    extractWpsdRadioInfoValue(payload, "RX Freq.", rx);
    if (!tx.length() && !rx.length()) {
      if (extractWpsdRadioInfoValue(payload, "TX/RX Freq.", tx) && !rx.length()) rx = tx;
    }
    extractWpsdTableFirstCellValue(payload, statusText);
  } else {
    parseModeCellPiStar(payload, "DMR", modeDMR);
    parseModeCellPiStar(payload, "D-Star", modeDSTAR);
    parseModeCellPiStar(payload, "YSF", modeYSF);
    parseModeCellPiStar(payload, "P25", modeP25);
    parseModeCellPiStar(payload, "NXDN", modeNXDN);
    parseModeCellPiStar(payload, "POCSAG", modePOCSAG);

    extractTableCellAfterHeader(payload, "Tx", tx);
    extractTableCellAfterHeader(payload, "Rx", rx);
    extractPiStarTrxValue(payload, statusText);
  }

  tx = trimSafe(tx);
  rx = trimSafe(rx);
  statusText = trimSafe(statusText);
  tx.replace(" MHz", "");
  tx.replace("MHz", "");
  rx.replace(" MHz", "");
  rx.replace("MHz", "");
  tx.trim();
  rx.trim();

  if (tx.length()) hotspotTxFreq = tx;
  if (rx.length()) hotspotRxFreq = rx;
  if (statusText.length()) hotspotStatusText = statusText;

  bool modesKnownNow = modeDMR.known || modeDSTAR.known || modeYSF.known || modeP25.known || modeNXDN.known || modePOCSAG.known;
  if (!modesKnownNow && hadKnownModes) {
    modeDMR = oldDMR;
    modeDSTAR = oldDSTAR;
    modeYSF = oldYSF;
    modeP25 = oldP25;
    modeNXDN = oldNXDN;
    modePOCSAG = oldPOCSAG;
    modesKnownNow = true;
  }

  bool modeStatusChanged = !allModeStatusesEqual(oldDMR, oldDSTAR, oldYSF, oldP25, oldNXDN, oldPOCSAG) ||
                           oldHotspotRxFreq != hotspotRxFreq || oldHotspotTxFreq != hotspotTxFreq ||
                           oldHotspotStatusText != hotspotStatusText;
  if (modeStatusChanged) {
    requestRedraw();
    if (oldHotspotStatusText != hotspotStatusText) noteScreenActivity(false);
  }

  return modesKnownNow || hotspotRxFreq.length() || hotspotTxFreq.length();
}

String resolveRedirectUrl(const String& currentUrl, const String& locationHeader) {
  String loc = trimSafe(locationHeader);
  if (!loc.length()) return "";
  String locLower = loc;
  locLower.toLowerCase();
  if (locLower.startsWith("http://") || locLower.startsWith("https://")) return loc;

  String cur = trimSafe(currentUrl);
  String curLower = cur;
  curLower.toLowerCase();
  String scheme = curLower.startsWith("https://") ? "https:" : "http:";
  if (loc.startsWith("//")) return scheme + loc;

  int schemeEnd = cur.indexOf("://");
  if (schemeEnd < 0) return loc;
  int hostStart = schemeEnd + 3;
  int pathStart = cur.indexOf('/', hostStart);
  String origin = pathStart >= 0 ? cur.substring(0, pathStart) : cur;
  if (loc.startsWith("/")) return origin + loc;

  String base = cur;
  int query = base.indexOf('?');
  if (query >= 0) base = base.substring(0, query);
  int lastSlash = base.lastIndexOf('/');
  if (lastSlash >= hostStart) base = base.substring(0, lastSlash + 1);
  else base = origin + "/";
  return base + loc;
}

bool httpGetString(const String& url, String& payload, int& codeOut, const String& accept = "", const String& token = "") {
  payload = "";
  codeOut = 0;
  String currentUrl = trimSafe(url);

  for (uint8_t redirect = 0; redirect < 4; ++redirect) {
    payload = "";
    codeOut = 0;

    NetworkGuard net(NETWORK_LOCK_TIMEOUT_MS);
    if (!net) {
      codeOut = -98;
      return false;
    }

    HTTPClient http;
    http.setConnectTimeout(HTTP_CONNECT_TIMEOUT_MS);
    http.setTimeout(HTTP_READ_TIMEOUT_MS);
    http.useHTTP10(true);
    http.setReuse(false);
#if !DISPLAY_BACKEND_IS_DESKTOP
    const char* redirectHeaders[] = { "Location", "location" };
    http.collectHeaders(redirectHeaders, 2);
#endif

    bool began = false;
    String lowerUrl = trimSafe(currentUrl);
    lowerUrl.toLowerCase();

    WiFiClient plainClient;
    WiFiClientSecure secureClient;
    if (lowerUrl.startsWith("https://")) {
      secureClient.setInsecure();
      began = http.begin(secureClient, currentUrl);
    } else {
      began = http.begin(plainClient, currentUrl);
    }

    if (!began) {
      codeOut = -1;
      plainClient.stop();
      secureClient.stop();
      return false;
    }

    http.setUserAgent(String("MMDVM-Display/") + DISPLAY_VERSION + " (operator=" + getDeviceCallsign() + ")");
    http.addHeader("Connection", "close");
    if (accept.length()) http.addHeader("Accept", accept);
    if (token.length()) http.addHeader("X-Display-Token", token);

    codeOut = http.GET();
#ifndef USE_DESKTOP
    if (codeOut == HTTPC_ERROR_CONNECTION_REFUSED && WiFi.status() == WL_CONNECTED) {
      Serial.printf("[HTTP] connect -1 for %s; heap=%u largest=%u; retrying once\n",
                    currentUrl.c_str(), (unsigned)ESP.getFreeHeap(),
                    (unsigned)heap_caps_get_largest_free_block(MALLOC_CAP_8BIT));
      http.end();
      plainClient.stop();
      secureClient.stop();
      delay(250);

      began = lowerUrl.startsWith("https://") ? http.begin(secureClient, currentUrl) : http.begin(plainClient, currentUrl);
      if (began) {
        http.setConnectTimeout(HTTP_CONNECT_TIMEOUT_MS);
        http.setTimeout(HTTP_READ_TIMEOUT_MS);
        http.useHTTP10(true);
        http.setReuse(false);
        http.setUserAgent(String("MMDVM-Display/") + DISPLAY_VERSION + " (operator=" + getDeviceCallsign() + ")");
        http.addHeader("Connection", "close");
        if (accept.length()) http.addHeader("Accept", accept);
        if (token.length()) http.addHeader("X-Display-Token", token);
        codeOut = http.GET();
      }
    }
#endif
    if (codeOut == 200) payload = http.getString();

    String location = "";
    bool isRedirect = (codeOut == 301 || codeOut == 302 || codeOut == 303 || codeOut == 307 || codeOut == 308);
    if (isRedirect) {
#if !DISPLAY_BACKEND_IS_DESKTOP
      location = trimSafe(http.header("Location"));
      if (!location.length()) location = trimSafe(http.header("location"));
#else
      location = "";
#endif
    }

    http.end();
    plainClient.stop();
    secureClient.stop();

    if (codeOut == 200) return true;
    if (isRedirect && location.length()) {
      String nextUrl = resolveRedirectUrl(currentUrl, location);
      if (!nextUrl.length() || nextUrl == currentUrl) return false;
      currentUrl = nextUrl;
      delay(10);
      continue;
    }
    return false;
  }

  return false;
}


#if DISPLAY_BACKEND_IS_DESKTOP
[[maybe_unused]] static bool desktopJsonHasKeyRaw(const std::string& json, const char* key) {
  return desktopDataJsonFindValue(json, key) != std::string::npos;
}

static bool desktopJsonGetFloatRaw(const std::string& json, const char* key, float& out) {
  String v;
  if (!desktopDataJsonGetValue(json, key, v)) return false;
  v = trimSafe(v);
  if (!v.length()) return false;
  out = v.toFloat();
  return true;
}

static bool desktopJsonGetIntRaw(const std::string& json, const char* key, int& out) {
  String v;
  if (!desktopDataJsonGetValue(json, key, v)) return false;
  v = trimSafe(v);
  if (!v.length()) return false;
  out = v.toInt();
  return true;
}

static bool desktopParseWeatherResponseRaw(const String& payload) {
  std::string root = (std::string)payload;
  std::string mainObj;
  if (!desktopDataJsonGetObject(root, "main", mainObj)) {
    setFooterText("Weather JSON: main missing");
    desktopTrace("[DESKTOP][WEATHER] JSON parse failed: main object missing. Snippet: %.220s\n", root.c_str());
    return false;
  }

  std::string weatherArr;
  std::string firstWeather;
  if (desktopDataJsonGetArray(root, "weather", weatherArr)) {
    size_t pos = 0;
    desktopDataJsonNextObject(weatherArr, pos, firstWeather);
  }

  std::string windObj;
  desktopDataJsonGetObject(root, "wind", windObj);

  float f = 0.0f;
  int i = 0;
  if (!desktopJsonGetFloatRaw(mainObj, "temp", f)) {
    setFooterText("Weather JSON: temp missing");
    desktopTrace("[DESKTOP][WEATHER] JSON parse failed: main.temp missing. Main snippet: %.180s\n", mainObj.c_str());
    return false;
  }
  weatherState.tempC = f;
  weatherState.feelsLikeC = desktopJsonGetFloatRaw(mainObj, "feels_like", f) ? f : weatherState.tempC;
  weatherState.tempMinC = desktopJsonGetFloatRaw(mainObj, "temp_min", f) ? f : weatherState.tempC;
  weatherState.tempMaxC = desktopJsonGetFloatRaw(mainObj, "temp_max", f) ? f : weatherState.tempC;
  weatherState.pressureHpa = desktopJsonGetIntRaw(mainObj, "pressure", i) ? i : 0;
  weatherState.humidity = desktopJsonGetIntRaw(mainObj, "humidity", i) ? i : 0;
  weatherState.windSpeedMs = (!windObj.empty() && desktopJsonGetFloatRaw(windObj, "speed", f)) ? f : 0.0f;
  weatherState.windDeg = (!windObj.empty() && desktopJsonGetIntRaw(windObj, "deg", i)) ? i : 0;
  weatherState.visibilityM = desktopJsonGetIntRaw(root, "visibility", i) ? i : 0;

  String text;
  weatherState.icon = (!firstWeather.empty() && desktopDataJsonGetValue(firstWeather, "icon", text)) ? trimSafe(text) : String("");
  weatherState.summary = (!firstWeather.empty() && desktopDataJsonGetValue(firstWeather, "main", text)) ? trimSafe(text) : String("");
  weatherState.description = (!firstWeather.empty() && desktopDataJsonGetValue(firstWeather, "description", text)) ? trimSafe(text) : weatherState.summary;
  weatherState.location = desktopDataJsonGetValue(root, "name", text) ? trimSafe(text) : String("");

  weatherState.valid = true;
  weatherState.lastSuccessMillis = millis();
  if (desktopVerboseTraceEnabled()) {
    desktopTrace("[DESKTOP][WEATHER] parsed weather: %.1f C, %s, %s.\n",
                 weatherState.tempC,
                 weatherState.description.length() ? weatherState.description.c_str() : "no description",
                 weatherState.location.length() ? weatherState.location.c_str() : "no location");
  }
  return true;
}
#endif


static int weatherJsonSkipWs(const String& s, int i) {
  while (i < (int)s.length()) {
    char c = s.charAt(i);
    if (c != ' ' && c != '\t' && c != '\r' && c != '\n') break;
    i++;
  }
  return i;
}

static bool weatherJsonReadStringAt(const String& s, int i, String& out, int* endOut = nullptr) {
  out = "";
  if (i < 0 || i >= (int)s.length() || s.charAt(i) != '"') return false;
  bool esc = false;
  for (int j = i + 1; j < (int)s.length(); j++) {
    char c = s.charAt(j);
    if (esc) {
      switch (c) {
        case 'n': out += '\n'; break;
        case 'r': out += '\r'; break;
        case 't': out += '\t'; break;
        case 'b': out += '\b'; break;
        case 'f': out += '\f'; break;
        default: out += c; break;
      }
      esc = false;
      continue;
    }
    if (c == '\\') {
      esc = true;
      continue;
    }
    if (c == '"') {
      if (endOut) *endOut = j + 1;
      return true;
    }
    out += c;
  }
  return false;
}

static bool weatherJsonReadRawValueAt(const String& s, int i, String& out, int* endOut = nullptr) {
  i = weatherJsonSkipWs(s, i);
  out = "";
  if (i < 0 || i >= (int)s.length()) return false;
  if (s.charAt(i) == '"') return weatherJsonReadStringAt(s, i, out, endOut);

  int j = i;
  while (j < (int)s.length()) {
    char c = s.charAt(j);
    if (c == ',' || c == '}' || c == ']' || c == '\r' || c == '\n') break;
    j++;
  }
  out = s.substring(i, j);
  out.trim();
  if (endOut) *endOut = j;
  return out.length() > 0;
}

static int weatherJsonFindKeyValue(const String& json, const char* key, int from = 0) {
  String needle = String("\"") + key + "\"";
  int pos = from;
  while (pos >= 0 && pos < (int)json.length()) {
    int k = json.indexOf(needle, pos);
    if (k < 0) return -1;
    int colon = json.indexOf(':', k + needle.length());
    if (colon >= 0) return weatherJsonSkipWs(json, colon + 1);
    pos = k + needle.length();
  }
  return -1;
}

static bool weatherJsonGetValue(const String& json, const char* key, String& out, int from = 0) {
  int p = weatherJsonFindKeyValue(json, key, from);
  if (p < 0) return false;
  return weatherJsonReadRawValueAt(json, p, out);
}

static bool weatherJsonGetFloat(const String& json, const char* key, float& out, int from = 0) {
  String raw;
  if (!weatherJsonGetValue(json, key, raw, from)) return false;
  raw = trimSafe(raw);
  if (!raw.length()) return false;
  out = raw.toFloat();
  return true;
}

static bool weatherJsonExtractContainerAt(const String& json, int p, char openCh, char closeCh, String& out, int* endOut = nullptr) {
  p = weatherJsonSkipWs(json, p);
  if (p < 0 || p >= (int)json.length() || json.charAt(p) != openCh) return false;

  bool inStr = false;
  bool esc = false;
  int depth = 0;
  for (int i = p; i < (int)json.length(); i++) {
    char c = json.charAt(i);
    if (inStr) {
      if (esc) {
        esc = false;
      } else if (c == '\\') {
        esc = true;
      } else if (c == '"') {
        inStr = false;
      }
      continue;
    }

    if (c == '"') {
      inStr = true;
      continue;
    }
    if (c == openCh) depth++;
    else if (c == closeCh) {
      depth--;
      if (depth == 0) {
        out = json.substring(p, i + 1);
        if (endOut) *endOut = i + 1;
        return true;
      }
    }
  }
  return false;
}

static bool weatherJsonGetArray(const String& json, const char* key, String& out, int from = 0) {
  int p = weatherJsonFindKeyValue(json, key, from);
  if (p < 0) return false;
  return weatherJsonExtractContainerAt(json, p, '[', ']', out);
}

static bool weatherJsonGetObject(const String& json, const char* key, String& out, int from = 0) {
  int p = weatherJsonFindKeyValue(json, key, from);
  if (p < 0) return false;
  return weatherJsonExtractContainerAt(json, p, '{', '}', out);
}

static bool weatherJsonNextObject(const String& json, int& pos, String& objOut) {
  int start = json.indexOf('{', pos);
  if (start < 0) return false;
  int end = start;
  if (!weatherJsonExtractContainerAt(json, start, '{', '}', objOut, &end)) return false;
  pos = end;
  return true;
}

static bool parseWeatherForecastPayloadRaw(const String& payload) {
  String listJson;
  if (!weatherJsonGetArray(payload, "list", listJson)) {
    weatherState.forecastError = "Forecast list missing";
    return false;
  }

  String firstDate = "";
  int pos = 0;
  String item;
  while (weatherJsonNextObject(listJson, pos, item)) {
    String dtTxt;
    if (!weatherJsonGetValue(item, "dt_txt", dtTxt)) continue;
    dtTxt = trimSafe(dtTxt);
    if (dtTxt.length() < 13) continue;

    String date = dtTxt.substring(0, 10);
    if (!firstDate.length()) firstDate = date;
    if (date == firstDate) continue;

    int slot = -1;
    for (uint8_t i = 0; i < weatherState.forecastCount; i++) {
      if (weatherState.forecast[i].date == date) {
        slot = i;
        break;
      }
    }

    if (slot < 0) {
      if (weatherState.forecastCount >= WEATHER_FORECAST_DAYS) continue;
      slot = weatherState.forecastCount++;
      weatherState.forecast[slot] = WeatherForecastDay();
      weatherState.forecast[slot].valid = true;
      weatherState.forecast[slot].date = date;
      weatherState.forecast[slot].dayLabel = weatherForecastDayLabelFromDate(date);
    }

    String mainObj;
    float temp = weatherState.valid ? weatherState.tempC : 0.0f;
    float tempMin = temp;
    float tempMax = temp;
    if (weatherJsonGetObject(item, "main", mainObj)) {
      weatherJsonGetFloat(mainObj, "temp", temp);
      tempMin = temp;
      tempMax = temp;
      weatherJsonGetFloat(mainObj, "temp_min", tempMin);
      weatherJsonGetFloat(mainObj, "temp_max", tempMax);
    }

    WeatherForecastDay& day = weatherState.forecast[slot];
    if (day.sampleScore == 999) {
      day.tempMinC = tempMin;
      day.tempMaxC = tempMax;
    } else {
      day.tempMinC = min(day.tempMinC, tempMin);
      day.tempMaxC = max(day.tempMaxC, tempMax);
    }

    float popFloat = 0.0f;
    if (weatherJsonGetFloat(item, "pop", popFloat)) {
      int pop = (int)lroundf(popFloat * 100.0f);
      day.popPercent = max(day.popPercent, constrain(pop, 0, 100));
    }

    int hour = dtTxt.substring(11, 13).toInt();
    int sampleScore = abs(hour - 12);
    if (sampleScore < day.sampleScore) {
      String weatherArr;
      String firstWeather;
      int wpos = 0;
      if (weatherJsonGetArray(item, "weather", weatherArr) && weatherJsonNextObject(weatherArr, wpos, firstWeather)) {
        String icon;
        String description;
        String mainText;
        if (weatherJsonGetValue(firstWeather, "icon", icon)) day.icon = trimSafe(icon);
        if (weatherJsonGetValue(firstWeather, "description", description)) day.summary = trimSafe(description);
        else if (weatherJsonGetValue(firstWeather, "main", mainText)) day.summary = trimSafe(mainText);
      }
      day.sampleScore = sampleScore;
    }
  }

  if (weatherState.forecastCount == 0) {
    weatherState.forecastError = "No next-day forecast found";
    return false;
  }

  weatherState.forecastError = "";
  weatherState.forecastLastSuccessMillis = millis();
  return true;
}

#ifndef USE_DESKTOP
static void weatherForecastAddSample(const String& dtTxt,
                                     float temp,
                                     float tempMin,
                                     float tempMax,
                                     int popPercent,
                                     const String& icon,
                                     const String& summary,
                                     String& firstDate) {
  if (dtTxt.length() < 13) return;

  String date = dtTxt.substring(0, 10);
  if (!firstDate.length()) firstDate = date;
  if (date == firstDate) return;

  int slot = -1;
  for (uint8_t i = 0; i < weatherState.forecastCount; i++) {
    if (weatherState.forecast[i].date == date) {
      slot = i;
      break;
    }
  }

  if (slot < 0) {
    if (weatherState.forecastCount >= WEATHER_FORECAST_DAYS) return;
    slot = weatherState.forecastCount++;
    weatherState.forecast[slot] = WeatherForecastDay();
    weatherState.forecast[slot].valid = true;
    weatherState.forecast[slot].date = date;
    weatherState.forecast[slot].dayLabel = weatherForecastDayLabelFromDate(date);
  }

  WeatherForecastDay& day = weatherState.forecast[slot];
  if (day.sampleScore == 999) {
    day.tempMinC = tempMin;
    day.tempMaxC = tempMax;
  } else {
    day.tempMinC = min(day.tempMinC, tempMin);
    day.tempMaxC = max(day.tempMaxC, tempMax);
  }
  day.popPercent = max(day.popPercent, constrain(popPercent, 0, 100));

  int hour = dtTxt.substring(11, 13).toInt();
  int sampleScore = abs(hour - 12);
  if (sampleScore < day.sampleScore) {
    day.icon = trimSafe(icon);
    day.summary = readableAsciiText(summary);
    day.sampleScore = sampleScore;
  }
}

static bool parseWeatherForecastJsonStream(Stream& stream) {
  StaticJsonDocument<384> filter;
  filter["list"][0]["dt_txt"] = true;
  filter["list"][0]["main"]["temp"] = true;
  filter["list"][0]["main"]["temp_min"] = true;
  filter["list"][0]["main"]["temp_max"] = true;
  filter["list"][0]["pop"] = true;
  filter["list"][0]["weather"][0]["icon"] = true;
  filter["list"][0]["weather"][0]["description"] = true;
  filter["list"][0]["weather"][0]["main"] = true;

#if MMDVM_ESP32_DRAM_SAVER
  DynamicJsonDocument doc(7168);
#else
  DynamicJsonDocument doc(12288);
#endif
  DeserializationError err = deserializeJson(doc, stream, DeserializationOption::Filter(filter));
  if (err) {
    weatherState.forecastError = String("Forecast JSON: ") + err.c_str();
    return false;
  }

  JsonArray list = doc["list"].as<JsonArray>();
  if (list.isNull() || list.size() == 0) {
    weatherState.forecastError = "Forecast list missing";
    return false;
  }

  String firstDate = "";
  for (JsonObject item : list) {
    String dtTxt = trimSafe(String(item["dt_txt"] | ""));
    if (dtTxt.length() < 13) continue;

    JsonObject mainObj = item["main"].as<JsonObject>();
    float temp = weatherState.valid ? weatherState.tempC : 0.0f;
    float tempMin = temp;
    float tempMax = temp;
    if (!mainObj.isNull()) {
      if (!mainObj["temp"].isNull()) temp = mainObj["temp"].as<float>();
      tempMin = mainObj["temp_min"].isNull() ? temp : mainObj["temp_min"].as<float>();
      tempMax = mainObj["temp_max"].isNull() ? temp : mainObj["temp_max"].as<float>();
    }

    int popPercent = 0;
    if (!item["pop"].isNull()) popPercent = constrain((int)lroundf(item["pop"].as<float>() * 100.0f), 0, 100);

    JsonArray weatherArr = item["weather"].as<JsonArray>();
    JsonObject firstWeather = weatherArr.isNull() ? JsonObject() : weatherArr[0].as<JsonObject>();
    String icon = firstWeather.isNull() ? String("") : trimSafe(String(firstWeather["icon"] | ""));
    String summary = "";
    if (!firstWeather.isNull()) {
      summary = trimSafe(String(firstWeather["description"] | ""));
      if (!summary.length()) summary = trimSafe(String(firstWeather["main"] | ""));
    }

    weatherForecastAddSample(dtTxt, temp, tempMin, tempMax, popPercent, icon, summary, firstDate);
  }

  if (weatherState.forecastCount == 0) {
    weatherState.forecastError = "No next-day forecast found";
    return false;
  }

  weatherState.forecastError = "";
  weatherState.forecastLastSuccessMillis = millis();
  return true;
}

static bool fetchWeatherForecastDataStreamed(const String& url, int& codeOut) {
  codeOut = 0;

  NetworkGuard net(NETWORK_LOCK_TIMEOUT_MS);
  if (!net) {
    codeOut = -98;
    weatherState.forecastError = "Network busy";
    return false;
  }

  HTTPClient http;
  http.setConnectTimeout(HTTP_CONNECT_TIMEOUT_MS);
  http.setTimeout(HTTP_READ_TIMEOUT_MS);
  http.useHTTP10(true);
  http.setReuse(false);

  bool began = false;
  String lowerUrl = trimSafe(url);
  lowerUrl.toLowerCase();

  WiFiClient plainClient;
  WiFiClientSecure secureClient;
  if (lowerUrl.startsWith("https://")) {
    secureClient.setInsecure();
    began = http.begin(secureClient, url);
  } else {
    began = http.begin(plainClient, url);
  }

  if (!began) {
    codeOut = -1;
    weatherState.forecastError = "Forecast HTTP begin failed";
    plainClient.stop();
    secureClient.stop();
    return false;
  }

  http.setUserAgent(String("MMDVM-Display/") + DISPLAY_VERSION + " (operator=" + getDeviceCallsign() + ")");
  http.addHeader("Connection", "close");
  http.addHeader("Accept", "application/json");

  codeOut = http.GET();
#ifndef USE_DESKTOP
  if (codeOut == HTTPC_ERROR_CONNECTION_REFUSED && WiFi.status() == WL_CONNECTED) {
    Serial.printf("[WEATHER] forecast connect -1; heap=%u largest=%u; retrying once\n",
                  (unsigned)ESP.getFreeHeap(),
                  (unsigned)heap_caps_get_largest_free_block(MALLOC_CAP_8BIT));
    http.end();
    plainClient.stop();
    secureClient.stop();
    delay(250);
    began = lowerUrl.startsWith("https://") ? http.begin(secureClient, url) : http.begin(plainClient, url);
    if (began) {
      http.setConnectTimeout(HTTP_CONNECT_TIMEOUT_MS);
      http.setTimeout(HTTP_READ_TIMEOUT_MS);
      http.useHTTP10(true);
      http.setReuse(false);
      http.setUserAgent(String("MMDVM-Display/") + DISPLAY_VERSION + " (operator=" + getDeviceCallsign() + ")");
      http.addHeader("Connection", "close");
      http.addHeader("Accept", "application/json");
      codeOut = http.GET();
    }
  }
#endif
  bool ok = false;
  if (codeOut == 200) {
    Stream& stream = http.getStream();
    ok = parseWeatherForecastJsonStream(stream);
  } else {
    weatherState.forecastError = codeOut ? (String("Forecast HTTP: ") + String(codeOut)) : String("Forecast HTTP failed");
  }

  http.end();
  plainClient.stop();
  secureClient.stop();
  return ok;
}
#endif

bool fetchWeatherForecastData() {
  weatherState.forecastCount = 0;
  weatherState.forecastError = "";
  weatherState.forecastLastHttpCode = 0;
  for (uint8_t i = 0; i < WEATHER_FORECAST_DAYS; i++) {
    weatherState.forecast[i] = WeatherForecastDay();
  }

  if (!weatherConfigured()) {
    weatherState.forecastError = "Weather setup incomplete";
    return false;
  }
  if (WiFi.status() != WL_CONNECTED) {
    weatherState.forecastError = "Wi-Fi not connected";
    return false;
  }

  String url = weatherForecastRequestUrl();
  if (!url.length()) {
    weatherState.forecastError = "Forecast URL missing";
    return false;
  }

  int code = 0;

#if MMDVM_ESP32_DRAM_SAVER && !defined(USE_DESKTOP)
  bool ok = fetchWeatherForecastDataStreamed(url, code);
  weatherState.forecastLastHttpCode = code;
  weatherState.lastHttpCode = code;
  if (ok) return true;
#else
  String payload;
  bool httpOk = httpGetString(url, payload, code, "application/json");
  weatherState.forecastLastHttpCode = code;
  weatherState.lastHttpCode = code;
  if (!httpOk) {
    weatherState.forecastError = code ? (String("Forecast HTTP: ") + String(code)) : String("Forecast HTTP failed");
    return false;
  }

  if (parseWeatherForecastPayloadRaw(payload)) {
    return true;
  }
#endif

  if (!weatherState.forecastError.length()) {
    weatherState.forecastError = "Forecast parse failed";
  }
  return false;
}

bool fetchWeatherData() {
  if (!weatherConfigured() || WiFi.status() != WL_CONNECTED) {
#if DISPLAY_BACKEND_IS_DESKTOP
    static bool desktopWeatherConfigLogged = false;
    if (!desktopWeatherConfigLogged) {
      desktopWeatherConfigLogged = true;
      if (!weatherConfigured()) {
        desktopTrace("[DESKTOP][WEATHER] disabled or missing config. Set weather_enabled=true, weather_lat, weather_lon, and weather_api_key in config.json.\n");
      } else {
        desktopTrace("[DESKTOP][WEATHER] WiFi/network status is not connected in desktop simulation.\n");
      }
    }
#endif
    return false;
  }
  if (weatherState.fetchInProgress) return false;

  String url = weatherRequestUrl();
  if (!url.length()) return false;

  unsigned long startMs = millis();
  weatherState.fetchInProgress = true;
  weatherState.lastAttemptMillis = millis();

  String payload;
  int code = 0;
  bool httpOk = httpGetString(url, payload, code, "application/json");
  weatherState.lastHttpCode = code;
  if (!httpOk) {
    weatherState.fetchInProgress = false;
    if (code == -98) weatherState.lastAttemptMillis = 0;
    noteWeatherFetchResult(false, code);
    diagnosticsState.lastApiLatencyMs = millis() - startMs;
#if DISPLAY_BACKEND_IS_DESKTOP
    desktopTrace("[DESKTOP][WEATHER] HTTP fetch failed, code %d.\n", code);
#endif
    return false;
  }

#if DISPLAY_BACKEND_IS_DESKTOP
  bool desktopWeatherOk = desktopParseWeatherResponseRaw(payload);
  weatherState.fetchInProgress = false;
  noteWeatherFetchResult(desktopWeatherOk, code);
  diagnosticsState.lastApiLatencyMs = millis() - startMs;
  if (desktopWeatherOk) {
    fetchWeatherForecastData();
    requestRedraw();
  }
  return desktopWeatherOk;
#endif

  StaticJsonDocument<256> filter;
  filter["main"]["temp"] = true;
  filter["main"]["feels_like"] = true;
  filter["main"]["temp_min"] = true;
  filter["main"]["temp_max"] = true;
  filter["main"]["pressure"] = true;
  filter["main"]["humidity"] = true;
  filter["wind"]["speed"] = true;
  filter["wind"]["deg"] = true;
  filter["visibility"] = true;
  filter["weather"][0]["icon"] = true;
  filter["weather"][0]["main"] = true;
  filter["weather"][0]["description"] = true;
  filter["name"] = true;

  StaticJsonDocument<1536> doc;
  DeserializationError err = deserializeJson(doc, payload, DeserializationOption::Filter(filter));
  if (err) {
    weatherState.fetchInProgress = false;
    noteWeatherFetchResult(false, code);
    diagnosticsState.lastApiLatencyMs = millis() - startMs;
    return false;
  }

  JsonObject root = doc.as<JsonObject>();
  JsonArray weatherArr = root["weather"].as<JsonArray>();
  JsonObject mainObj = root["main"].as<JsonObject>();
  if (weatherArr.isNull() || weatherArr.size() == 0 || mainObj.isNull() || !mainObj.containsKey("temp")) {
    weatherState.fetchInProgress = false;
    noteWeatherFetchResult(false, code);
    diagnosticsState.lastApiLatencyMs = millis() - startMs;
    return false;
  }

  JsonObject first = weatherArr[0];
  JsonObject windObj = root["wind"].as<JsonObject>();
  weatherState.tempC = mainObj["temp"].as<float>();
  weatherState.feelsLikeC = mainObj["feels_like"].isNull() ? weatherState.tempC : mainObj["feels_like"].as<float>();
  weatherState.tempMinC = mainObj["temp_min"].isNull() ? weatherState.tempC : mainObj["temp_min"].as<float>();
  weatherState.tempMaxC = mainObj["temp_max"].isNull() ? weatherState.tempC : mainObj["temp_max"].as<float>();
  weatherState.pressureHpa = mainObj["pressure"].isNull() ? 0 : mainObj["pressure"].as<int>();
  weatherState.humidity = mainObj["humidity"].isNull() ? 0 : mainObj["humidity"].as<int>();
  weatherState.windSpeedMs = (windObj.isNull() || windObj["speed"].isNull()) ? 0.0f : windObj["speed"].as<float>();
  weatherState.windDeg = (windObj.isNull() || windObj["deg"].isNull()) ? 0 : windObj["deg"].as<int>();
  weatherState.visibilityM = root["visibility"].isNull() ? 0 : root["visibility"].as<int>();
  weatherState.icon = trimSafe(first["icon"].isNull() ? String("") : first["icon"].as<String>());
  weatherState.summary = readableAsciiText(!first["main"].isNull() ? first["main"].as<String>() : (!first["description"].isNull() ? first["description"].as<String>() : String("")));
  weatherState.description = readableAsciiText(!first["description"].isNull() ? first["description"].as<String>() : (!first["main"].isNull() ? first["main"].as<String>() : String("")));
  weatherState.location = readableAsciiText(root["name"].isNull() ? String("") : root["name"].as<String>());
  weatherState.valid = true;
  weatherState.lastSuccessMillis = millis();
  weatherState.fetchInProgress = false;
  noteWeatherFetchResult(true, code);
  fetchWeatherForecastData();
  diagnosticsState.lastApiLatencyMs = millis() - startMs;

  requestRedraw();
  return true;
}


bool fetchHamqslData() {
  if (!hamqslConfigured() || WiFi.status() != WL_CONNECTED) {
#if DISPLAY_BACKEND_IS_DESKTOP
    static bool desktopHamqslConfigLogged = false;
    if (!desktopHamqslConfigLogged) {
      desktopHamqslConfigLogged = true;
      desktopTrace("[DESKTOP][HAMQSL] disabled/missing config or WiFi/network status is not connected.\n");
    }
#endif
    return false;
  }
  if (hamqslState.fetchInProgress) return false;

  String url = hamqslRequestUrl();
  if (!url.length()) return false;

  unsigned long startMs = millis();
  hamqslState.fetchInProgress = true;
  hamqslState.lastAttemptMillis = millis();
  requestRedraw();

  String payload;
  int code = 0;
  bool httpOk = httpGetString(url, payload, code, "application/xml, text/xml, text/plain;q=0.9, */*;q=0.5");
  hamqslState.lastHttpCode = code;
  if (!httpOk) {
    hamqslState.fetchInProgress = false;
    hamqslState.error = code == -98 ? String("Network busy") : (String("HTTP ") + String(code));
    noteHamqslFetchResult(false, code);
    diagnosticsState.lastApiLatencyMs = millis() - startMs;
    requestRedraw();
    return false;
  }

  unsigned long attemptMs = hamqslState.lastAttemptMillis;
  if (!parseHamqslXml(payload)) {
    hamqslState.fetchInProgress = false;
    hamqslState.error = "HAMQSL XML parse failed";
    noteHamqslFetchResult(false, code);
    diagnosticsState.lastApiLatencyMs = millis() - startMs;
    requestRedraw();
    return false;
  }

  hamqslState.valid = true;
  hamqslState.fetchInProgress = false;
  hamqslState.lastAttemptMillis = attemptMs;
  hamqslState.lastSuccessMillis = millis();
  hamqslState.lastHttpCode = code;
  hamqslState.error = "";
  noteHamqslFetchResult(true, code);
  diagnosticsState.lastApiLatencyMs = millis() - startMs;
  requestRedraw();
  return true;
}


String svxCleanDashboardText(String s) {
  s = htmlDecodeBasic(s);
  s.replace("\n", " ");
  s.replace("\r", " ");
  s.replace("\t", " ");
  s.trim();
  while (s.indexOf("  ") >= 0) s.replace("  ", " ");
  return s;
}

bool svxExtractModeFromText(const String& text, String& modeOut) {
  int p = text.indexOf("Mode:");
  if (p < 0) return false;
  int start = p + 5;
  while (start < (int)text.length() && text[start] == ' ') start++;
  int end = start;
  while (end < (int)text.length()) {
    char c = text[end];
    if (c == ' ' || c == '<' || c == '&') break;
    end++;
  }
  modeOut = text.substring(start, end);
  modeOut.trim();
  return modeOut.length() > 0;
}

bool svxExtractLastRebootFromHtml(const String& html, String& rebootOut) {
  int p = html.indexOf("Last Reboot");
  if (p < 0) return false;
  int end = html.indexOf("</td>", p);
  if (end < 0) end = min(p + 160, (int)html.length());
  String txt = extractHtmlText(html.substring(p, end));
  txt.replace("Last Reboot", "");
  txt.trim();
  rebootOut = svxCleanDashboardText(txt);
  return rebootOut.length() > 0;
}

bool svxExtractTableItems(const String& html, const String& title, String items[], uint8_t maxItems, uint8_t& countOut) {
  countOut = 0;
  int titlePos = html.indexOf(title);
  if (titlePos < 0) return false;
  int tableEnd = html.indexOf("</table>", titlePos);
  if (tableEnd < 0) return false;

  int pos = titlePos;
  while (countOut < maxItems) {
    int td = html.indexOf("<td", pos);
    if (td < 0 || td > tableEnd) break;
    int gt = html.indexOf(">", td);
    if (gt < 0 || gt > tableEnd) break;
    int tdEnd = html.indexOf("</td>", gt);
    if (tdEnd < 0 || tdEnd > tableEnd) break;

    String item = svxCleanDashboardText(extractHtmlText(html.substring(gt + 1, tdEnd)));
    if (item.length() && item != "No Modules") {
      items[countOut++] = item;
    }
    pos = tdEnd + 5;
  }
  return countOut > 0;
}

bool svxExtractModules(const String& html) {
  svxlinkModuleCount = 0;
  int titlePos = html.indexOf("Modules Loaded");
  if (titlePos < 0) return false;
  int tableEnd = html.indexOf("</table>", titlePos);
  if (tableEnd < 0) return false;

  int pos = titlePos;
  while (svxlinkModuleCount < SVXLINK_MAX_MODULES) {
    int td = html.indexOf("<td", pos);
    if (td < 0 || td > tableEnd) break;
    int gt = html.indexOf(">", td);
    if (gt < 0 || gt > tableEnd) break;
    int tdEnd = html.indexOf("</td>", gt);
    if (tdEnd < 0 || tdEnd > tableEnd) break;

    String item = svxCleanDashboardText(extractHtmlText(html.substring(gt + 1, tdEnd)));
    if (item.length() && item != "No Modules") {
      String openTag = html.substring(td, min(gt + 1, (int)html.length()));
      svxlinkModules[svxlinkModuleCount].name = item;
      svxlinkModules[svxlinkModuleCount].active = (openTag.indexOf("MediumSeaGreen") >= 0 || openTag.indexOf("green") >= 0);
      svxlinkModuleCount++;
    }
    pos = tdEnd + 5;
  }
  return svxlinkModuleCount > 0;
}

bool svxNormalizeReflectorStatusChunk(String chunk, String& statusOut) {
  chunk = svxCleanDashboardText(chunk);
  if (!chunk.length()) return false;

  String lower = chunk;
  lower.toLowerCase();

  if (lower.indexOf("not connected") >= 0 || lower.indexOf("disconnected") >= 0 || lower.indexOf("disconnect") >= 0) {
    statusOut = "Not connected";
    return true;
  }
  if (lower.indexOf("no status") >= 0 || lower.indexOf("unknown") >= 0) {
    statusOut = "No status";
    return true;
  }
  if (lower.indexOf("connected") >= 0 || lower.indexOf("online") >= 0 || lower.indexOf("active") >= 0) {
    statusOut = "Connected";
    return true;
  }
  return false;
}

bool svxDashboardHasReflectorConnectionEvidence(const String& text) {
  String lower = text;
  lower.toLowerCase();

  bool reflectorLogicLoaded = lower.indexOf("reflectorlogic") >= 0;
  bool reflectorHostShown = lower.indexOf("reflector-network") >= 0 || lower.indexOf("svxreflector") >= 0;
  bool talkgroupDataShown = lower.indexOf("tg default") >= 0 || lower.indexOf("tg monitor") >= 0 || lower.indexOf("tg active") >= 0;
  bool activityShown = lower.indexOf("svxreflector activity") >= 0;

  return reflectorLogicLoaded && reflectorHostShown && (talkgroupDataShown || activityShown);
}

bool svxExtractReflectorStatusFromDashboardText(const String& text, String& statusOut) {
  int label = text.indexOf("1.reflector");
  int labelLen = 11;
  if (label < 0) {
    label = text.indexOf("reflector-network");
    labelLen = 17;
  }
  if (label < 0) {
    label = text.indexOf("Reflector");
    labelLen = 9;
  }
  if (label < 0) return false;

  int start = label + labelLen;
  int end = text.length();
  const char* stopLabels[] = {
    "TG Default", "TG Monitor", "TG Active", "Repeater Status", "Radio Status",
    "EchoLink Users", "TXing", "Systeminfo", "SVXReflector Activity", "Last Reboot"
  };
  for (uint8_t i = 0; i < sizeof(stopLabels) / sizeof(stopLabels[0]); i++) {
    int p = text.indexOf(stopLabels[i], start);
    if (p >= start && p < end) end = p;
  }

  String chunk = text.substring(start, end);
  return svxNormalizeReflectorStatusChunk(chunk, statusOut);
}

uint8_t svxCollectTdTexts(const String& rowHtml, String cells[], uint8_t maxCells) {
  uint8_t count = 0;
  int pos = 0;
  while (count < maxCells) {
    int td = rowHtml.indexOf("<td", pos);
    if (td < 0) break;
    int gt = rowHtml.indexOf(">", td);
    if (gt < 0) break;
    int tdEnd = rowHtml.indexOf("</td>", gt);
    if (tdEnd < 0) break;
    cells[count++] = svxCleanDashboardText(extractHtmlText(rowHtml.substring(gt + 1, tdEnd)));
    pos = tdEnd + 5;
  }
  return count;
}

bool svxApplyParsedHeardList(HeardRecord newList[], int newCount, const String& okFooter) {
  applyRadioIdCacheToList(newList, newCount);
  inferModeStatusesFromHeard(newList, newCount);

  bool listChanged = !heardListsEqual(heardList, heardCount, newList, newCount);

  if (newCount == 0) {
    if (heardCount != 0) {
      clearHeard();
      requestRedraw();
    }
    setFooterText(okFooter.length() ? okFooter : String("SVXLink dashboard OK, no entries"), !parsingSvxlinkData);
    return true;
  }

  if (listChanged) {
    clearHeard();
    for (int i = 0; i < newCount; i++) heardList[i] = newList[i];
    heardCount = newCount;
    requestRedraw();
  }

  if (newCount > 0) {
    queueRadioIdLookupForRecord(newList[0]);
    if (!sameRecord(liveRecord, newList[0])) {
      notifyCydNewHeardStation(liveRecord.callsign, newList[0].callsign);
      liveRecord = newList[0];
      updateSessionInfoFromRecord(liveRecord);
      liveRecordMillis = millis();
      requestRedraw();
      noteScreenActivity(false);
    } else if (!parsingSvxlinkData) {
      liveRecordMillis = millis();
    }
  }

  setFooterText(okFooter.length() ? okFooter : String("SVXLink dashboard OK"), !parsingSvxlinkData);
  return true;
}

bool svxParseLastHeardFromHtml(const String& html) {
  int marker = html.indexOf("SVXReflector Activity");
  if (marker < 0) marker = html.indexOf("LastHeard");
  if (marker < 0) return false;

  int tableStart = html.indexOf("<table", marker);
  if (tableStart < 0) return false;
  int tableEnd = html.indexOf("</table>", tableStart);
  if (tableEnd < 0) return false;

  HeardRecord newList[MAX_HEARD];
  int newCount = 0;

  int pos = tableStart;
  while (newCount < MAX_HEARD) {
    int tr = html.indexOf("<tr", pos);
    if (tr < 0 || tr > tableEnd) break;
    int trEnd = html.indexOf("</tr>", tr);
    if (trEnd < 0 || trEnd > tableEnd) break;

    String row = html.substring(tr, trEnd + 5);
    String cells[8];
    uint8_t cellCount = svxCollectTdTexts(row, cells, 8);

    if (cellCount >= 5) {
      String timeText = cells[0];
      String callText = cells[1];
      String tgText = cells[2];
      String sourceText = (cellCount >= 5) ? cells[4] : "";
      String tgName = (cellCount >= 6) ? cells[5] : "";

      callText.trim();
      tgText.trim();
      sourceText.trim();
      tgName.trim();

      if (callText.length() && callText != "Callsign" && tgText.length() && tgText != "TG #") {
        HeardRecord r;
        r.timeUtc = normalizeHeardTimeDisplay(timeText);
        r.mode = "SVXLink";
        r.callsign = normalizeHamCallsign(callText);
        r.target = tgText;
        if (!r.target.startsWith("TG")) r.target = "TG " + r.target;
        r.targetName = tgName;
        r.src = sourceText.length() ? sourceText : String("SVXRef");
        r.valid = true;
        newList[newCount++] = r;
      }
    }

    pos = trEnd + 5;
  }

  return svxApplyParsedHeardList(newList, newCount, "SVXLink dashboard OK");
}

bool parseSvxlinkDashboardHtml(const String& payload) {
  if (payload.indexOf("SVXLink Info") < 0 && payload.indexOf("SVXReflector Activity") < 0 && payload.indexOf("Dashboard") < 0) {
    lastError = "SVXLink dashboard HTML not recognized";
    return false;
  }

  String oldRadioStatus = svxlinkRadioStatus;
  String oldReflectorStatus = svxlinkReflectorStatus;
  String oldActiveTg = svxlinkActiveTg;
  String oldMonitor = svxlinkMonitorTgs;

  String text = svxCleanDashboardText(extractHtmlText(payload));

  if (!svxlinkNetworkName.length()) svxlinkNetworkName = activeBackendHost();

  String val;
  if (extractTableCellAfterHeader(payload, "TG Default", val)) svxlinkDefaultTg = val;
  if (extractTableCellAfterHeader(payload, "TG Monitor", val)) svxlinkMonitorTgs = val;
  if (extractTableCellAfterHeader(payload, "TG Active", val)) svxlinkActiveTg = val;
  if (extractTableCellAfterHeader(payload, "Radio Status", val) || extractTableCellAfterHeader(payload, "Repeater Status", val)) svxlinkRadioStatus = val;
  if (svxExtractModeFromText(text, val)) svxlinkModeText = val;
  if (svxExtractLastRebootFromHtml(payload, val)) svxlinkLastReboot = val;

  bool reflectorEvidence = svxDashboardHasReflectorConnectionEvidence(text);
  if (svxExtractReflectorStatusFromDashboardText(text, val)) {
    if (val.equalsIgnoreCase("No status") && reflectorEvidence) val = "Connected";
    svxlinkReflectorStatus = val;
  } else if (reflectorEvidence) {
    svxlinkReflectorStatus = "Connected";
  }

  svxExtractTableItems(payload, "Active Logics", svxlinkLogics, SVXLINK_MAX_LOGICS, svxlinkLogicCount);
  svxExtractModules(payload);

  if (!svxlinkCallsign.length()) {
    int p = text.indexOf("Dashboard ");
    if (p >= 0) {
      int start = p + 10;
      int end = text.indexOf(" Host:", start);
      if (end < 0) end = text.indexOf(" Lokale Zeit:", start);
      if (end > start) {
        svxlinkCallsign = text.substring(start, end);
        svxlinkCallsign.trim();
      }
    }
  }

  svxlinkLastSuccessMillis = millis();
  bool statusChanged = oldRadioStatus != svxlinkRadioStatus || oldReflectorStatus != svxlinkReflectorStatus ||
                       oldActiveTg != svxlinkActiveTg || oldMonitor != svxlinkMonitorTgs;

  bool heardOk = svxParseLastHeardFromHtml(payload);
  if (statusChanged) {
    requestRedraw();
    noteScreenActivity(false);
  }
  return heardOk || svxlinkRadioStatus.length() || svxlinkReflectorStatus.length() || svxlinkLogicCount > 0;
}


void resetSvxlinkState() {
  svxlinkCallsign = "";
  svxlinkNetworkName = "";
  svxlinkRadioStatus = "";
  svxlinkReflectorStatus = "";
  svxlinkModeText = "";
  svxlinkDefaultTg = "";
  svxlinkActiveTg = "";
  svxlinkMonitorTgs = "";
  svxlinkLastReboot = "";
  svxlinkSystemText = "";
  svxlinkLogicCount = 0;
  svxlinkModuleCount = 0;
}


void resetAprsState() {
  aprsState = AprsState();
  clearSvxlinkAprsCommentAlert();
}

unsigned long aprsMillisUntil(unsigned long now, unsigned long deadline) {
  if (!deadline) return 0;
  return ((long)(deadline - now) > 0) ? (deadline - now) : 0;
}

String aprsFormatWait(unsigned long ms) {
  unsigned long seconds = (ms + 999UL) / 1000UL;
  if (seconds < 120UL) return String(seconds) + "s";

  unsigned long minutes = (seconds + 59UL) / 60UL;
  if (minutes < 120UL) return String(minutes) + " min";

  unsigned long hours = (minutes + 59UL) / 60UL;
  return String(hours) + " h";
}

unsigned long aprsRetryDelayMs() {
  unsigned long delayMs = APRS_MIN_RETRY_MS;
  uint8_t failures = aprsState.consecutiveFailures;
  if (failures > 8) failures = 8;

  for (uint8_t i = 1; i < failures; ++i) {
    if (delayMs >= APRS_MAX_RETRY_MS / 2UL) return APRS_MAX_RETRY_MS;
    delayMs *= 2UL;
  }
  return delayMs > APRS_MAX_RETRY_MS ? APRS_MAX_RETRY_MS : delayMs;
}

void aprsScheduleRetry(const String& failCode, const String& baseError) {
  if (aprsState.consecutiveFailures < 250) aprsState.consecutiveFailures++;

  String code = trimSafe(failCode);
  unsigned long delayMs = code.equalsIgnoreCase("ratelimit") ? APRS_RATE_LIMIT_BACKOFF_MS : aprsRetryDelayMs();
  aprsState.nextAllowedAttemptMillis = millis() + delayMs;

  if (code.equalsIgnoreCase("ratelimit")) {
    aprsState.error = String("APRS rate limited; retry in ") + aprsFormatWait(delayMs);
  } else if (trimSafe(baseError).length()) {
    aprsState.error = trimSafe(baseError) + "; retry in " + aprsFormatWait(delayMs);
  } else {
    aprsState.error = String("APRS lookup failed; retry in ") + aprsFormatWait(delayMs);
  }
}


bool aprsRecordFromJsonEntry(JsonObject entry, AprsNearbyRecord& rec) {
  rec = AprsNearbyRecord();
  if (entry.isNull()) return false;

  String latText = trimSafe(String(entry["lat"] | ""));
  String lngText = trimSafe(String(entry["lng"] | ""));
  if (!latText.length() || !lngText.length()) return false;

  float lat = 0.0f;
  float lng = 0.0f;
  if (!aprsParseCoordinate(latText, lat) || !aprsParseCoordinate(lngText, lng) || !aprsLatLonValid(lat, lng)) return false;

  rec.valid = true;
  String recCall = String(entry["name"] | "");
  if (!trimSafe(recCall).length()) recCall = String(entry["srccall"] | "");
  rec.callsign = normalizeHamCallsign(recCall);
  rec.symbol = trimSafe(String(entry["symbol"] | ""));
  rec.lat = lat;
  rec.lng = lng;
  rec.speedValid = entry.containsKey("speed");
  rec.speedKmh = rec.speedValid ? entry["speed"].as<float>() : 0.0f;
  rec.courseValid = entry.containsKey("course");
  rec.courseDeg = rec.courseValid ? entry["course"].as<int>() : 0;
  rec.altitudeValid = entry.containsKey("altitude");
  rec.altitudeM = rec.altitudeValid ? entry["altitude"].as<float>() : 0.0f;
  rec.comment = trimSafe(String(entry["comment"] | ""));
  rec.status = trimSafe(String(entry["status"] | ""));
  rec.path = trimSafe(String(entry["path"] | ""));
  rec.lastSeenText = aprsFormatEpoch(firstNonEmpty(String(entry["lasttime"] | ""), String(entry["time"] | "")));
  return rec.callsign.length() > 0;
}

void aprsApplyPrimaryRecord(const AprsNearbyRecord& rec, JsonObject entry, const String& sourceCallsign) {
  aprsState.valid = true;
  aprsState.error = "";
  aprsState.failCode = "";
  aprsState.consecutiveFailures = 0;
  aprsState.nextAllowedAttemptMillis = 0;
  aprsState.sourceCallsign = sourceCallsign;
  aprsState.callsign = rec.callsign.length() ? rec.callsign : normalizeHamCallsign(sourceCallsign);
  aprsState.dstCallsign = normalizeHamCallsign(String(entry["dstcall"] | ""));
  aprsState.symbol = rec.symbol;
  aprsState.lat = rec.lat;
  aprsState.lng = rec.lng;
  aprsState.speedValid = rec.speedValid;
  aprsState.speedKmh = rec.speedKmh;
  aprsState.courseValid = rec.courseValid;
  aprsState.courseDeg = rec.courseDeg;
  aprsState.altitudeValid = rec.altitudeValid;
  aprsState.altitudeM = rec.altitudeM;
  aprsState.comment = rec.comment;
  aprsState.status = rec.status;
  aprsState.path = rec.path;
  aprsState.lastSeenText = rec.lastSeenText;
  aprsState.lastSuccessMillis = millis();
}

void aprsPopulateNearbyFromJsonEntries(JsonArray entries) {
#if MMDVM_CYD_BUTTON_NAV || MMDVM_CYD_DEEP_SLEEP
  const bool hadNearbySnapshot = aprsState.nearbyValid;
  String previousNearbyCallsigns[APRS_NEARBY_MAX];
  const uint8_t previousNearbyCount = hadNearbySnapshot ? aprsState.nearbyCount : 0;
  for (uint8_t i = 0; i < previousNearbyCount; ++i) {
    previousNearbyCallsigns[i] = aprsState.nearby[i].callsign;
  }
#endif
  aprsClearNearby();

  float centerLat = 0.0f;
  float centerLng = 0.0f;
  if (!aprsConfiguredAreaCenter(centerLat, centerLng)) {
    aprsState.nearbyError = "APRS area center not set";
    return;
  }

  for (JsonObject item : entries) {
    AprsNearbyRecord rec;
    if (!aprsRecordFromJsonEntry(item, rec)) continue;
    rec.distanceKm = aprsDistanceKm(centerLat, centerLng, rec.lat, rec.lng);
    if (rec.distanceKm <= (float)cfg.aprsRangeKm) aprsInsertNearbySorted(rec);
  }

  aprsState.nearbyValid = true;
#if MMDVM_CYD_BUTTON_NAV || MMDVM_CYD_DEEP_SLEEP
  if (hadNearbySnapshot) {
    for (uint8_t i = 0; i < aprsState.nearbyCount; ++i) {
      bool alreadyHeard = false;
      for (uint8_t j = 0; j < previousNearbyCount; ++j) {
        if (aprsState.nearby[i].callsign == previousNearbyCallsigns[j]) {
          alreadyHeard = true;
          break;
        }
      }
      if (!alreadyHeard) {
        startCydHeardStationBlink();
        break;
      }
    }
  }
#endif
  if (aprsState.nearbyCount == 0) {
    aprsState.nearbyError = "No APRS last-heard stations in range";
  }
}

#if DISPLAY_BACKEND_IS_DESKTOP
static bool desktopAprsRecordFromRawObject(const std::string& entry, AprsNearbyRecord& rec) {
  rec = AprsNearbyRecord();
  String latText, lngText, v;
  desktopDataJsonGetValue(entry, "lat", latText);
  desktopDataJsonGetValue(entry, "lng", lngText);
  latText = trimSafe(latText);
  lngText = trimSafe(lngText);
  if (!latText.length() || !lngText.length()) return false;

  float lat = 0.0f;
  float lng = 0.0f;
  if (!aprsParseCoordinate(latText, lat) || !aprsParseCoordinate(lngText, lng) || !aprsLatLonValid(lat, lng)) return false;

  rec.valid = true;
  rec.lat = lat;
  rec.lng = lng;
  rec.callsign = desktopDataJsonGetValue(entry, "name", v) ? normalizeHamCallsign(v) : String("");
  if (!rec.callsign.length() && desktopDataJsonGetValue(entry, "srccall", v)) rec.callsign = normalizeHamCallsign(v);
  rec.symbol = desktopDataJsonGetValue(entry, "symbol", v) ? trimSafe(v) : String("");
  rec.speedValid = desktopDataJsonGetValue(entry, "speed", v);
  rec.speedKmh = rec.speedValid ? trimSafe(v).toFloat() : 0.0f;
  rec.courseValid = desktopDataJsonGetValue(entry, "course", v);
  rec.courseDeg = rec.courseValid ? trimSafe(v).toInt() : 0;
  rec.altitudeValid = desktopDataJsonGetValue(entry, "altitude", v);
  rec.altitudeM = rec.altitudeValid ? trimSafe(v).toFloat() : 0.0f;
  rec.comment = desktopDataJsonGetValue(entry, "comment", v) ? trimSafe(v) : String("");
  rec.status = desktopDataJsonGetValue(entry, "status", v) ? trimSafe(v) : String("");
  rec.path = desktopDataJsonGetValue(entry, "path", v) ? trimSafe(v) : String("");
  String lastText;
  String timeText;
  desktopDataJsonGetValue(entry, "lasttime", lastText);
  desktopDataJsonGetValue(entry, "time", timeText);
  rec.lastSeenText = aprsFormatEpoch(firstNonEmpty(lastText, timeText));
  return rec.callsign.length() > 0;
}

static void desktopPopulateAprsNearbyFromEntries(const std::string& entries) {
  aprsClearNearby();

  float centerLat = 0.0f;
  float centerLng = 0.0f;
  if (!aprsConfiguredAreaCenter(centerLat, centerLng)) {
    aprsState.nearbyError = "APRS area center not set";
    return;
  }

  size_t pos = 0;
  std::string obj;
  while (desktopDataJsonNextObject(entries, pos, obj)) {
    AprsNearbyRecord rec;
    if (!desktopAprsRecordFromRawObject(obj, rec)) continue;
    rec.distanceKm = aprsDistanceKm(centerLat, centerLng, rec.lat, rec.lng);
    if (rec.distanceKm <= (float)cfg.aprsRangeKm) aprsInsertNearbySorted(rec);
  }

  aprsState.nearbyValid = true;
  if (aprsState.nearbyCount == 0) aprsState.nearbyError = "No APRS last-heard stations in range";
}

static bool desktopParseAprsLocationResponseRaw(const String& payload, const String& sourceCallsign) {
  std::string root = (std::string)payload;
  String result;
  desktopDataJsonGetValue(root, "result", result);
  result = trimSafe(result);
  desktopDataJsonGetValue(root, "code", aprsState.failCode);
  aprsState.failCode = trimSafe(aprsState.failCode);

  if (!result.equalsIgnoreCase("ok")) {
    String desc;
    if (!desktopDataJsonGetValue(root, "description", desc)) desc = "APRS lookup failed";
    aprsState.error = trimSafe(desc);
    if (aprsState.failCode.equalsIgnoreCase("ratelimit")) aprsState.error = "APRS rate limited";
    desktopTrace("[DESKTOP][APRS] API result not ok: %s / %s.\n", result.c_str(), aprsState.error.c_str());
    return false;
  }

  std::string entries;
  if (!desktopDataJsonGetArray(root, "entries", entries)) {
    aprsState.error = "No APRS entries array";
    desktopTrace("[DESKTOP][APRS] JSON parse failed: entries array missing.\n");
    return false;
  }

  std::string entry;
  size_t pos = 0;
  if (!desktopDataJsonNextObject(entries, pos, entry)) {
    aprsState.error = "No APRS location found";
    desktopTrace("[DESKTOP][APRS] entries array is empty.\n");
    return false;
  }

  String latText, lngText;
  desktopDataJsonGetValue(entry, "lat", latText);
  desktopDataJsonGetValue(entry, "lng", lngText);
  latText = trimSafe(latText);
  lngText = trimSafe(lngText);
  if (!latText.length() || !lngText.length()) {
    aprsState.error = "APRS entry has no coordinates";
    desktopTrace("[DESKTOP][APRS] JSON parse failed: coordinates missing.\n");
    return false;
  }

  String v;
  aprsState.valid = true;
  aprsState.error = "";
  aprsState.failCode = "";
  aprsState.consecutiveFailures = 0;
  aprsState.nextAllowedAttemptMillis = 0;
  aprsState.sourceCallsign = sourceCallsign;
  aprsState.callsign = desktopDataJsonGetValue(entry, "name", v) ? normalizeHamCallsign(v) : normalizeHamCallsign(sourceCallsign);
  aprsState.dstCallsign = desktopDataJsonGetValue(entry, "dstcall", v) ? normalizeHamCallsign(v) : String("");
  aprsState.symbol = desktopDataJsonGetValue(entry, "symbol", v) ? trimSafe(v) : String("");
  aprsState.lat = latText.toFloat();
  aprsState.lng = lngText.toFloat();
  aprsState.speedValid = desktopDataJsonGetValue(entry, "speed", v);
  aprsState.speedKmh = aprsState.speedValid ? trimSafe(v).toFloat() : 0.0f;
  aprsState.courseValid = desktopDataJsonGetValue(entry, "course", v);
  aprsState.courseDeg = aprsState.courseValid ? trimSafe(v).toInt() : 0;
  aprsState.altitudeValid = desktopDataJsonGetValue(entry, "altitude", v);
  aprsState.altitudeM = aprsState.altitudeValid ? trimSafe(v).toFloat() : 0.0f;
  aprsState.comment = desktopDataJsonGetValue(entry, "comment", v) ? trimSafe(v) : String("");
  aprsState.status = desktopDataJsonGetValue(entry, "status", v) ? trimSafe(v) : String("");
  aprsState.path = desktopDataJsonGetValue(entry, "path", v) ? trimSafe(v) : String("");
  String lastText;
  String timeText;
  desktopDataJsonGetValue(entry, "lasttime", lastText);
  desktopDataJsonGetValue(entry, "time", timeText);
  aprsState.lastSeenText = aprsFormatEpoch(firstNonEmpty(lastText, timeText));
  aprsState.lastSuccessMillis = millis();
  desktopPopulateAprsNearbyFromEntries(entries);
  updateSvxlinkAprsCommentAlertFromState();
  desktopTrace("[DESKTOP][APRS] parsed APRS for %s at %.5f %.5f.\n", aprsState.callsign.c_str(), aprsState.lat, aprsState.lng);
  return true;
}
#endif

bool parseAprsLocationResponse(const String& payload, const String& sourceCallsign) {
#if DISPLAY_BACKEND_IS_DESKTOP
  return desktopParseAprsLocationResponseRaw(payload, sourceCallsign);
#endif

  DynamicJsonDocument doc(12288);
  DeserializationError err = deserializeJson(doc, payload);
  if (err) {
    aprsState.error = String("APRS JSON: ") + err.c_str();
    return false;
  }

  JsonObject root = doc.as<JsonObject>();
  String result = trimSafe(String(root["result"] | ""));
  aprsState.failCode = trimSafe(String(root["code"] | ""));
  if (!result.equalsIgnoreCase("ok")) {
    aprsState.error = trimSafe(String(root["description"] | "APRS lookup failed"));
    if (aprsState.failCode.equalsIgnoreCase("ratelimit")) aprsState.error = "APRS rate limited";
    return false;
  }

  JsonArray entries = root["entries"].as<JsonArray>();
  if (entries.isNull() || entries.size() == 0) {
    aprsState.error = "No APRS location found";
    aprsClearNearby();
    return false;
  }

  String sourceNorm = normalizeHamCallsign(sourceCallsign);
  JsonObject selectedEntry;
  AprsNearbyRecord selectedRecord;
  bool selected = false;

  for (JsonObject item : entries) {
    AprsNearbyRecord rec;
    if (!aprsRecordFromJsonEntry(item, rec)) continue;
    if (!selected || (sourceNorm.length() && rec.callsign == sourceNorm)) {
      selectedEntry = item;
      selectedRecord = rec;
      selected = true;
      if (sourceNorm.length() && rec.callsign == sourceNorm) break;
    }
  }

  if (!selected) {
    aprsState.error = "APRS entry has no coordinates";
    aprsClearNearby();
    return false;
  }

  aprsApplyPrimaryRecord(selectedRecord, selectedEntry, sourceCallsign);
  aprsPopulateNearbyFromJsonEntries(entries);
  updateSvxlinkAprsCommentAlertFromState();
  return true;
}

bool fetchAprsData(bool force) {
  if (!aprsFeatureEnabled()) {
#if DISPLAY_BACKEND_IS_DESKTOP
    static bool desktopAprsConfigLogged = false;
    if (!desktopAprsConfigLogged) {
      desktopAprsConfigLogged = true;
      desktopTrace("[DESKTOP][APRS] disabled or missing API key. Set aprs_enabled=true and aprs_api_key in config.json.\n");
    }
#endif
    return false;
  }
  if (WiFi.status() != WL_CONNECTED) {
#if DISPLAY_BACKEND_IS_DESKTOP
    static bool desktopAprsWifiLogged = false;
    if (!desktopAprsWifiLogged) {
      desktopAprsWifiLogged = true;
      desktopTrace("[DESKTOP][APRS] WiFi/network status is not connected in desktop simulation.\n");
    }
#endif
    return false;
  }
  if (aprsState.fetchInProgress) return false;

  String call = aprsLookupCallsign();
  if (!call.length()) {
    aprsState.error = "Waiting for LIVE callsign";
    return false;
  }

  unsigned long now = millis();
  bool hasDataForCall = aprsState.valid && (aprsState.sourceCallsign == call || aprsState.callsign == call);

  unsigned long backoffWaitMs = aprsMillisUntil(now, aprsState.nextAllowedAttemptMillis);
  if (backoffWaitMs > 0) {
    aprsState.error = String("APRS backoff: ") + aprsFormatWait(backoffWaitMs);
    return hasDataForCall;
  }

  unsigned long refreshMs = (unsigned long)cfg.aprsRefreshMinutes * 60000UL;
  if (!force && hasDataForCall && aprsState.lastSuccessMillis && (now - aprsState.lastSuccessMillis) < refreshMs) return true;

  if (aprsState.lastAttemptMillis) {
    unsigned long gapMs = now - aprsState.lastAttemptMillis;
    if (gapMs < APRS_MIN_REQUEST_GAP_MS) {
      aprsState.error = String("APRS next request in ") + aprsFormatWait(APRS_MIN_REQUEST_GAP_MS - gapMs);
      return hasDataForCall;
    }
  }

  String batchCalls = aprsBuildBatchCallsigns();
  String url = aprsApiUrl(batchCalls);
  if (!url.length()) {
    aprsState.error = "APRS API key/callsign missing";
    return false;
  }

  aprsState.fetchInProgress = true;
  aprsState.lastAttemptMillis = now;
  aprsState.failCode = "";
  String payload;
  int code = 0;
  unsigned long startMs = millis();
  bool httpOk = httpGetString(url, payload, code, "application/json", "");
  aprsState.lastHttpCode = code;
  if (!httpOk) {
    aprsState.fetchInProgress = false;
    String err = code == -1 ? String("APRS HTTP begin failed") : (String("APRS HTTP: ") + String(code));
    aprsScheduleRetry("", err);
    noteApiFetchResult(false, code, millis() - startMs);
    setFooterText(aprsState.error, false);
    requestRedraw();
    return false;
  }

  bool ok = parseAprsLocationResponse(payload, call);
  aprsState.fetchInProgress = false;
  if (!ok) aprsScheduleRetry(aprsState.failCode, aprsState.error);
  noteApiFetchResult(ok, code, millis() - startMs);
  setFooterText(ok ? (String("APRS updated for ") + aprsState.callsign) : aprsState.error, ok);
  requestRedraw();
  return ok;
}


void clearAdsbData() {
  adsbState = AdsbState();
}

String adsbNormalizePath(const String& rawPath) {
  String path = trimSafe(rawPath);
  if (!path.length()) path = String(ADSB_AIRCRAFT_PATH_DEFAULT);
  if (!path.startsWith("/")) path = "/" + path;
  return path;
}

String adsbAircraftUrl() {
  String host = trimSafe(cfg.adsbHost);
  if (!host.length()) return "";
  String lower = host;
  lower.toLowerCase();
  while (host.endsWith("/") && host.length() > 1) host.remove(host.length() - 1);
  if (lower.startsWith("http://") || lower.startsWith("https://")) {
    int schemeEnd = lower.indexOf("://");
    int firstPathSlash = schemeEnd >= 0 ? lower.indexOf('/', schemeEnd + 3) : -1;
    if (firstPathSlash >= 0 && lower.endsWith(".json")) return host;
  } else {
    host = "http://" + host;
  }
  return host + adsbNormalizePath(cfg.adsbPath);
}

bool adsbConfiguredAreaCenter(float& lat, float& lon) {
  float cLat = 0.0f;
  float cLon = 0.0f;
  if (aprsParseCoordinate(cfg.adsbCenterLat, cLat) && aprsParseCoordinate(cfg.adsbCenterLon, cLon) && aprsLatLonValid(cLat, cLon)) {
    lat = cLat;
    lon = cLon;
    return true;
  }
  if (aprsParseCoordinate(cfg.weatherLat, cLat) && aprsParseCoordinate(cfg.weatherLon, cLon) && aprsLatLonValid(cLat, cLon)) {
    lat = cLat;
    lon = cLon;
    return true;
  }
  if (aprsParseCoordinate(cfg.aprsCenterLat, cLat) && aprsParseCoordinate(cfg.aprsCenterLon, cLon) && aprsLatLonValid(cLat, cLon)) {
    lat = cLat;
    lon = cLon;
    return true;
  }
  return false;
}

String adsbAreaCenterLabel() {
  float cLat = 0.0f;
  float cLon = 0.0f;
  if (aprsParseCoordinate(cfg.adsbCenterLat, cLat) && aprsParseCoordinate(cfg.adsbCenterLon, cLon) && aprsLatLonValid(cLat, cLon)) return "configured";
  if (aprsParseCoordinate(cfg.weatherLat, cLat) && aprsParseCoordinate(cfg.weatherLon, cLon) && aprsLatLonValid(cLat, cLon)) return "weather";
  if (aprsParseCoordinate(cfg.aprsCenterLat, cLat) && aprsParseCoordinate(cfg.aprsCenterLon, cLon) && aprsLatLonValid(cLat, cLon)) return "APRS";
  return "missing";
}

String adsbRecordName(const AdsbAircraftRecord& rec) {
  String f = trimSafe(rec.flight);
  if (f.length()) return f;
  f = trimSafe(rec.hex);
  return f.length() ? f : String("------");
}

String adsbCleanFlightToken(String value) {
  value = trimSafe(value);
  value.toUpperCase();
  String out = "";
  for (uint16_t i = 0; i < value.length(); ++i) {
    char c = value.charAt(i);
    if ((c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9')) {
      out += c;
      continue;
    }
    if (out.length()) break;
  }
  return out;
}

bool adsbTokenHasDigitAt(const String& token, uint8_t index) {
  if (token.length() <= index) return false;
  char c = token.charAt(index);
  return c >= '0' && c <= '9';
}

String adsbNormalizeAirlineCode(String value) {
  value = adsbCleanFlightToken(value);
  if (value == "N" || value == "NA" || value == "NULL") return "";
  return value;
}

bool adsbCsvFieldAt(const String& line, uint8_t wantedIndex, String& out) {
  out = "";
  bool quoted = false;
  uint8_t field = 0;
  for (uint16_t i = 0; i < line.length(); ++i) {
    char c = line.charAt(i);
    if (c == '\r' || c == '\n') continue;
    if (quoted) {
      if (c == '"') {
        if ((uint32_t)(i + 1) < line.length() && line.charAt(i + 1) == '"') {
          if (field == wantedIndex) out += c;
          ++i;
        } else {
          quoted = false;
        }
      } else if (field == wantedIndex) {
        out += c;
      }
      continue;
    }

    if (c == '"') {
      quoted = true;
      continue;
    }
    if (c == ',') {
      if (field == wantedIndex) return true;
      ++field;
      continue;
    }
    if (field == wantedIndex) out += c;
  }
  return field == wantedIndex;
}

bool adsbAirlinesDatLookupCached(const String& icao, String& iata) {
  for (uint8_t i = 0; i < ADSB_AIRLINE_LOOKUP_CACHE_SIZE; ++i) {
    if (adsbAirlineLookupCache[i].valid && adsbAirlineLookupCache[i].icao == icao) {
      iata = adsbAirlineLookupCache[i].iata;
      return true;
    }
  }
  return false;
}

void adsbAirlinesDatRememberLookup(const String& icao, const String& iata) {
  if (!icao.length()) return;
  for (uint8_t i = 0; i < ADSB_AIRLINE_LOOKUP_CACHE_SIZE; ++i) {
    if (adsbAirlineLookupCache[i].valid && adsbAirlineLookupCache[i].icao == icao) {
      adsbAirlineLookupCache[i].iata = iata;
      return;
    }
  }
  AdsbAirlineLookupCacheEntry& entry = adsbAirlineLookupCache[adsbAirlineLookupCacheNext++ % ADSB_AIRLINE_LOOKUP_CACHE_SIZE];
  entry.valid = true;
  entry.icao = icao;
  entry.iata = iata;
}

String adsbIataFromAirlinesDat(const String& rawIcao) {
  String icao = adsbNormalizeAirlineCode(rawIcao);
  if (icao.length() != 3) return "";

  String cached = "";
  if (adsbAirlinesDatLookupCached(icao, cached)) return cached;

  if (!storageExists(ADSB_AIRLINES_DAT_PATH)) {
    adsbAirlinesDatRememberLookup(icao, "");
    return "";
  }

  File f = storageOpen(ADSB_AIRLINES_DAT_PATH, FILE_READ);
  if (!f) {
    adsbAirlinesDatRememberLookup(icao, "");
    return "";
  }

  String line, iataField, icaoField;
  while (f.available()) {
    line = f.readStringUntil('\n');
    if (!line.length()) continue;
    iataField = "";
    icaoField = "";
    if (!adsbCsvFieldAt(line, 3, iataField)) continue;
    if (!adsbCsvFieldAt(line, 4, icaoField)) continue;

    String rowIcao = adsbNormalizeAirlineCode(icaoField);
    if (rowIcao != icao) continue;

    String rowIata = adsbNormalizeAirlineCode(iataField);
    if (rowIata.length() >= 2 && rowIata.length() <= 4) {
      adsbAirlinesDatRememberLookup(icao, rowIata);
      f.close();
      return rowIata;
    }
    break;
  }

  f.close();
  adsbAirlinesDatRememberLookup(icao, "");
  return "";
}

String adsbIataFromIcaoPrefix(const String& icao) {
  static const char map[] =
    "AALAAACAACAFRAFAICAIAUAOSAVAAVAZAAZBAWBABELSNBERABBEEBEBTIBTCCACACFGDECESMUCHHHUCLHLHCPACXCSAOKDALDL"
    "DLHLHEINEIEJUU2EZYU2EWGEWEZSDSFINAYGFAGFIBEIBIBSI2ICEFIIRAIRITYAZJALJLJBUB6KALKEKLMKLLOTLOMEAMENAXDY"
    "NLYD8NWANWOALOAPALPRPGTPCQFAQFQTRQRRAMATRYRFRSASSKSIASQSWRLXTAPTPTHYTKTUIX3UAEEKUALUAUPS5XVIRVSVLGVY"
    "VOEV7WZZW6";

  if (icao.length() == 3) {
    const char* key = icao.c_str();
    for (size_t i = 0; i + 5 <= sizeof(map) - 1; i += 5) {
      if (memcmp(key, map + i, 3) == 0) {
        char iata[3] = { map[i + 3], map[i + 4], 0 };
        return String(iata);
      }
    }
  }
  return adsbIataFromAirlinesDat(icao);
}

String adsbExistingLogoPathForCode(String code, bool preferLarge) {
  code = adsbCleanFlightToken(code);
  if (code.length() < 2 || code.length() > 4) return "";

  String path;
  if (preferLarge) {
    path = String(ADSB_LOGO_DIR) + "/" + code + "_64.png";
    if (storageExists(path.c_str())) return path;
  }

  path = String(ADSB_LOGO_DIR) + "/" + code + ".png";
  if (storageExists(path.c_str())) return path;

  if (!preferLarge) {
    path = String(ADSB_LOGO_DIR) + "/" + code + "_64.png";
    if (storageExists(path.c_str())) return path;
  }

  return "";
}

String adsbAirlineLogoPath(const AdsbAircraftRecord& rec, bool preferLarge) {
  String token = adsbCleanFlightToken(rec.flight);
  if (token.length() < 2) return "";

  if (token.length() >= 3 && !adsbTokenHasDigitAt(token, 2)) {
    String icao = token.substring(0, 3);
    String mapped = adsbIataFromIcaoPrefix(icao);
    if (mapped.length()) {
      String mappedPath = adsbExistingLogoPathForCode(mapped, preferLarge);
      if (mappedPath.length()) return mappedPath;
      String customIcaoPath = adsbExistingLogoPathForCode(icao, preferLarge);
      if (customIcaoPath.length()) return customIcaoPath;
      return "";
    }

    String customIcaoPath = adsbExistingLogoPathForCode(icao, preferLarge);
    if (customIcaoPath.length()) return customIcaoPath;
    return "";
  }

  return adsbExistingLogoPathForCode(token.substring(0, 2), preferLarge);
}

int responsiveAdsbLogoSize() {
  int size = min(UW(32), UH(32));
  size = constrain(size, 24, 64);
  return size;
}

bool drawAdsbAirlineLogo(const AdsbAircraftRecord& rec, int x, int y, int w, int h, uint16_t bg565) {
  if (w <= 0 || h <= 0) return false;

  const bool preferLarge = min(w, h) >= 48;
  String logoPath = adsbAirlineLogoPath(rec, preferLarge);
  if (!logoPath.length()) return false;

  int16_t pngW = 0;
  int16_t pngH = 0;
  if (!flagPngDimensionsFromSD(logoPath.c_str(), pngW, pngH) || pngW <= 0 || pngH <= 0) return false;
  if (pngW > w || pngH > h) return false;

  int drawX = x + (w - pngW) / 2;
  int drawY = y + (h - pngH) / 2;
  return drawPngFromSD(logoPath.c_str(), drawX, drawY, pngW, pngH, bg565);
}

void adsbInsertAircraftSorted(const AdsbAircraftRecord& rec) {
  if (!rec.valid) return;
  uint8_t pos = adsbState.aircraftCount;
  if (adsbState.aircraftCount < ADSB_AIRCRAFT_MAX) {
    adsbState.aircraftCount++;
  } else if (rec.distanceKm >= adsbState.aircraft[ADSB_AIRCRAFT_MAX - 1].distanceKm) {
    return;
  } else {
    pos = ADSB_AIRCRAFT_MAX - 1;
  }

  while (pos > 0 && rec.distanceKm < adsbState.aircraft[pos - 1].distanceKm) {
    adsbState.aircraft[pos] = adsbState.aircraft[pos - 1];
    pos--;
  }
  adsbState.aircraft[pos] = rec;
}

bool adsbParseAltitudeVariant(JsonVariantConst v, int& outFt) {
  if (v.isNull()) return false;
  if (v.is<int>() || v.is<long>()) {
    outFt = v.as<int>();
    return true;
  }
  String t = trimSafe(v.as<String>());
  if (!t.length()) return false;
  t.toLowerCase();
  if (t == "ground") {
    outFt = 0;
    return true;
  }
  outFt = t.toInt();
  return true;
}

bool adsbRecordFromJsonObject(JsonObjectConst item, AdsbAircraftRecord& rec, float centerLat, float centerLon) {
  rec = AdsbAircraftRecord();
  if (item.isNull()) return false;
  if (item["lat"].isNull() || item["lon"].isNull()) return false;

  rec.lat = item["lat"].as<float>();
  rec.lon = item["lon"].as<float>();
  if (!aprsLatLonValid(rec.lat, rec.lon)) return false;

  rec.hex = trimSafe(String(item["hex"] | ""));
  rec.flight = trimSafe(String(item["flight"] | ""));
  rec.squawk = trimSafe(String(item["squawk"] | ""));
  int altFt = 0;
  if (adsbParseAltitudeVariant(item["alt_baro"], altFt) || adsbParseAltitudeVariant(item["altitude"], altFt) || adsbParseAltitudeVariant(item["alt_geom"], altFt)) {
    rec.altitudeValid = true;
    rec.altitudeFt = altFt;
  }
  if (!item["gs"].isNull()) {
    rec.speedValid = true;
    rec.speedKt = item["gs"].as<float>();
  } else if (!item["speed"].isNull()) {
    rec.speedValid = true;
    rec.speedKt = item["speed"].as<float>();
  }
  if (!item["track"].isNull()) {
    rec.trackValid = true;
    rec.trackDeg = item["track"].as<int>();
  }
  if (!item["seen_pos"].isNull()) rec.seenSec = item["seen_pos"].as<float>();
  else if (!item["seen"].isNull()) rec.seenSec = item["seen"].as<float>();
  rec.distanceKm = aprsDistanceKm(centerLat, centerLon, rec.lat, rec.lon);
  rec.valid = true;
  return true;
}

#if DISPLAY_BACKEND_IS_DESKTOP
static bool desktopAdsbRecordFromRawObject(const std::string& obj, AdsbAircraftRecord& rec, float centerLat, float centerLon) {
  rec = AdsbAircraftRecord();
  String latText, lonText;
  if (!desktopDataJsonGetValue(obj, "lat", latText) || !desktopDataJsonGetValue(obj, "lon", lonText)) return false;
  rec.lat = trimSafe(latText).toFloat();
  rec.lon = trimSafe(lonText).toFloat();
  if (!aprsLatLonValid(rec.lat, rec.lon)) return false;

  String v;
  if (desktopDataJsonGetValue(obj, "hex", v)) rec.hex = trimSafe(v);
  if (desktopDataJsonGetValue(obj, "flight", v)) rec.flight = trimSafe(v);
  if (desktopDataJsonGetValue(obj, "squawk", v)) rec.squawk = trimSafe(v);
  if (desktopDataJsonGetValue(obj, "alt_baro", v) || desktopDataJsonGetValue(obj, "altitude", v) || desktopDataJsonGetValue(obj, "alt_geom", v)) {
    String alt = trimSafe(v);
    alt.toLowerCase();
    rec.altitudeValid = true;
    rec.altitudeFt = (alt == "ground") ? 0 : alt.toInt();
  }
  if (desktopDataJsonGetValue(obj, "gs", v) || desktopDataJsonGetValue(obj, "speed", v)) {
    rec.speedValid = true;
    rec.speedKt = trimSafe(v).toFloat();
  }
  if (desktopDataJsonGetValue(obj, "track", v)) {
    rec.trackValid = true;
    rec.trackDeg = trimSafe(v).toInt();
  }
  if (desktopDataJsonGetValue(obj, "seen_pos", v) || desktopDataJsonGetValue(obj, "seen", v)) rec.seenSec = trimSafe(v).toFloat();
  rec.distanceKm = aprsDistanceKm(centerLat, centerLon, rec.lat, rec.lon);
  rec.valid = true;
  return true;
}

static bool desktopParseAdsbAircraftResponseRaw(const String& payload) {
  std::string root = (std::string)payload;
  std::string arr;
  if (!desktopDataJsonGetArray(root, "aircraft", arr)) {
    adsbState.error = "ADSB JSON: aircraft missing";
    return false;
  }
  String messages;
  if (desktopDataJsonGetValue(root, "messages", messages)) adsbState.messages = (uint32_t)trimSafe(messages).toInt();

  float centerLat = 0.0f;
  float centerLon = 0.0f;
  if (!adsbConfiguredAreaCenter(centerLat, centerLon)) {
    adsbState.error = "ADSB center not set";
    return false;
  }

  for (uint8_t i = 0; i < ADSB_AIRCRAFT_MAX; ++i) adsbState.aircraft[i] = AdsbAircraftRecord();
  adsbState.aircraftCount = 0;
  adsbState.totalAircraft = 0;
  adsbState.positionAircraft = 0;

  size_t pos = 0;
  std::string obj;
  while (desktopDataJsonNextObject(arr, pos, obj)) {
    adsbState.totalAircraft++;
    AdsbAircraftRecord rec;
    if (!desktopAdsbRecordFromRawObject(obj, rec, centerLat, centerLon)) continue;
    adsbState.positionAircraft++;
    if (rec.distanceKm <= (float)cfg.adsbRangeKm) adsbInsertAircraftSorted(rec);
  }

  adsbState.valid = true;
  adsbState.error = adsbState.aircraftCount ? String("") : String("No ADSB aircraft in range");
  adsbState.lastSuccessMillis = millis();
  return true;
}
#endif

bool parseAdsbAircraftResponse(const String& payload) {
#if DISPLAY_BACKEND_IS_DESKTOP
  return desktopParseAdsbAircraftResponseRaw(payload);
#endif

  DynamicJsonDocument filter(1536);
  filter["messages"] = true;
  filter["aircraft"][0]["hex"] = true;
  filter["aircraft"][0]["flight"] = true;
  filter["aircraft"][0]["squawk"] = true;
  filter["aircraft"][0]["lat"] = true;
  filter["aircraft"][0]["lon"] = true;
  filter["aircraft"][0]["alt_baro"] = true;
  filter["aircraft"][0]["alt_geom"] = true;
  filter["aircraft"][0]["altitude"] = true;
  filter["aircraft"][0]["gs"] = true;
  filter["aircraft"][0]["speed"] = true;
  filter["aircraft"][0]["track"] = true;
  filter["aircraft"][0]["seen_pos"] = true;
  filter["aircraft"][0]["seen"] = true;

  DynamicJsonDocument doc(MMDVM_ESP32_DRAM_SAVER ? 16384 : 32768);
  DeserializationError err = deserializeJson(doc, payload, DeserializationOption::Filter(filter));
  if (err) {
    adsbState.error = String("ADSB JSON: ") + err.c_str();
    return false;
  }

  JsonArray aircraft = doc["aircraft"].as<JsonArray>();
  if (aircraft.isNull()) {
    adsbState.error = "ADSB JSON: aircraft missing";
    return false;
  }

  float centerLat = 0.0f;
  float centerLon = 0.0f;
  if (!adsbConfiguredAreaCenter(centerLat, centerLon)) {
    adsbState.error = "ADSB center not set";
    return false;
  }

  for (uint8_t i = 0; i < ADSB_AIRCRAFT_MAX; ++i) adsbState.aircraft[i] = AdsbAircraftRecord();
  adsbState.aircraftCount = 0;
  adsbState.totalAircraft = aircraft.size();
  adsbState.positionAircraft = 0;
  adsbState.messages = doc["messages"] | 0;

  for (JsonObjectConst item : aircraft) {
    AdsbAircraftRecord rec;
    if (!adsbRecordFromJsonObject(item, rec, centerLat, centerLon)) continue;
    adsbState.positionAircraft++;
    if (rec.distanceKm <= (float)cfg.adsbRangeKm) adsbInsertAircraftSorted(rec);
  }

  adsbState.valid = true;
  adsbState.error = adsbState.aircraftCount ? String("") : String("No ADSB aircraft in range");
  adsbState.lastSuccessMillis = millis();
  return true;
}

bool fetchAdsbData(bool force) {
  if (!adsbFeatureEnabled()) return false;
  if (WiFi.status() != WL_CONNECTED) return false;
  if (adsbState.fetchInProgress) return false;

  unsigned long now = millis();
  unsigned long refreshMs = max((unsigned long)ADSB_REFRESH_SECONDS_MIN * 1000UL, (unsigned long)cfg.adsbRefreshSeconds * 1000UL);
  if (!force && adsbState.lastAttemptMillis && (now - adsbState.lastAttemptMillis) < refreshMs) return adsbState.valid;

  String url = adsbAircraftUrl();
  if (!url.length()) return false;

  adsbState.fetchInProgress = true;
  adsbState.lastAttemptMillis = now;
  adsbState.error = "";
  String payload;
  int code = 0;
  unsigned long startMs = millis();
  bool httpOk = httpGetString(url, payload, code, "application/json");
  adsbState.lastHttpCode = code;
  if (!httpOk) {
    adsbState.fetchInProgress = false;
    adsbState.error = code == -98 ? String("Network busy") : (String("ADSB HTTP ") + String(code));
    noteApiFetchResult(false, code, millis() - startMs);
    setFooterText(adsbState.error, false);
    requestRedraw();
    return false;
  }

  bool ok = parseAdsbAircraftResponse(payload);
  adsbState.fetchInProgress = false;
  noteApiFetchResult(ok, code, millis() - startMs);
  if (ok) setFooterText(String("ADSB: ") + String(adsbState.aircraftCount) + " aircraft in range", true);
  else setFooterText(adsbState.error.length() ? adsbState.error : String("ADSB parse failed"), false);
  requestRedraw();
  return ok;
}

bool alertToastVisible() {
  if (!alertToastState.visible) return false;
  if (alertToastState.visibleUntilMillis && (long)(millis() - alertToastState.visibleUntilMillis) >= 0) return false;
  return true;
}

void clearAlertToast() {
  alertToastState.visible = false;
  alertToastState.valid = false;
  alertToastState.visibleUntilMillis = 0;
  alertPopupScrollLines = 0;
  alertPopupMaxScrollLines = 0;
  alertPopupPageStepLines = 1;
}

String combineAlertDetailParts(const String& primary, const String& secondary) {
  String a = trimSafe(primary);
  String b = trimSafe(secondary);
  if (!a.length()) return b;
  if (!b.length() || b == a) return a;
  return a + "\nInstruction: " + b;
}

String configuredNinaDashboardBaseUrl() {
  String base = trimSafe(cfg.ninaDashboardBaseUrl);
  if (!base.length()) base = String(NINA_DASHBOARD_BASE_URL_DEFAULT);
  return base;
}

String configuredNoaaAlertsBaseUrl() {
  String base = trimSafe(cfg.noaaAlertsBaseUrl);
  if (!base.length()) base = String(NOAA_ALERTS_BASE_URL_DEFAULT);
  return base;
}

String configuredMeteoAlarmAtomBaseUrl() {
  String base = trimSafe(cfg.meteoalarmAtomBaseUrl);
  if (!base.length()) base = String(METEOALARM_ATOM_BASE_URL_DEFAULT);
  return base;
}

String ninaDashboardAlertUrl() {
  String base = configuredNinaDashboardBaseUrl();
  if (!base.endsWith("/") && base.indexOf('?') < 0) base += "/";
  return base + urlEncodeComponent(trimSafe(cfg.katwarnLocationId)) + ".json";
}

String configuredNinaApiRootUrl() {
  String base = configuredNinaDashboardBaseUrl();
  int queryPos = base.indexOf('?');
  if (queryPos >= 0) base = base.substring(0, queryPos);
  int dashboardPos = base.indexOf("/dashboard/");
  if (dashboardPos >= 0) base = base.substring(0, dashboardPos + 1);
  else {
    int schemePos = base.indexOf("://");
    int pathPos = schemePos >= 0 ? base.indexOf('/', schemePos + 3) : base.indexOf('/');
    if (pathPos >= 0) base = base.substring(0, pathPos + 1);
    else if (!base.endsWith("/")) base += "/";
  }
  return base;
}

String ninaKatwarnMapDataUrl() {
  return configuredNinaApiRootUrl() + "katwarn/mapData.json";
}

String ninaWarningGeoJsonUrl(const String& identifier) {
  return configuredNinaApiRootUrl() + "warnings/" + urlEncodeComponent(identifier) + ".geojson";
}

String noaaAlertsUrl() {
  return configuredNoaaAlertsBaseUrl() + urlEncodeComponent(trimSafe(cfg.noaaZone));
}

String configuredMeteoAlarmEdrBaseUrl() {
  String base = trimSafe(cfg.meteoalarmEdrBaseUrl);
  if (!base.length()) base = String(METEOALARM_EDR_LOCATIONS_BASE_URL_DEFAULT);
  return base;
}

String meteoalarmCountrySlugToCode(const String& value) {
  String v = trimSafe(value);
  v.toLowerCase();
  if (v == "germany" || v == "deutschland") return "DE";
  if (v == "austria" || v == "oesterreich") return "AT";
  if (v == "switzerland" || v == "schweiz" || v == "suisse") return "CH";
  if (v == "france" || v == "frankreich") return "FR";
  if (v == "netherlands" || v == "nederland") return "NL";
  if (v == "belgium" || v == "belgien") return "BE";
  if (v == "luxembourg" || v == "luxemburg") return "LU";
  if (v == "czechia" || v == "czech-republic") return "CZ";
  if (v == "poland" || v == "polen") return "PL";
  if (v == "italy" || v == "italien") return "IT";
  if (v == "spain" || v == "spanien") return "ES";
  if (v == "portugal") return "PT";
  if (v == "denmark" || v == "daenemark") return "DK";
  if (v == "sweden" || v == "schweden") return "SE";
  if (v == "norway" || v == "norwegen") return "NO";
  if (v == "finland" || v == "finnland") return "FI";
  if (v == "ireland" || v == "irland") return "IE";
  if (v == "united-kingdom" || v == "uk" || v == "great-britain") return "UK";
  String up = trimSafe(value);
  up.toUpperCase();
  if (up.length() == 2) return up;
  return "DE";
}

String meteoalarmCountryCodeForRequest() {
  String code = trimSafe(cfg.meteoalarmCountryCode);
  if (!code.length()) code = meteoalarmCountrySlugToCode(cfg.meteoalarmFeed);
  code.toUpperCase();
  if (!code.length()) code = "DE";
  return code;
}

String appendRawQueryToUrl(String url, String query) {
  query = trimSafe(query);
  while (query.startsWith("?") || query.startsWith("&")) query = trimSafe(query.substring(1));
  if (!query.length()) return url;
  url += (url.indexOf('?') >= 0) ? "&" : "?";
  url += query;
  return url;
}

String appendEncodedQueryParam(String url, const String& key, const String& value) {
  if (!trimSafe(key).length()) return url;
  url += (url.indexOf('?') >= 0) ? "&" : "?";
  url += urlEncodeComponent(key);
  url += "=";
  url += urlEncodeComponent(value);
  return url;
}

String meteoalarmEdrLocationUrl() {
  String token = trimSafe(cfg.meteoalarmApiToken);
  if (!token.length()) return "";
  String base = configuredMeteoAlarmEdrBaseUrl();
  if (!base.endsWith("/")) base += "/";
  String url = base + urlEncodeComponent(meteoalarmCountryCodeForRequest());
  url = appendRawQueryToUrl(url, cfg.meteoalarmEdrQuery);
  url = appendEncodedQueryParam(url, "token", token);
  return url;
}

bool alertConfiguredCoordinates(float& lat, float& lon, String* source) {
  struct CoordinateCandidate {
    const String* latText;
    const String* lonText;
    const char* label;
  };
  const CoordinateCandidate candidates[] = {
    { &svxlinkLat, &svxlinkLon, "SVXLink last known GPS" },
    { &cfg.weatherLat, &cfg.weatherLon, "Weather configuration" },
    { &cfg.aprsCenterLat, &cfg.aprsCenterLon, "APRS center" },
    { &cfg.adsbCenterLat, &cfg.adsbCenterLon, "ADS-B center" }
  };

  for (const CoordinateCandidate& candidate : candidates) {
    float candidateLat = 0.0f;
    float candidateLon = 0.0f;
    if (!aprsParseCoordinate(trimSafe(*candidate.latText), candidateLat)) continue;
    if (!aprsParseCoordinate(trimSafe(*candidate.lonText), candidateLon)) continue;
    if (!aprsLatLonValid(candidateLat, candidateLon)) continue;
    lat = candidateLat;
    lon = candidateLon;
    if (source) *source = candidate.label;
    return true;
  }
  if (source) *source = "";
  return false;
}

bool meteoalarmConfiguredCoordinates(float& lat, float& lon) {
  return alertConfiguredCoordinates(lat, lon, nullptr);
}

bool meteoalarmPointInsideBbox(float lat, float lon, float minLon, float minLat, float maxLon, float maxLat) {
  if (minLon > maxLon) { float t = minLon; minLon = maxLon; maxLon = t; }
  if (minLat > maxLat) { float t = minLat; minLat = maxLat; maxLat = t; }
  return lat >= minLat && lat <= maxLat && lon >= minLon && lon <= maxLon;
}

String joinAlertField(String base, const String& label, const String& value) {
  String v = trimSafe(value);
  if (!v.length() || v == "null") return base;
  if (base.length()) base += "\n";
  base += label;
  base += ": ";
  base += v;
  return base;
}

void showAlertToast(const String& source, const String& id, const String& title, const String& detail, const String& severity) {
  String safeId = trimSafe(id);
  String safeTitle = readableAsciiText(title);
  String safeDetail = readableAsciiText(detail);
  if (!safeTitle.length()) safeTitle = "Civil alert";
  if (!safeId.length()) safeId = safeTitle + "|" + source;

  alertToastState.valid = true;
  alertToastState.source = trimSafe(source);
  alertToastState.id = safeId;
  alertToastState.title = safeTitle;
  alertToastState.detail = safeDetail;
  alertToastState.severity = readableAsciiText(severity);

  if (alertToastState.lastShownId != safeId) {
    alertToastState.visible = true;
    alertToastState.visibleUntilMillis = 0;
    alertPopupScrollLines = 0;
    alertPopupMaxScrollLines = 0;
    alertPopupPageStepLines = 1;
    alertToastState.lastShownId = safeId;
    requestRedraw();
  }
}

#if DISPLAY_BACKEND_IS_DESKTOP
static bool desktopParseNinaAlertRaw(const String& payload) {
  std::string root = (std::string)payload;
  size_t pos = 0;
  std::string obj;
  if (!desktopDataJsonNextObject(root, pos, obj)) return false;
  String id, title, severity;
  desktopDataJsonGetValue(obj, "id", id);
  if (!desktopDataJsonGetValue(obj, "headline", title)) desktopDataJsonGetValue(obj, "event", title);
  desktopDataJsonGetValue(obj, "severity", severity);

  String detail = "";
  String value;
  if (desktopDataJsonGetValue(obj, "areaDesc", value) || desktopDataJsonGetValue(obj, "area", value)) detail = joinAlertField(detail, "Area", value);
  if (desktopDataJsonGetValue(obj, "event", value)) detail = joinAlertField(detail, "Event", value);
  if (desktopDataJsonGetValue(obj, "description", value)) detail = joinAlertField(detail, "Description", value);
  if (desktopDataJsonGetValue(obj, "instruction", value)) detail = joinAlertField(detail, "Instruction", value);
  if (desktopDataJsonGetValue(obj, "urgency", value)) detail = joinAlertField(detail, "Urgency", value);
  if (desktopDataJsonGetValue(obj, "certainty", value)) detail = joinAlertField(detail, "Certainty", value);
  if (desktopDataJsonGetValue(obj, "effective", value) || desktopDataJsonGetValue(obj, "onset", value)) detail = joinAlertField(detail, "Effective", value);
  if (desktopDataJsonGetValue(obj, "expires", value)) detail = joinAlertField(detail, "Expires", value);
  showAlertToast("KATWARN/NINA", id, title, detail, severity);
  return true;
}

static bool desktopParseNoaaAlertRaw(const String& payload) {
  std::string features;
  if (!desktopDataJsonGetArray((std::string)payload, "features", features)) return false;
  size_t pos = 0;
  std::string obj;
  if (!desktopDataJsonNextObject(features, pos, obj)) return false;
  String id, title, severity;
  desktopDataJsonGetValue(obj, "id", id);
  if (!desktopDataJsonGetValue(obj, "headline", title)) desktopDataJsonGetValue(obj, "event", title);
  desktopDataJsonGetValue(obj, "severity", severity);

  String detail = "";
  String value;
  if (desktopDataJsonGetValue(obj, "areaDesc", value)) detail = joinAlertField(detail, "Area", value);
  if (desktopDataJsonGetValue(obj, "event", value)) detail = joinAlertField(detail, "Event", value);
  if (desktopDataJsonGetValue(obj, "description", value)) detail = joinAlertField(detail, "Description", value);
  if (desktopDataJsonGetValue(obj, "instruction", value)) detail = joinAlertField(detail, "Instruction", value);
  if (desktopDataJsonGetValue(obj, "urgency", value)) detail = joinAlertField(detail, "Urgency", value);
  if (desktopDataJsonGetValue(obj, "certainty", value)) detail = joinAlertField(detail, "Certainty", value);
  if (desktopDataJsonGetValue(obj, "effective", value) || desktopDataJsonGetValue(obj, "onset", value)) detail = joinAlertField(detail, "Effective", value);
  if (desktopDataJsonGetValue(obj, "expires", value)) detail = joinAlertField(detail, "Expires", value);
  if (desktopDataJsonGetValue(obj, "senderName", value)) detail = joinAlertField(detail, "Sender", value);
  showAlertToast("NOAA", id, title, detail, severity);
  return true;
}

static bool desktopParseFloatToken(const std::string& s, size_t& pos, float& out) {
  while (pos < s.size()) {
    char c = s[pos];
    if ((c >= '0' && c <= '9') || c == '-' || c == '+') break;
    pos++;
  }
  if (pos >= s.size()) return false;
  char* endPtr = nullptr;
  out = strtof(s.c_str() + pos, &endPtr);
  if (!endPtr || endPtr == s.c_str() + pos) return false;
  pos = (size_t)(endPtr - s.c_str());
  return true;
}

static bool desktopMeteoAlarmBboxContainsConfiguredPoint(const std::string& feature) {
  if (!cfg.meteoalarmFilterByCoordinates) return true;
  float lat = 0.0f;
  float lon = 0.0f;
  if (!meteoalarmConfiguredCoordinates(lat, lon)) {
    alertToastState.error = "MeteoAlarm coordinates missing";
    return false;
  }

  std::string bbox;
  if (!desktopDataJsonGetArray(feature, "bbox", bbox)) return false;
  size_t pos = 0;
  float minLon = 0.0f, minLat = 0.0f, maxLon = 0.0f, maxLat = 0.0f;
  if (!desktopParseFloatToken(bbox, pos, minLon)) return false;
  if (!desktopParseFloatToken(bbox, pos, minLat)) return false;
  if (!desktopParseFloatToken(bbox, pos, maxLon)) return false;
  if (!desktopParseFloatToken(bbox, pos, maxLat)) return false;
  return meteoalarmPointInsideBbox(lat, lon, minLon, minLat, maxLon, maxLat);
}

static String desktopMeteoAlarmStringField(const std::string& obj, const char* key) {
  String value;
  if (desktopDataJsonGetValue(obj, key, value)) return trimSafe(value);
  std::string nested;
  if (desktopDataJsonGetObject(obj, key, nested)) {
    const char* langs[] = { "de", "de-DE", "en", "en-GB", "name", "text", "value", "areaDesc" };
    for (const char* lang : langs) {
      if (desktopDataJsonGetValue(nested, lang, value)) return trimSafe(value);
    }
  }
  return "";
}

static bool desktopParseMeteoAlarmEdrRaw(const String& payload) {
  std::string root = (std::string)payload;
  std::string features;
  bool hasFeatureArray = desktopDataJsonGetArray(root, "features", features);
  const std::string& source = hasFeatureArray ? features : root;
  size_t pos = 0;
  std::string obj;
  while (desktopDataJsonNextObject(source, pos, obj)) {
    if (!desktopMeteoAlarmBboxContainsConfiguredPoint(obj)) continue;
    String id = firstNonEmpty(desktopMeteoAlarmStringField(obj, "id"), desktopMeteoAlarmStringField(obj, "identifier"));
    String title = firstNonEmpty(desktopMeteoAlarmStringField(obj, "headline"),
                                 desktopMeteoAlarmStringField(obj, "title"),
                                 desktopMeteoAlarmStringField(obj, "event"),
                                 desktopMeteoAlarmStringField(obj, "awareness_type"));
    String severity = firstNonEmpty(desktopMeteoAlarmStringField(obj, "severity"),
                                    desktopMeteoAlarmStringField(obj, "awareness_level"),
                                    desktopMeteoAlarmStringField(obj, "urgency"));
    String detail = "";
    detail = joinAlertField(detail, "Area", firstNonEmpty(desktopMeteoAlarmStringField(obj, "area"), desktopMeteoAlarmStringField(obj, "areaDesc")));
    detail = joinAlertField(detail, "Description", desktopMeteoAlarmStringField(obj, "description"));
    detail = joinAlertField(detail, "Instruction", desktopMeteoAlarmStringField(obj, "instruction"));
    detail = joinAlertField(detail, "Onset", desktopMeteoAlarmStringField(obj, "onset"));
    detail = joinAlertField(detail, "Expires", desktopMeteoAlarmStringField(obj, "expires"));
    showAlertToast("MeteoAlarm EDR", id, title, detail, severity);
    return true;
  }
  alertToastState.error = "";
  return false;
}
#endif

bool parseNinaAlertResponse(const String& payload) {
#if DISPLAY_BACKEND_IS_DESKTOP
  return desktopParseNinaAlertRaw(payload);
#endif
  DynamicJsonDocument doc(12288);
  DeserializationError err = deserializeJson(doc, payload);
  if (err) {
    alertToastState.error = String("NINA JSON: ") + err.c_str();
    return false;
  }
  JsonArray arr = doc.as<JsonArray>();
  if (arr.isNull() || arr.size() == 0) return false;
  JsonObject first = arr[0].as<JsonObject>();
  String id = trimSafe(String(first["id"] | ""));
  JsonObject payloadObj = first["payload"].as<JsonObject>();
  JsonObject data = payloadObj["data"].as<JsonObject>();
  String title = trimSafe(firstNonEmpty(String(data["headline"] | ""), String(data["event"] | "")));
  String detail = "";
  detail = joinAlertField(detail, "Area", firstNonEmpty(String(data["areaDesc"] | ""), String(data["area"] | ""), String(first["area"] | "")));
  detail = joinAlertField(detail, "Event", String(data["event"] | ""));
  detail = joinAlertField(detail, "Description", String(data["description"] | ""));
  detail = joinAlertField(detail, "Instruction", String(data["instruction"] | ""));
  detail = joinAlertField(detail, "Urgency", String(data["urgency"] | ""));
  detail = joinAlertField(detail, "Certainty", String(data["certainty"] | ""));
  detail = joinAlertField(detail, "Effective", firstNonEmpty(String(data["effective"] | ""), String(data["onset"] | "")));
  detail = joinAlertField(detail, "Expires", String(data["expires"] | ""));
  String severity = trimSafe(String(data["severity"] | ""));
  showAlertToast("KATWARN/NINA", id, title, detail, severity);
  return true;
}

bool parseNoaaAlertResponse(const String& payload) {
#if DISPLAY_BACKEND_IS_DESKTOP
  return desktopParseNoaaAlertRaw(payload);
#endif
  DynamicJsonDocument doc(12288);
  DeserializationError err = deserializeJson(doc, payload);
  if (err) {
    alertToastState.error = String("NOAA JSON: ") + err.c_str();
    return false;
  }
  JsonArray features = doc["features"].as<JsonArray>();
  if (features.isNull() || features.size() == 0) return false;
  JsonObject props = features[0]["properties"].as<JsonObject>();
  String id = trimSafe(firstNonEmpty(String(features[0]["id"] | ""), String(props["id"] | "")));
  String title = trimSafe(firstNonEmpty(String(props["headline"] | ""), String(props["event"] | "")));
  String detail = "";
  detail = joinAlertField(detail, "Area", String(props["areaDesc"] | ""));
  detail = joinAlertField(detail, "Event", String(props["event"] | ""));
  detail = joinAlertField(detail, "Description", String(props["description"] | ""));
  detail = joinAlertField(detail, "Instruction", String(props["instruction"] | ""));
  detail = joinAlertField(detail, "Urgency", String(props["urgency"] | ""));
  detail = joinAlertField(detail, "Certainty", String(props["certainty"] | ""));
  detail = joinAlertField(detail, "Effective", firstNonEmpty(String(props["effective"] | ""), String(props["onset"] | "")));
  detail = joinAlertField(detail, "Expires", String(props["expires"] | ""));
  detail = joinAlertField(detail, "Sender", String(props["senderName"] | ""));
  String severity = trimSafe(String(props["severity"] | ""));
  showAlertToast("NOAA", id, title, detail, severity);
  return true;
}

String meteoalarmAtomFeedSlugForRequest(String feed) {
  feed = trimSafe(feed);
  if (!feed.length()) feed = "germany";
  String lower = feed;
  lower.toLowerCase();
  if (lower == "de" || lower == "deu" || lower == "deutschland") return "germany";
  if (lower == "at" || lower == "aut" || lower == "oesterreich" || lower == "österreich") return "austria";
  if (lower == "ch" || lower == "che" || lower == "schweiz" || lower == "suisse") return "switzerland";
  if (lower == "fr" || lower == "fra" || lower == "frankreich") return "france";
  if (lower == "nl" || lower == "nld" || lower == "nederland") return "netherlands";
  if (lower == "be" || lower == "bel" || lower == "belgien") return "belgium";
  if (lower == "lu" || lower == "lux") return "luxembourg";
  if (lower == "cz" || lower == "cze") return "czechia";
  if (lower == "pl" || lower == "pol") return "poland";
  if (lower == "it" || lower == "ita") return "italy";
  if (lower == "es" || lower == "esp") return "spain";
  if (lower == "pt" || lower == "prt") return "portugal";
  if (lower == "dk" || lower == "dnk") return "denmark";
  if (lower == "se" || lower == "swe") return "sweden";
  if (lower == "no" || lower == "nor") return "norway";
  if (lower == "fi" || lower == "fin") return "finland";
  if (lower == "ie" || lower == "irl") return "ireland";
  lower.replace(" ", "-");
  return lower;
}

String meteoalarmAtomFeedUrl() {
  String feed = trimSafe(cfg.meteoalarmFeed);
  if (!feed.length()) feed = "germany";
  String lower = feed;
  lower.toLowerCase();
  if (lower.startsWith("http://") || lower.startsWith("https://")) return feed;
  String slug = meteoalarmAtomFeedSlugForRequest(feed);
  return configuredMeteoAlarmAtomBaseUrl() + urlEncodeComponent(slug);
}

static bool xmlFindElementRangeByLocalName(const String& xml, const String& localName, int from, int limit, int& contentStart, int& contentEnd) {
  if (limit < 0 || limit > (int)xml.length()) limit = xml.length();
  int lt = xml.indexOf('<', from);
  while (lt >= 0 && lt < limit) {
    int p = lt + 1;
    if (p >= limit) return false;
    char first = xml.charAt(p);
    if (first == '/' || first == '?' || first == '!') {
      lt = xml.indexOf('<', lt + 1);
      continue;
    }

    int nameStart = p;
    while (p < limit) {
      char c = xml.charAt(p);
      if (c == '>' || c == '/' || c == ' ' || c == '\t' || c == '\r' || c == '\n') break;
      p++;
    }
    if (p <= nameStart) {
      lt = xml.indexOf('<', lt + 1);
      continue;
    }

    String fullName = xml.substring(nameStart, p);
    int colon = fullName.lastIndexOf(':');
    String xmlLocalName = colon >= 0 ? fullName.substring(colon + 1) : fullName;
    String localCmp = xmlLocalName;
    String targetCmp = localName;
    localCmp.toLowerCase();
    targetCmp.toLowerCase();
    if (localCmp == targetCmp) {
      int openEnd = xml.indexOf('>', p);
      if (openEnd < 0 || openEnd >= limit) return false;
      String closeTag = "</" + fullName + ">";
      int close = xml.indexOf(closeTag, openEnd + 1);
      if (close < 0 || close > limit) return false;
      contentStart = openEnd + 1;
      contentEnd = close;
      return true;
    }
    lt = xml.indexOf('<', lt + 1);
  }
  return false;
}

static String xmlDecodeBasicEntities(String value) {
  value.replace("&amp;", "&");
  value.replace("&lt;", "<");
  value.replace("&gt;", ">");
  value.replace("&quot;", "\"");
  value.replace("&apos;", "'");
  value.replace("&#228;", "ä");
  value.replace("&#246;", "ö");
  value.replace("&#252;", "ü");
  value.replace("&#196;", "Ä");
  value.replace("&#214;", "Ö");
  value.replace("&#220;", "Ü");
  value.replace("&#223;", "ß");
  return value;
}

static String xmlCleanExtractedText(String value) {
  value.replace("<![CDATA[", "");
  value.replace("]]>", "");
  value = xmlDecodeBasicEntities(value);
  value = stripHtmlTags(value);
  value.replace("\r", " ");
  value.replace("\n", " ");
  value.replace("\t", " ");
  while (value.indexOf("  ") >= 0) value.replace("  ", " ");
  return trimSafe(value);
}

static String xmlExtractFirstTextByLocalName(const String& xml, const String& localName, int from, int limit) {
  int start = 0;
  int end = 0;
  if (!xmlFindElementRangeByLocalName(xml, localName, from, limit, start, end)) return "";
  return xmlCleanExtractedText(xml.substring(start, end));
}

static String xmlExtractFirstNonEmptyByLocalNames(const String& xml, int from, int limit, const char* const* names, size_t count) {
  for (size_t i = 0; i < count; ++i) {
    String value = xmlExtractFirstTextByLocalName(xml, String(names[i]), from, limit);
    if (value.length()) return value;
  }
  return "";
}


bool parseMeteoAlarmAtomResponse(const String& payload) {
  int entryStart = 0;
  int entryEnd = 0;
  if (!xmlFindElementRangeByLocalName(payload, "entry", 0, payload.length(), entryStart, entryEnd)) return false;

  const char* const idTags[] = { "identifier", "id" };
  const char* const titleTags[] = { "headline", "event", "title", "summary" };
  const char* const severityTags[] = { "severity", "awareness_level", "urgency", "certainty" };

  String id = trimSafe(xmlExtractFirstNonEmptyByLocalNames(payload, entryStart, entryEnd, idTags, sizeof(idTags) / sizeof(idTags[0])));
  String title = trimSafe(xmlExtractFirstNonEmptyByLocalNames(payload, entryStart, entryEnd, titleTags, sizeof(titleTags) / sizeof(titleTags[0])));
  String severity = trimSafe(xmlExtractFirstNonEmptyByLocalNames(payload, entryStart, entryEnd, severityTags, sizeof(severityTags) / sizeof(severityTags[0])));

  String detail = "";
  detail = joinAlertField(detail, "Area", xmlExtractFirstTextByLocalName(payload, "areaDesc", entryStart, entryEnd));
  detail = joinAlertField(detail, "Event", xmlExtractFirstTextByLocalName(payload, "event", entryStart, entryEnd));
  detail = joinAlertField(detail, "Description", xmlExtractFirstTextByLocalName(payload, "description", entryStart, entryEnd));
  detail = joinAlertField(detail, "Instruction", xmlExtractFirstTextByLocalName(payload, "instruction", entryStart, entryEnd));
  detail = joinAlertField(detail, "Urgency", xmlExtractFirstTextByLocalName(payload, "urgency", entryStart, entryEnd));
  detail = joinAlertField(detail, "Certainty", xmlExtractFirstTextByLocalName(payload, "certainty", entryStart, entryEnd));
  detail = joinAlertField(detail, "Effective", firstNonEmpty(xmlExtractFirstTextByLocalName(payload, "effective", entryStart, entryEnd), xmlExtractFirstTextByLocalName(payload, "onset", entryStart, entryEnd)));
  detail = joinAlertField(detail, "Expires", xmlExtractFirstTextByLocalName(payload, "expires", entryStart, entryEnd));
  detail = joinAlertField(detail, "Sender", xmlExtractFirstTextByLocalName(payload, "senderName", entryStart, entryEnd));
  detail = joinAlertField(detail, "Web", xmlExtractFirstTextByLocalName(payload, "web", entryStart, entryEnd));

  if (!detail.length()) {
    detail = firstNonEmpty(
      xmlExtractFirstTextByLocalName(payload, "summary", entryStart, entryEnd),
      xmlExtractFirstTextByLocalName(payload, "content", entryStart, entryEnd)
    );
  }

  if (!title.length() || title == severity) {
    title = firstNonEmpty(xmlExtractFirstTextByLocalName(payload, "event", entryStart, entryEnd),
                          xmlExtractFirstTextByLocalName(payload, "headline", entryStart, entryEnd),
                          title,
                          "MeteoAlarm warning");
  }

  showAlertToast("MeteoAlarm", id, title, detail, severity);
  return true;
}

#if !DISPLAY_BACKEND_IS_DESKTOP
String meteoalarmJsonVariantText(JsonVariantConst v) {
  if (v.isNull()) return "";
  if (v.is<const char*>()) return trimSafe(String(v.as<const char*>()));
  if (v.is<int>() || v.is<unsigned int>() || v.is<long>() || v.is<unsigned long>() || v.is<float>() || v.is<double>() || v.is<bool>()) {
    String out;
    serializeJson(v, out);
    return trimSafe(out);
  }
  JsonObjectConst obj = v.as<JsonObjectConst>();
  if (!obj.isNull()) {
    const char* keys[] = { "de", "de-DE", "en", "en-GB", "name", "text", "value", "areaDesc", "description" };
    for (const char* key : keys) {
      String nested = meteoalarmJsonVariantText(obj[key]);
      if (nested.length() && nested != "null") return nested;
    }
    for (JsonPairConst kv : obj) {
      String nested = meteoalarmJsonVariantText(kv.value());
      if (nested.length() && nested != "null") return nested;
    }
  }
  JsonArrayConst arr = v.as<JsonArrayConst>();
  if (!arr.isNull()) {
    String out;
    for (JsonVariantConst item : arr) {
      String nested = meteoalarmJsonVariantText(item);
      if (!nested.length() || nested == "null") continue;
      if (out.length()) out += ", ";
      out += nested;
      if (out.length() > 220) break;
    }
    return out;
  }
  String out;
  serializeJson(v, out);
  out = trimSafe(out);
  if (out.startsWith("\"") && out.endsWith("\"") && out.length() >= 2) out = out.substring(1, out.length() - 1);
  return out == "null" ? String("") : out;
}

String meteoalarmFeatureField(JsonObjectConst feature, const char* key) {
  JsonObjectConst props = feature["properties"].as<JsonObjectConst>();
  String value = meteoalarmJsonVariantText(props[key]);
  if (value.length()) return value;
  value = meteoalarmJsonVariantText(feature[key]);
  if (value.length()) return value;
  JsonObjectConst cap = props["cap"].as<JsonObjectConst>();
  value = meteoalarmJsonVariantText(cap[key]);
  if (value.length()) return value;
  return "";
}

void meteoalarmUpdateBoundsFromNumber(float value, bool& haveLon, float& pendingLon, bool& any, float& minLon, float& minLat, float& maxLon, float& maxLat) {
  if (!haveLon) {
    pendingLon = value;
    haveLon = true;
    return;
  }
  float lon = pendingLon;
  float lat = value;
  haveLon = false;
  if (lat < -90.0f || lat > 90.0f || lon < -180.0f || lon > 180.0f) return;
  if (!any) {
    minLon = maxLon = lon;
    minLat = maxLat = lat;
    any = true;
  } else {
    if (lon < minLon) minLon = lon;
    if (lon > maxLon) maxLon = lon;
    if (lat < minLat) minLat = lat;
    if (lat > maxLat) maxLat = lat;
  }
}

void meteoalarmCollectCoordinateBounds(JsonVariantConst v, bool& haveLon, float& pendingLon, bool& any, float& minLon, float& minLat, float& maxLon, float& maxLat) {
  if (v.is<int>() || v.is<long>() || v.is<float>() || v.is<double>()) {
    meteoalarmUpdateBoundsFromNumber(v.as<float>(), haveLon, pendingLon, any, minLon, minLat, maxLon, maxLat);
    return;
  }
  JsonArrayConst arr = v.as<JsonArrayConst>();
  if (!arr.isNull()) {
    for (JsonVariantConst item : arr) {
      meteoalarmCollectCoordinateBounds(item, haveLon, pendingLon, any, minLon, minLat, maxLon, maxLat);
    }
  }
}

bool meteoalarmFeatureMatchesCoordinates(JsonObjectConst feature) {
  if (!cfg.meteoalarmFilterByCoordinates) return true;
  float lat = 0.0f;
  float lon = 0.0f;
  if (!meteoalarmConfiguredCoordinates(lat, lon)) {
    alertToastState.error = "MeteoAlarm coordinates missing";
    return false;
  }

  JsonArrayConst bbox = feature["bbox"].as<JsonArrayConst>();
  if (bbox.isNull()) bbox = feature["geometry"]["bbox"].as<JsonArrayConst>();
  if (!bbox.isNull() && bbox.size() >= 4) {
    return meteoalarmPointInsideBbox(lat, lon, bbox[0].as<float>(), bbox[1].as<float>(), bbox[2].as<float>(), bbox[3].as<float>());
  }

  JsonVariantConst coords = feature["geometry"]["coordinates"];
  bool haveLon = false;
  bool any = false;
  float pendingLon = 0.0f, minLon = 0.0f, minLat = 0.0f, maxLon = 0.0f, maxLat = 0.0f;
  meteoalarmCollectCoordinateBounds(coords, haveLon, pendingLon, any, minLon, minLat, maxLon, maxLat);
  if (!any) return false;
  return meteoalarmPointInsideBbox(lat, lon, minLon, minLat, maxLon, maxLat);
}

bool showMeteoAlarmEdrFeature(JsonObjectConst feature) {
  String id = firstNonEmpty(meteoalarmJsonVariantText(feature["id"]),
                            meteoalarmFeatureField(feature, "id"),
                            meteoalarmFeatureField(feature, "identifier"));
  String title = firstNonEmpty(meteoalarmFeatureField(feature, "headline"),
                               meteoalarmFeatureField(feature, "title"),
                               meteoalarmFeatureField(feature, "event"),
                               meteoalarmFeatureField(feature, "awareness_type"),
                               "MeteoAlarm warning");
  String severity = firstNonEmpty(meteoalarmFeatureField(feature, "severity"),
                                  meteoalarmFeatureField(feature, "awareness_level"),
                                  meteoalarmFeatureField(feature, "urgency"),
                                  meteoalarmFeatureField(feature, "certainty"));
  String detail = "";
  detail = joinAlertField(detail, "Area", firstNonEmpty(meteoalarmFeatureField(feature, "area"), meteoalarmFeatureField(feature, "areaDesc")));
  detail = joinAlertField(detail, "Type", meteoalarmFeatureField(feature, "awareness_type"));
  detail = joinAlertField(detail, "Description", meteoalarmFeatureField(feature, "description"));
  detail = joinAlertField(detail, "Instruction", meteoalarmFeatureField(feature, "instruction"));
  detail = joinAlertField(detail, "Onset", meteoalarmFeatureField(feature, "onset"));
  detail = joinAlertField(detail, "Expires", meteoalarmFeatureField(feature, "expires"));
  detail = joinAlertField(detail, "Web", meteoalarmFeatureField(feature, "web"));
  showAlertToast("MeteoAlarm EDR", id, title, detail, severity);
  return true;
}
#endif

bool parseMeteoAlarmEdrResponse(const String& payload) {
#if DISPLAY_BACKEND_IS_DESKTOP
  return desktopParseMeteoAlarmEdrRaw(payload);
#else
  DynamicJsonDocument doc(MMDVM_ESP32_DRAM_SAVER ? 32768 : 65536);
  DeserializationError err = deserializeJson(doc, payload);
  if (err) {
    alertToastState.error = String("MeteoAlarm EDR JSON: ") + err.c_str();
    return false;
  }

  JsonArrayConst features = doc["features"].as<JsonArrayConst>();
  if (!features.isNull()) {
    for (JsonObjectConst feature : features) {
      if (!meteoalarmFeatureMatchesCoordinates(feature)) continue;
      return showMeteoAlarmEdrFeature(feature);
    }
    alertToastState.error = "";
    return false;
  }

  JsonObjectConst feature = doc.as<JsonObjectConst>();
  if (!feature.isNull() && meteoalarmFeatureMatchesCoordinates(feature)) return showMeteoAlarmEdrFeature(feature);
  alertToastState.error = "";
  return false;
#endif
}

#if !DISPLAY_BACKEND_IS_DESKTOP
bool alertPointInsideRing(JsonArrayConst ring, float lat, float lon) {
  if (ring.size() < 3) return false;
  bool inside = false;
  float previousLon = 0.0f;
  float previousLat = 0.0f;
  bool havePrevious = false;
  float firstLon = 0.0f;
  float firstLat = 0.0f;

  for (JsonVariantConst pointVariant : ring) {
    JsonArrayConst point = pointVariant.as<JsonArrayConst>();
    if (point.isNull() || point.size() < 2) continue;
    float currentLon = point[0].as<float>();
    float currentLat = point[1].as<float>();
    if (!havePrevious) {
      firstLon = currentLon;
      firstLat = currentLat;
      previousLon = currentLon;
      previousLat = currentLat;
      havePrevious = true;
      continue;
    }
    bool crosses = ((currentLat > lat) != (previousLat > lat));
    if (crosses) {
      float denominator = previousLat - currentLat;
      if (denominator > 0.0000001f || denominator < -0.0000001f) {
        float crossingLon = (previousLon - currentLon) * (lat - currentLat) / denominator + currentLon;
        if (lon < crossingLon) inside = !inside;
      }
    }
    previousLon = currentLon;
    previousLat = currentLat;
  }

  if (!havePrevious) return false;
  bool crosses = ((firstLat > lat) != (previousLat > lat));
  if (crosses) {
    float denominator = previousLat - firstLat;
    if (denominator > 0.0000001f || denominator < -0.0000001f) {
      float crossingLon = (previousLon - firstLon) * (lat - firstLat) / denominator + firstLon;
      if (lon < crossingLon) inside = !inside;
    }
  }
  return inside;
}

bool alertPointInsidePolygon(JsonArrayConst polygon, float lat, float lon) {
  if (polygon.isNull() || polygon.size() == 0) return false;
  JsonArrayConst outer = polygon[0].as<JsonArrayConst>();
  if (!alertPointInsideRing(outer, lat, lon)) return false;
  for (size_t i = 1; i < polygon.size(); ++i) {
    JsonArrayConst hole = polygon[i].as<JsonArrayConst>();
    if (alertPointInsideRing(hole, lat, lon)) return false;
  }
  return true;
}

bool alertGeoJsonGeometryContains(JsonObjectConst geometry, float lat, float lon) {
  if (geometry.isNull()) return false;
  String type = trimSafe(String(geometry["type"] | ""));
  JsonVariantConst coordinates = geometry["coordinates"];
  if (type == "Polygon") {
    return alertPointInsidePolygon(coordinates.as<JsonArrayConst>(), lat, lon);
  }
  if (type == "MultiPolygon") {
    JsonArrayConst polygons = coordinates.as<JsonArrayConst>();
    for (JsonVariantConst polygonVariant : polygons) {
      if (alertPointInsidePolygon(polygonVariant.as<JsonArrayConst>(), lat, lon)) return true;
    }
    return false;
  }
  if (type == "GeometryCollection") {
    JsonArrayConst geometries = geometry["geometries"].as<JsonArrayConst>();
    for (JsonObjectConst child : geometries) {
      if (alertGeoJsonGeometryContains(child, lat, lon)) return true;
    }
  }
  return false;
}

bool ninaGeoJsonContainsCoordinates(const String& payload, float lat, float lon) {
  DynamicJsonDocument doc(MMDVM_ESP32_DRAM_SAVER ? 49152 : 98304);
  DeserializationError err = deserializeJson(doc, payload);
  if (err) return false;

  JsonObjectConst root = doc.as<JsonObjectConst>();
  String type = trimSafe(String(root["type"] | ""));
  if (type == "FeatureCollection") {
    JsonArrayConst features = root["features"].as<JsonArrayConst>();
    for (JsonObjectConst feature : features) {
      JsonArrayConst bbox = feature["bbox"].as<JsonArrayConst>();
      if (!bbox.isNull() && bbox.size() >= 4 &&
          !meteoalarmPointInsideBbox(lat, lon, bbox[0].as<float>(), bbox[1].as<float>(), bbox[2].as<float>(), bbox[3].as<float>())) continue;
      if (alertGeoJsonGeometryContains(feature["geometry"].as<JsonObjectConst>(), lat, lon)) return true;
    }
    return false;
  }
  if (type == "Feature") {
    return alertGeoJsonGeometryContains(root["geometry"].as<JsonObjectConst>(), lat, lon);
  }
  return alertGeoJsonGeometryContains(root, lat, lon);
}

struct KatwarnMapEntry {
  String id;
  String title;
  String severity;
  String startDate;

  static uint8_t parse(const String& payload, KatwarnMapEntry* entries, uint8_t capacity, String& error);
};

uint8_t KatwarnMapEntry::parse(const String& payload, KatwarnMapEntry* entries, uint8_t capacity, String& error) {
  StaticJsonDocument<256> filter;
  filter[0]["id"] = true;
  filter[0]["severity"] = true;
  filter[0]["startDate"] = true;
  filter[0]["i18nTitle"]["de"] = true;
  DynamicJsonDocument doc(MMDVM_ESP32_DRAM_SAVER ? 24576 : 49152);
  DeserializationError err = deserializeJson(doc, payload, DeserializationOption::Filter(filter));
  if (err) {
    error = String("KATWARN map JSON: ") + err.c_str();
    return 0;
  }

  uint8_t count = 0;
  for (JsonObjectConst warning : doc.as<JsonArrayConst>()) {
    if (count >= capacity) break;
    String id = trimSafe(String(warning["id"] | ""));
    if (!id.length()) continue;
    entries[count].id = id;
    entries[count].title = trimSafe(String(warning["i18nTitle"]["de"] | ""));
    entries[count].severity = trimSafe(String(warning["severity"] | ""));
    entries[count].startDate = trimSafe(String(warning["startDate"] | ""));
    ++count;
  }
  error = "";
  return count;
}

bool fetchKatwarnForConfiguredCoordinates(float lat, float lon) {
  String mapPayload;
  int mapCode = 0;
  unsigned long startMs = millis();
  if (!httpGetString(ninaKatwarnMapDataUrl(), mapPayload, mapCode, "application/json")) {
    alertToastState.lastHttpCode = mapCode;
    alertToastState.error = "KATWARN map HTTP " + String(mapCode);
    noteApiFetchResult(false, mapCode, millis() - startMs);
    return false;
  }
  alertToastState.lastHttpCode = mapCode;

  KatwarnMapEntry entries[20];
  String mapParseError;
  uint8_t entryCapacity = MMDVM_ESP32_DRAM_SAVER ? 10 : 20;
  uint8_t entryCount = KatwarnMapEntry::parse(mapPayload, entries, entryCapacity, mapParseError);
  mapPayload = "";
  if (mapParseError.length()) {
    alertToastState.error = mapParseError;
    noteApiFetchResult(false, mapCode, millis() - startMs);
    return false;
  }

  for (uint8_t i = 0; i < entryCount; ++i) {
    const KatwarnMapEntry& warning = entries[i];
    String geoPayload;
    int geoCode = 0;
    if (!httpGetString(ninaWarningGeoJsonUrl(warning.id), geoPayload, geoCode, "application/geo+json, application/json;q=0.9")) continue;
    if (!ninaGeoJsonContainsCoordinates(geoPayload, lat, lon)) continue;

    String detail = joinAlertField("", "Position", String(lat, 5) + ", " + String(lon, 5));
    detail = joinAlertField(detail, "Started", warning.startDate);
    showAlertToast("KATWARN/NINA", warning.id, warning.title.length() ? warning.title : String("KATWARN warning"), detail, warning.severity);
    alertToastState.error = "";
    noteApiFetchResult(true, mapCode, millis() - startMs);
    return true;
  }

  alertToastState.error = "";
  noteApiFetchResult(true, mapCode, millis() - startMs);
  return false;
}
#else
bool fetchKatwarnForConfiguredCoordinates(float lat, float lon) {
  (void)lat;
  (void)lon;
  return false;
}
#endif

bool fetchOneAlertSource(const String& source, const String& url) {
  String payload;
  int code = 0;
  unsigned long startMs = millis();
  String accept = source == "METEOALARM"
    ? String("application/atom+xml, application/xml;q=0.9, text/xml;q=0.8, */*;q=0.5")
    : String("application/geo+json, application/json;q=0.9");
  bool httpOk = httpGetString(url, payload, code, accept);
  alertToastState.lastHttpCode = code;
  if (!httpOk) {
    if (source == "METEOALARM_EDR" && code == 204) {
      alertToastState.error = "";
      noteApiFetchResult(true, code, millis() - startMs);
      return false;
    }
    alertToastState.error = source + " HTTP " + String(code);
    noteApiFetchResult(false, code, millis() - startMs);
    return false;
  }
  bool ok = false;
  if (source == "NOAA") ok = parseNoaaAlertResponse(payload);
  else if (source == "METEOALARM") ok = parseMeteoAlarmAtomResponse(payload);
  else if (source == "METEOALARM_EDR") ok = parseMeteoAlarmEdrResponse(payload);
  else ok = parseNinaAlertResponse(payload);
  noteApiFetchResult(ok, code, millis() - startMs);
  return ok;
}

bool fetchAlertData(bool force) {
  if (!alertFeatureEnabled()) return false;
  if (WiFi.status() != WL_CONNECTED) return false;
  if (alertToastState.fetchInProgress) return false;

  unsigned long now = millis();
  unsigned long refreshMs = max((unsigned long)ALERT_REFRESH_MINUTES_MIN * 60000UL, (unsigned long)cfg.alertRefreshMinutes * 60000UL);
  if (!force && alertToastState.lastAttemptMillis && (now - alertToastState.lastAttemptMillis) < refreshMs) return alertToastState.valid;

  alertToastState.fetchInProgress = true;
  alertToastState.lastAttemptMillis = now;
  alertToastState.error = "";
  bool found = false;

  if (cfg.katwarnEnabled) {
    float katwarnLat = 0.0f;
    float katwarnLon = 0.0f;
    if (alertConfiguredCoordinates(katwarnLat, katwarnLon, nullptr)) {
      found = fetchKatwarnForConfiguredCoordinates(katwarnLat, katwarnLon);
    } else if (trimSafe(cfg.katwarnLocationId).length()) {
      found = fetchOneAlertSource("KATWARN/NINA", ninaDashboardAlertUrl());
    } else {
      alertToastState.error = "KATWARN coordinates and fallback ARS missing";
    }
  }
  if (!found && cfg.meteoalarmEnabled) {
    String mode = trimSafe(cfg.meteoalarmMode);
    mode.toLowerCase();
    if (mode == "edr") {
      String edrUrl = meteoalarmEdrLocationUrl();
      if (edrUrl.length()) {
        alertToastState.error = "";
        found = fetchOneAlertSource("METEOALARM_EDR", edrUrl);
        bool edrHadTransportError = (!found && alertToastState.error.length());
        if (!found && edrHadTransportError && trimSafe(cfg.meteoalarmFeed).length()) {
          found = fetchOneAlertSource("METEOALARM", meteoalarmAtomFeedUrl());
        }
      } else if (trimSafe(cfg.meteoalarmFeed).length()) {
        found = fetchOneAlertSource("METEOALARM", meteoalarmAtomFeedUrl());
      }
    } else if (trimSafe(cfg.meteoalarmFeed).length()) {
      found = fetchOneAlertSource("METEOALARM", meteoalarmAtomFeedUrl());
    }
  }
  if (!found && cfg.noaaEnabled && trimSafe(cfg.noaaZone).length()) {
    found = fetchOneAlertSource("NOAA", noaaAlertsUrl());
  }

  alertToastState.fetchInProgress = false;
  alertToastState.lastSuccessMillis = millis();
  if (!found && !alertToastState.error.length()) alertToastState.valid = false;
  return found;
}

void pollAlertDataIfDue() {
  if (!alertToastVisible() && alertToastState.visible) {
    alertToastState.visible = false;
    requestRedraw();
  }
  if (millis() - lastAlertPollCheck < 1000UL) return;
  lastAlertPollCheck = millis();
  if (!wifiOk || setupRequired || apModeActive || !alertFeatureEnabled()) return;
  fetchAlertData(false);
}

String joinJsonStringArray(JsonArray arr, const String& sep = ", ") {
  String out;
  for (JsonVariant v : arr) {
    String item = trimSafe(String(v | ""));
    if (!item.length()) continue;
    if (out.length()) out += sep;
    out += item;
  }
  return out;
}

void parseSvxlinkStatusFromObject(JsonObject root) {
  bool looksLikeSvxlink = root.containsKey("radio_status") || root.containsKey("reflector_status") ||
                          root.containsKey("tg") || root.containsKey("last_heard") ||
                          root.containsKey("api") || root.containsKey("backend") ||
                          root.containsKey("active_logics") || root.containsKey("logics");
  if (!looksLikeSvxlink) return;

  String oldRadioStatus = svxlinkRadioStatus;
  String oldReflectorStatus = svxlinkReflectorStatus;
  String oldActiveTg = svxlinkActiveTg;
  String oldMonitor = svxlinkMonitorTgs;

  JsonObject systemObj;
  if (root["system"].is<JsonObject>()) systemObj = root["system"].as<JsonObject>();
  bool hasSystemObj = !systemObj.isNull();

  svxlinkCallsign = firstNonEmpty(String(root["callsign"] | ""), String(root["node"] | ""), svxlinkCallsign);
  svxlinkNetworkName = firstNonEmpty(String(root["network_name"] | ""), String(root["network"] | ""), String(root["fmnetwork"] | ""), String(root["host"] | ""), svxlinkNetworkName);
  svxlinkRadioStatus = firstNonEmpty(String(root["radio_status"] | ""), String(root["status"] | ""), svxlinkRadioStatus);
  svxlinkReflectorStatus = firstNonEmpty(String(root["reflector_status"] | ""), String(root["svxreflector_status"] | ""), svxlinkReflectorStatus);
  svxlinkModeText = firstNonEmpty(String(root["mode"] | ""), String(root["logic_mode"] | ""), hasSystemObj ? String(systemObj["mode"] | "") : String(""), svxlinkModeText);
  svxlinkLastReboot = firstNonEmpty(String(root["last_reboot"] | ""), String(root["uptime_since"] | ""), hasSystemObj ? String(systemObj["reboot"] | "") : String(""), svxlinkLastReboot);
  svxlinkSystemText = firstNonEmpty(String(root["system_text"] | ""), hasSystemObj ? String(systemObj["process"] | "") : String(""), svxlinkSystemText);

  /* DL3EL */
  svxlinkLat = firstNonEmpty(String(root["hs_lat"] | ""), String(root["lat"] | ""), svxlinkLat);
  svxlinkLon = firstNonEmpty(String(root["hs_lon"] | ""), String(root["lon"] | ""), svxlinkLon);
  /* DL3EL */

  if (root["tg"].is<JsonObject>()) {
    JsonObject tg = root["tg"].as<JsonObject>();
    svxlinkDefaultTg = firstNonEmpty(String(tg["default"] | ""), svxlinkDefaultTg);
    svxlinkActiveTg = firstNonEmpty(String(tg["active"] | ""), svxlinkActiveTg);
    if (tg["monitor"].is<JsonArray>()) {
      svxlinkMonitorTgs = joinJsonStringArray(tg["monitor"].as<JsonArray>(), " ");
    } else {
      svxlinkMonitorTgs = firstNonEmpty(String(tg["monitor"] | ""), svxlinkMonitorTgs);
    }
  } else {
    svxlinkDefaultTg = firstNonEmpty(String(root["tg_default"] | ""), String(root["default_tg"] | ""), svxlinkDefaultTg);
    svxlinkActiveTg = firstNonEmpty(String(root["tg_active"] | ""), String(root["active_tg"] | ""), svxlinkActiveTg);
    if (root["tg_monitor"].is<JsonArray>()) {
      svxlinkMonitorTgs = joinJsonStringArray(root["tg_monitor"].as<JsonArray>(), " ");
    } else {
      svxlinkMonitorTgs = firstNonEmpty(String(root["tg_monitor"] | ""), String(root["monitor_tgs"] | ""), svxlinkMonitorTgs);
    }
  }

  svxlinkLogicCount = 0;
  JsonArray logicArray;
  if (root["active_logics"].is<JsonArray>()) logicArray = root["active_logics"].as<JsonArray>();
  else if (root["logics"].is<JsonArray>()) logicArray = root["logics"].as<JsonArray>();
  if (!logicArray.isNull()) {
    for (JsonVariant v : logicArray) {
      if (svxlinkLogicCount >= SVXLINK_MAX_LOGICS) break;
      String item = trimSafe(String(v | ""));
      if (!item.length()) continue;
      svxlinkLogics[svxlinkLogicCount++] = item;
    }
  }

  svxlinkModuleCount = 0;
  if (root["modules"].is<JsonArray>()) {
    for (JsonObject mod : root["modules"].as<JsonArray>()) {
      if (svxlinkModuleCount >= SVXLINK_MAX_MODULES) break;
      String name = trimSafe(String(mod["name"] | ""));
      if (!name.length()) continue;
      svxlinkModules[svxlinkModuleCount].name = name;
      svxlinkModules[svxlinkModuleCount].active = mod["active"] | false;
      svxlinkModuleCount++;
    }
  } else if (root["modules_loaded"].is<JsonArray>()) {
    for (JsonVariant v : root["modules_loaded"].as<JsonArray>()) {
      if (svxlinkModuleCount >= SVXLINK_MAX_MODULES) break;
      String item = trimSafe(String(v | ""));
      if (!item.length()) continue;
      svxlinkModules[svxlinkModuleCount].name = item;
      svxlinkModules[svxlinkModuleCount].active = true;
      svxlinkModuleCount++;
    }
  }

  svxlinkLastSuccessMillis = millis();
  if (oldRadioStatus != svxlinkRadioStatus || oldReflectorStatus != svxlinkReflectorStatus ||
      oldActiveTg != svxlinkActiveTg || oldMonitor != svxlinkMonitorTgs) {
    requestRedraw();
    noteScreenActivity(false);
  }
}

#include "SvxlinkDL3EL.h"
#include "SvxlinkDC9VQ.h"

bool fetchSvxlinkData() {
  if (WiFi.status() != WL_CONNECTED) {
    wifiOk = false;
    setFooterText("Wi-Fi disconnected", false);
    requestRedraw();
    noteApiFetchResult(false, -1, 0);
    return false;
  }

  String url = svxlinkApiUrl();
  if (!url.length()) {
    setFooterText("SVXLink host missing", false);
    requestRedraw();
    noteApiFetchResult(false, -1, 0);
    return false;
  }

  unsigned long startMs = millis();
  String payload;
  int code = 0;
  String accept = (usingDisplayJson() || isSvxlinkApiBackend()) ? String("application/json") : String("text/html");
  bool ok = httpGetString(url, payload, code, accept, "");
  if (!ok) {
    if (code == -1) setFooterText("SVXLink HTTP begin failed", false);
    else setFooterText("SVXLink HTTP: " + String(code), false);
    requestRedraw();
    noteApiFetchResult(false, code, millis() - startMs);
    return false;
  }

  parsingSvxlinkData = true;
  if (usingDisplayJson()) {
    ok = cfg.svxlinkDashboard == "dc9vq" ? DC9VQ::parse(payload) : DL3EL::parse(payload);
    if (!ok) { setFooterText(lastError, false); requestRedraw(); }
  } else if (isSvxlinkApiBackend()) {
    ok = parseHeardArray(payload);
  } else {
    ok = parseSvxlinkDashboardHtml(payload);
  }
  parsingSvxlinkData = false;
  if (ok) saveActiveHeardCache();

  noteApiFetchResult(ok, code, millis() - startMs);
  return ok;
}


String currentSvxlinkUserCallsign() {
  if (svxlinkHeardCount > 0 && svxlinkHeardList[0].valid) {
    String call = normalizeHamCallsign(svxlinkHeardList[0].callsign);
    if (call.length()) return call;
  }
  if (heardCount > 0 && heardList[0].valid) {
    String call = normalizeHamCallsign(heardList[0].callsign);
    if (call.length()) return call;
  }
  return "";
}

void clearSvxlinkAprsCommentAlert() {
  aprsCommentPopupOpen = false;
  selectedAprsNearbyIndex = -1;
  aprsInfoPopupScrollLines = 0;
  aprsInfoPopupMaxScrollLines = 0;
  aprsInfoPopupPageStepLines = 1;
}

void updateSvxlinkAprsCommentAlertFromState() {
  if (isCurrentWatchSvxlink() && svxlinkAprsAlertVisible()) {
    requestRedraw();
  }
}

bool svxlinkAprsAlertVisible() {
  if (!aprsFeatureEnabled() || !isCurrentWatchSvxlink() || !aprsState.valid) return false;
  String currentCall = currentSvxlinkUserCallsign();
  if (!currentCall.length()) return false;
  String aprsCall = normalizeHamCallsign(firstNonEmpty(aprsState.callsign, aprsState.sourceCallsign));
  return aprsCall.length() && currentCall == aprsCall;
}

void openSvxlinkAprsCommentPopup() {
  if (!svxlinkAprsAlertVisible()) return;
  selectedAprsNearbyIndex = -1;
  aprsInfoPopupScrollLines = 0;
  aprsInfoPopupMaxScrollLines = 0;
  aprsInfoPopupPageStepLines = 1;
  aprsCommentPopupOpen = true;
  requestRedraw();
  noteScreenActivity(false);
}

void aprsInfoPopupButtonRect(uint8_t index, int& x, int& y, int& w, int& h) {
  const int popupW = min(UW(300), SCREEN_W - max(UW(12), 12));
  const int popupH = min(UH(190), SCREEN_H - max(UH(14), 14));
  const int popupX = (SCREEN_W - popupW) / 2;
  const int popupY = (SCREEN_H - popupH) / 2;
  const int margin = max(UW(10), 10);
  const int gap = max(UW(6), 6);
  h = max(UH(23), 22);
  w = max(UW(54), (popupW - margin * 2 - gap * 2) / 3);
  y = popupY + popupH - h - max(UH(8), 8);
  x = popupX + margin + (int)index * (w + gap);
}

void aprsInfoPopupPrevButtonRect(int& x, int& y, int& w, int& h) {
  aprsInfoPopupButtonRect(0, x, y, w, h);
}

void aprsInfoPopupCloseButtonRect(int& x, int& y, int& w, int& h) {
  aprsInfoPopupButtonRect(1, x, y, w, h);
}

void aprsInfoPopupNextButtonRect(int& x, int& y, int& w, int& h) {
  aprsInfoPopupButtonRect(2, x, y, w, h);
}

void aprsInfoPopupContentBoxRect(int& x, int& y, int& w, int& h) {
  const int popupW = min(UW(300), SCREEN_W - max(UW(12), 12));
  const int popupH = min(UH(190), SCREEN_H - max(UH(14), 14));
  const int popupX = (SCREEN_W - popupW) / 2;
  const int popupY = (SCREEN_H - popupH) / 2;
  const int buttonH = max(UH(23), 22);
  x = popupX + max(UW(10), 10);
  y = popupY + max(UH(58), 48);
  w = popupW - max(UW(20), 20);
  h = max(UH(54), popupH - (y - popupY) - buttonH - max(UH(18), 16));
}

bool aprsPopupGetRecord(AprsNearbyRecord& rec) {
  if (selectedAprsNearbyIndex >= 0 && selectedAprsNearbyIndex < (int)aprsState.nearbyCount && aprsState.nearby[selectedAprsNearbyIndex].valid) {
    rec = aprsState.nearby[selectedAprsNearbyIndex];
    return true;
  }
  if (!aprsState.valid) return false;
  rec = AprsNearbyRecord();
  rec.valid = true;
  rec.callsign = firstNonEmpty(aprsState.callsign, aprsState.sourceCallsign);
  rec.symbol = aprsState.symbol;
  rec.lat = aprsState.lat;
  rec.lng = aprsState.lng;
  rec.speedValid = aprsState.speedValid;
  rec.speedKmh = aprsState.speedKmh;
  rec.courseValid = aprsState.courseValid;
  rec.courseDeg = aprsState.courseDeg;
  rec.altitudeValid = aprsState.altitudeValid;
  rec.altitudeM = aprsState.altitudeM;
  rec.comment = aprsState.comment;
  rec.status = aprsState.status;
  rec.path = aprsState.path;
  rec.lastSeenText = aprsState.lastSeenText;
  float centerLat = 0.0f;
  float centerLng = 0.0f;
  if (aprsConfiguredAreaCenter(centerLat, centerLng)) rec.distanceKm = aprsDistanceKm(centerLat, centerLng, rec.lat, rec.lng);
  return rec.callsign.length();
}

String aprsInfoPopupBodyText(const AprsNearbyRecord& rec) {
  String body = "";
  body = joinAlertField(body, "Callsign", rec.callsign);
  body = joinAlertField(body, "Last heard", rec.lastSeenText);
  float centerLat = 0.0f;
  float centerLng = 0.0f;
  if (aprsConfiguredAreaCenter(centerLat, centerLng)) {
    float dist = rec.distanceKm > 0.0f ? rec.distanceKm : aprsDistanceKm(centerLat, centerLng, rec.lat, rec.lng);
    float bearing = aprsBearingDeg(centerLat, centerLng, rec.lat, rec.lng);
    body = joinAlertField(body, "Distance", String(dist, dist < 10.0f ? 1 : 0) + " km " + aprsCompassPoint(bearing));
  }
  if (aprsLatLonValid(rec.lat, rec.lng)) body = joinAlertField(body, "Position", String(rec.lat, 5) + ", " + String(rec.lng, 5));
  if (rec.speedValid) body = joinAlertField(body, "Speed", String(rec.speedKmh, rec.speedKmh < 10.0f ? 1 : 0) + " km/h");
  if (rec.courseValid) body = joinAlertField(body, "Course", String(rec.courseDeg) + " deg");
  if (rec.altitudeValid) body = joinAlertField(body, "Altitude", String(rec.altitudeM, 0) + " m");
  String message = firstNonEmpty(rec.comment, rec.status);
  body = joinAlertField(body, "Message", message);
  if (rec.status.length() && rec.status != message) body = joinAlertField(body, "Status", rec.status);
  body = joinAlertField(body, "Path", rec.path);
  if (!body.length()) body = "No detailed APRS text was provided.";
  return body;
}

void changeAprsInfoPopupScroll(int deltaLines) {
  aprsInfoPopupScrollLines = constrain(aprsInfoPopupScrollLines + deltaLines, 0, max(0, aprsInfoPopupMaxScrollLines));
  requestRedraw();
}

bool handleAprsCommentPopupTap(int x, int y) {
  if (!aprsCommentPopupOpen) return false;
  int px, py, pw, ph;
  int cx, cy, cw, ch;
  int nx, ny, nw, nh;
  aprsInfoPopupPrevButtonRect(px, py, pw, ph);
  aprsInfoPopupCloseButtonRect(cx, cy, cw, ch);
  aprsInfoPopupNextButtonRect(nx, ny, nw, nh);

  if (pointInRect(x, y, cx, cy, cw, ch)) {
    clearSvxlinkAprsCommentAlert();
    requestRedraw();
    return true;
  }
  if (pointInRect(x, y, px, py, pw, ph)) {
    if (aprsInfoPopupMaxScrollLines > 0) changeAprsInfoPopupScroll(-max(1, aprsInfoPopupPageStepLines));
    return true;
  }
  if (pointInRect(x, y, nx, ny, nw, nh)) {
    if (aprsInfoPopupMaxScrollLines > 0) changeAprsInfoPopupScroll(max(1, aprsInfoPopupPageStepLines));
    return true;
  }

  int boxX, boxY, boxW, boxH;
  aprsInfoPopupContentBoxRect(boxX, boxY, boxW, boxH);
  if (pointInRect(x, y, boxX, boxY, boxW, boxH) && aprsInfoPopupMaxScrollLines > 0) {
    if (y < boxY + boxH / 2) changeAprsInfoPopupScroll(-max(1, aprsInfoPopupPageStepLines));
    else changeAprsInfoPopupScroll(max(1, aprsInfoPopupPageStepLines));
    return true;
  }
  return true;
}

bool tryOpenAprsRadarStationPopup(int tx, int ty) {
  if (!isCurrentWatchAprs() || currentPage != PAGE_LAST) return false;
  if (!aprsState.nearbyValid || aprsState.nearbyCount == 0) return false;

  float centerLat = 0.0f;
  float centerLng = 0.0f;
  if (!aprsConfiguredAreaCenter(centerLat, centerLng)) return false;

  const int contentX = UX(14);
  const int contentY = UY(82);
  const int contentW = UW(292);
  const int contentH = UH(132);
  int radarSize = min(contentH, UW(132));
  if (radarSize < UH(92)) radarSize = min(contentH, UW(116));
  const int radarX = contentX;
  const int listGap = UW(8);
  const int listX = radarX + radarSize + listGap;
  const int listW = max(UW(92), contentX + contentW - listX);

  int rowY = contentY + UH(25);
  const int rowGap = max(2, UH(3));
  int rowH = max(20, UH(22));
  int rowsFit = (contentH - UH(28)) / (rowH + rowGap);
  if (rowsFit < 1) rowsFit = 1;
  int rows = min(min(rowsFit, 4), (int)aprsState.nearbyCount);

  for (int row = 0; row < rows; ++row) {
    if (pointInRect(tx, ty, listX + UW(5), rowY, listW - UW(10), rowH)) {
      selectedAprsNearbyIndex = row;
      aprsInfoPopupScrollLines = 0;
      aprsInfoPopupMaxScrollLines = 0;
      aprsInfoPopupPageStepLines = 1;
      aprsCommentPopupOpen = true;
      requestRedraw();
      noteScreenActivity(false);
      return true;
    }
    rowY += rowH + rowGap;
  }
  return false;
}

void drawAprsCommentPopup() {
  AprsNearbyRecord rec;
  if (!aprsPopupGetRecord(rec)) {
    clearSvxlinkAprsCommentAlert();
    return;
  }

  const int popupW = min(UW(300), SCREEN_W - max(UW(12), 12));
  const int popupH = min(UH(190), SCREEN_H - max(UH(14), 14));
  const int popupX = (SCREEN_W - popupW) / 2;
  const int popupY = (SCREEN_H - popupH) / 2;

  fillSoftPanel(popupX, popupY, popupW, popupH, theme.panel2, theme.accent, 14);

  tft.setTextDatum(TL_DATUM);
  tft.setTextFont(watchUiTitleFont());
  tft.setTextColor(theme.accent, theme.panel2);
  tft.drawString("APRS INFO", popupX + max(UW(10), 10), popupY + max(UH(8), 8));

  const int iconSize = min(max(18, UR(26)), 32);
  const int titleX = popupX + max(UW(10), 10);
  const int titleY = popupY + max(UH(28), 24);
  const int titleW = popupW - max(UW(20), 20);
  bool iconDrawn = false;
  if (rec.symbol.length() && titleW > iconSize + UW(54)) {
    iconDrawn = drawAprsIcon(rec.symbol, titleX, titleY - max(0, (iconSize - UH(16)) / 2), theme.panel2);
  }
  tft.setTextFont(popupTextFont());
  tft.setTextColor(theme.warn, theme.panel2);
  int callX = titleX + (iconDrawn ? iconSize + max(UW(7), 6) : 0);
  tft.drawString(fitTextInCurrentFont(rec.callsign, max(UW(60), titleW - (callX - titleX))), callX, titleY);

  tft.setTextFont(popupTextFont());
  tft.setTextColor(theme.subtext, theme.panel2);
  String sub = selectedAprsNearbyIndex >= 0 ? String("APRS radar station") : String("Current station APRS data");
  if (rec.lastSeenText.length()) sub += " / " + rec.lastSeenText;
  tft.drawString(fitTextInCurrentFont(sub, titleW), titleX, popupY + max(UH(45), 39));

  int boxX, boxY, boxW, boxH;
  aprsInfoPopupContentBoxRect(boxX, boxY, boxW, boxH);
  fillSoftPanel(boxX, boxY, boxW, boxH, theme.panel, mix565(theme.border, theme.accent, 0.28f), 8);

  const int lineH = max(UH(12), alertPopupRichLineHeight());
  const int textX = boxX + max(UW(7), 6);
  const int textY = boxY + max(UH(6), 5);
  const int textW = max(UW(40), boxW - max(UW(14), 12));
  const int visibleLines = max(1, (boxH - max(UH(18), 16)) / lineH);
  aprsInfoPopupPageStepLines = visibleLines;
  String body = aprsInfoPopupBodyText(rec);
  int totalLines = countAlertPopupRichLines(body, textW);
  aprsInfoPopupMaxScrollLines = max(0, totalLines - visibleLines);
  aprsInfoPopupScrollLines = constrain(aprsInfoPopupScrollLines, 0, aprsInfoPopupMaxScrollLines);

  drawAlertPopupRichTextWindow(body, textX, textY, textW, aprsInfoPopupScrollLines, visibleLines, lineH, theme.text, theme.subtext, theme.panel);

  if (aprsInfoPopupMaxScrollLines > 0) {
    tft.setTextFont(popupTextFont());
    tft.setTextColor(theme.accent, theme.panel);
    const int pageNo = (aprsInfoPopupScrollLines / max(1, visibleLines)) + 1;
    const int pageCount = max(1, (totalLines + visibleLines - 1) / max(1, visibleLines));
    String posText = String(pageNo) + "/" + String(pageCount);
    tft.drawString(fitTextInCurrentFont(posText, UW(58)), boxX + max(UW(8), 6), boxY + boxH - max(UH(13), 12));
  }

  int px, py, pw, ph;
  int cx, cy, cw, ch;
  int nx, ny, nw, nh;
  aprsInfoPopupPrevButtonRect(px, py, pw, ph);
  aprsInfoPopupCloseButtonRect(cx, cy, cw, ch);
  aprsInfoPopupNextButtonRect(nx, ny, nw, nh);
  const bool canPrev = aprsInfoPopupScrollLines > 0;
  const bool canNext = aprsInfoPopupScrollLines < aprsInfoPopupMaxScrollLines;
  const uint16_t disabledFill = mix565(theme.panel, theme.subtext, 0.08f);
  const uint16_t activeFill = mix565(theme.panel2, theme.accent, 0.16f);

  fillSoftPanel(px, py, pw, ph, canPrev ? activeFill : disabledFill, theme.accent, 7);
  fillSoftPanel(cx, cy, cw, ch, theme.panel, theme.accent, 7);
  fillSoftPanel(nx, ny, nw, nh, canNext ? activeFill : disabledFill, theme.accent, 7);

  tft.setTextFont(popupTextFont());
  tft.setTextDatum(MC_DATUM);
  tft.setTextColor(canPrev ? theme.text : theme.subtext, canPrev ? activeFill : disabledFill);
  tft.drawString("PREV", px + pw / 2, py + ph / 2);
  tft.setTextColor(theme.text, theme.panel);
  tft.drawString("CLOSE", cx + cw / 2, cy + ch / 2);
  tft.setTextColor(canNext ? theme.text : theme.subtext, canNext ? activeFill : disabledFill);
  tft.drawString("NEXT", nx + nw / 2, ny + nh / 2);
  tft.setTextDatum(TL_DATUM);
}

void drawSvxlinkLastHeardCard(int x, int y, int w, int h) {
  const uint8_t svxSmallFont = svxlinkSmallTextFont();
  fillSoftPanel(x, y, w, h, theme.panel2, theme.border, 10);

  HeardRecord rec;
  bool hasLastHeard = false;
  if (liveRecord.valid && normalizeHamCallsign(liveRecord.callsign).length()) {
    rec = liveRecord;
    hasLastHeard = true;
  } else if (heardCount > 0 && heardList[0].valid && normalizeHamCallsign(heardList[0].callsign).length()) {
    rec = heardList[0];
    hasLastHeard = true;
  }

  String operatorName = hasLastHeard ? radioIdDisplayNameForRecord(rec, true) : String("");
  String operatorLine = hasLastHeard ? formatCallsignName(rec.callsign, operatorName, 0, 0) : String("No last heard yet");
  String targetLine = hasLastHeard ? resolveTargetDisplay(rec) : String("Waiting for SVXLink activity");
  String timeText = "";
  if (hasLastHeard && rec.timeUtc.length()) {
    timeText = rec.timeUtc.length() > 11 ? rec.timeUtc.substring(11) : rec.timeUtc;
  }

  const int flagW = responsiveFlagIconSize();
  const int flagH = flagW;
  int flagX = x + UW(12);
  int flagY = y + (h - flagH) / 2;
  flagY = constrain(flagY, y + UH(5), y + h - flagH - UH(5));
  drawFlagForCallsign(flagX, flagY, flagW, flagH, hasLastHeard ? rec.callsign : getDeviceCallsign(), theme.panel2);

  int textX = flagX + flagW + UW(10);
  int textW = max(UW(40), w - (textX - x) - UW(12));
  int callFont = 4;
  String fittedOperator = fitLivePanelPrimaryText(operatorLine, textW, callFont);

  tft.setTextDatum(ML_DATUM);
  tft.setTextColor(hasLastHeard ? theme.warn : theme.text, theme.panel2);
  tft.setTextFont(callFont);
#if DISPLAY_BACKEND_IS_GFX_COMPAT
  int callY = y + UH(18) + (callFont >= 4 ? UH(1) : UH(0));
#else
  int callY = y + UH(18);
#endif
  tft.drawString(fittedOperator, textX, callY);

  String detailLine = targetLine;
  if (timeText.length()) detailLine += "  " + timeText;
  tft.setTextFont(svxSmallFont);
  tft.setTextColor(theme.subtext, theme.panel2);
  if (!hasLastHeard) tft.drawString(scrollingTextFrameInCurrentFont(detailLine, textW), textX, y + h - UH(10));

  tft.setTextDatum(TL_DATUM);
}

void drawSvxlinkLivePage() {
  drawTopTabs();
  const uint8_t svxSmallFont = svxlinkSmallTextFont();

  bool transmitting = svxlinkRadioStatus.equalsIgnoreCase("TX") || svxlinkRadioStatus.indexOf("TX") >= 0;
  bool receiving = svxlinkRadioStatus.equalsIgnoreCase("RX") || svxlinkRadioStatus.indexOf("RX") >= 0;
  uint16_t stateColor = transmitting ? theme.tx : (receiving ? theme.rx : theme.good);

  fillSoftPanel(UX(8), UY(38), UW(304), UH(34), theme.panel, theme.border, 12);
  tft.setTextDatum(TL_DATUM);
  tft.setTextFont(2);
  tft.setTextColor(theme.subtext, theme.panel);
  bool aprsButtonReady = svxlinkAprsAlertVisible();
  tft.drawString("Host: " + clipWithTilde(displayBackendHost(), aprsButtonReady ? 14 : 20), UX(18), UY(49));

  if (aprsButtonReady) {
    fillSoftPanel(UX(172), UY(44), UW(48), UH(22), theme.panel2, theme.accent, 8);
    tft.setTextDatum(MC_DATUM);
    tft.setTextFont(2);
    tft.setTextColor(theme.accent, theme.panel2);
    tft.drawString("APRS", UX(196), UY(55));
  }

  bool actionReady = hasConfiguredQuickActions(true);
  fillSoftPanel(UX(226), UY(44), UW(76), UH(22), theme.panel2, actionReady ? theme.good : theme.border, 8);
  tft.setTextDatum(MC_DATUM);
  tft.setTextFont(2);
  tft.setTextColor(actionReady ? theme.good : theme.subtext, theme.panel2);
  tft.drawString("ACTIONS", UX(264), UY(55));

  fillSoftPanel(UX(8), UY(78), UW(146), UH(34), theme.panel2, theme.border, 10);
  tft.setTextDatum(MC_DATUM);
  tft.setTextFont(2);
  tft.setTextColor(stateColor, theme.panel2);
  tft.drawString(clipWithTilde(svxlinkRadioStatus.length() ? svxlinkRadioStatus : "LISTEN", 12), UX(81), UY(90));
  tft.setTextFont(svxSmallFont);
  tft.setTextColor(theme.subtext, theme.panel2);
  tft.drawString("Radio status", UX(81), UY(105));

  fillSoftPanel(UX(166), UY(78), UW(146), UH(34), theme.panel2, theme.border, 10);
  tft.setTextFont(2);
  tft.setTextColor(theme.good, theme.panel2);
  tft.drawString(clipWithTilde(svxlinkReflectorStatus.length() ? svxlinkReflectorStatus : "Unknown", 14), UX(239), UY(90));
  tft.setTextFont(svxSmallFont);
  tft.setTextColor(theme.subtext, theme.panel2);
  tft.drawString("Reflector", UX(239), UY(105));

  drawSvxlinkLastHeardCard(UX(8), UY(118), UW(304), UH(50));

  fillSoftPanel(UX(8), UY(174), UW(304), UH(44), theme.panel, theme.border, 10);
  tft.setTextDatum(TL_DATUM);
  tft.setTextFont(svxSmallFont);
  tft.setTextColor(theme.subtext, theme.panel);
  tft.drawString("TG default", UX(18), UY(181));
  tft.drawString("TG monitor", UX(112), UY(181));
  tft.drawString("TG active", UX(230), UY(181));
  String defaultTgText = svxlinkDefaultTg.length() ? svxlinkDefaultTg : "-";
  String monitorTgsText = svxlinkMonitorTgs.length() ? svxlinkMonitorTgs : "-";
  String activeTgText = svxlinkActiveTg.length() ? svxlinkActiveTg : "-";
  tft.setTextFont(2);
  tft.setTextColor(theme.text, theme.panel);
  tft.drawString(defaultTgText, UX(18), UY(199));
  tft.setTextColor(theme.warn, theme.panel);
  drawScrollingTextInCurrentFont(monitorTgsText, UX(112), UY(199), UW(108));
  tft.setTextColor(theme.accent, theme.panel);
  tft.drawString(activeTgText, UX(230), UY(199));

  drawFooter();
}

void drawSvxlinkHeardPage() {
  drawTopTabs();
  const uint8_t svxSmallFont = svxlinkSmallTextFont();
  normalizeSvxlinkHeardBrowseState();

  fillSoftPanel(UX(6), UY(36), UW(308), UH(184), theme.panel, theme.border, 12);
  tft.setTextDatum(TL_DATUM);
  tft.setTextFont(2);
  tft.setTextColor(theme.accent, theme.panel);
  tft.drawString("SVXLINK HEARD", UX(16), UY(46));

  tft.setTextFont(svxSmallFont);
  tft.setTextColor(theme.subtext, theme.panel);
  String sub = svxlinkReflectorStatus.length() ? ("Reflector: " + svxlinkReflectorStatus) : "Tap rows for details";
  tft.drawString(fitTextInCurrentFont(sub, UW(286)), UX(16), UY(64));

  int pageCount = heardCount > 0 ? ((heardCount + LAST_HEARD_ROWS_PER_PAGE - 1) / LAST_HEARD_ROWS_PER_PAGE) : 0;
  int pageStart = lastHeardPageIndex * LAST_HEARD_ROWS_PER_PAGE;
  int rows = max(0, min((int)LAST_HEARD_ROWS_PER_PAGE, heardCount - pageStart));

  const int navY = UY(76);
  fillSoftPanel(UX(14), navY, UW(24), UH(20), theme.panel2, theme.border, 6);
  fillSoftPanel(UX(44), navY, UW(170), UH(20), theme.panel2, theme.border, 6);
  fillSoftPanel(UX(220), navY, UW(56), UH(20), theme.panel2, theme.border, 6);
  fillSoftPanel(UX(282), navY, UW(24), UH(20), theme.panel2, theme.border, 6);

  tft.setTextDatum(MC_DATUM);
  tft.setTextFont(2);
  tft.setTextColor(lastHeardPageIndex > 0 ? theme.text : theme.subtext, theme.panel2);
  tft.drawString("<", UX(26), navY + UH(10));
  tft.setTextColor(theme.warn, theme.panel2);
  String statusText = svxlinkReflectorStatus.length() ? svxlinkReflectorStatus : String("SVXLINK");
  tft.drawString(clipWithTilde(statusText, 22), UX(129), navY + UH(10));
  tft.setTextColor(theme.subtext, theme.panel2);
  String pageText = heardCount > 0 ? (String(lastHeardPageIndex + 1) + "/" + String(max(1, pageCount))) : String("--");
  tft.drawString(pageText, UX(248), navY + UH(10));
  tft.setTextColor((lastHeardPageIndex + 1) < pageCount ? theme.text : theme.subtext, theme.panel2);
  tft.drawString(">", UX(294), navY + UH(10));

  int y = UY(104);
  for (int row = 0; row < rows; row++) {
    HeardRecord& r = heardList[pageStart + row];
    uint16_t lineBg = (row % 2 == 0) ? theme.panel2 : mix565(theme.panel2, theme.bg, 0.18f);
    fillSoftPanel(UX(14), y, UW(292), UH(24), lineBg, theme.border, 6);

    tft.setTextDatum(TL_DATUM);
    tft.setTextFont(2);
    tft.setTextColor(theme.accent, lineBg);
    tft.drawString(clipWithTilde(normalizeHamCallsign(r.callsign), 9), UX(20), y + UY(5));
    tft.setTextColor(theme.warn, lineBg);
    drawScrollingTextInCurrentFont(resolveTargetDisplay(r), UX(98), y + UY(5), UW(132));
    tft.setTextColor(theme.subtext, lineBg);
    String timeText = r.timeUtc.length() > 11 ? r.timeUtc.substring(11) : r.timeUtc;
    tft.drawString(clipWithTilde(timeText, 8), UX(238), y + UY(5));
    y += UH(28);
  }

  if (heardCount == 0) {
    tft.setTextDatum(TL_DATUM);
    tft.setTextColor(theme.subtext, theme.panel);
    tft.setTextFont(2);
    tft.drawString(fitTextInCurrentFont("No SVXLink traffic yet", UW(286)), UX(18), UY(118));
  }

  drawFooter();
}

String aprsShortTime(const String& text) {
  String t = trimSafe(text);
  if (!t.length()) return "-";
  int space = t.indexOf(' ');
  if (space >= 0 && space + 1 < (int)t.length()) return t.substring(space + 1, min((int)t.length(), space + 6));
  if (t.length() > 5) return t.substring(0, 5);
  return t;
}

String aprsNearbyDetail(const AprsNearbyRecord& rec) {
  String detail = firstNonEmpty(rec.comment, rec.status, rec.path, String("APRS"));
  detail.trim();
  return detail.length() ? detail : String("APRS");
}

void drawAprsRadarCompass(int x, int y, int w, int h, float centerLat, float centerLng) {
  const uint8_t smallFont = aprsSmallTextFont();
  const int cx = x + w / 2;
  const int cy = y + h / 2;
  const int pad = max(max(UW(10), UH(10)), 8);
  int radius = min(w, h) / 2 - pad;
  if (radius < 12) return;

  const uint16_t gridColor = mix565(theme.border, theme.accent, 0.20f);
  const uint16_t ringColor = mix565(theme.border, theme.accent, 0.35f);

  tft.drawCircle(cx, cy, radius, ringColor);
  tft.drawCircle(cx, cy, max(4, radius / 2), gridColor);
  tft.drawFastHLine(cx - radius, cy, radius * 2, gridColor);
  tft.drawFastVLine(cx, cy - radius, radius * 2, gridColor);

  tft.setTextDatum(MC_DATUM);
  tft.setTextFont(smallFont);
  tft.setTextColor(theme.accent, theme.panel2);
  tft.drawString("N", cx, cy - radius - max(5, UH(6)));
  tft.setTextColor(theme.subtext, theme.panel2);
  tft.drawString("S", cx, cy + radius + max(3, UH(5)));
  tft.drawString("W", cx - radius - max(6, UW(7)), cy);
  tft.drawString("E", cx + radius + max(6, UW(7)), cy);

  tft.fillCircle(cx, cy, max(2, UR(3)), theme.warn);
  tft.drawCircle(cx, cy, max(4, UR(5)), theme.border);

  float rangeKm = (float)cfg.aprsRangeKm;
  if (rangeKm < 1.0f) rangeKm = 1.0f;

  const float degToRad = 0.017453292519943295f;
  const uint8_t dots = min((uint8_t)APRS_NEARBY_MAX, aprsState.nearbyCount);
  for (uint8_t i = 0; i < dots; ++i) {
    const AprsNearbyRecord& rec = aprsState.nearby[i];
    if (!rec.valid || rec.distanceKm > rangeKm) continue;

    float bearing = aprsBearingDeg(centerLat, centerLng, rec.lat, rec.lng);
    float rr = rec.distanceKm / rangeKm;
    if (rr < 0.0f) rr = 0.0f;
    if (rr > 1.0f) rr = 1.0f;

    int px = cx + (int)lroundf(sinf(bearing * degToRad) * rr * (float)radius);
    int py = cy - (int)lroundf(cosf(bearing * degToRad) * rr * (float)radius);
    int dotR = max(2, UR(i == 0 ? 4 : 3));
    bool primary = aprsState.valid && rec.callsign == aprsState.callsign;
    uint16_t dotColor = primary ? theme.good : (i < 3 ? theme.accent : theme.warn);

    tft.fillCircle(px, py, dotR + 1, theme.bg);
    tft.fillCircle(px, py, dotR, dotColor);
    if (primary) tft.drawCircle(px, py, dotR + max(2, UR(2)), theme.good);
  }

  tft.setTextDatum(TL_DATUM);
}

void drawAprsRadarList(int x, int y, int w, int h, float centerLat, float centerLng) {
  const uint8_t smallFont = aprsSmallTextFont();
  const bool largeAprsRadarText = (max(SCREEN_W, SCREEN_H) >= 800 && min(SCREEN_W, SCREEN_H) >= 480);
  fillSoftPanel(x, y, w, h, theme.panel2, theme.border, 9);
  tft.setTextDatum(TL_DATUM);
  tft.setTextFont(smallFont);
  tft.setTextColor(theme.accent, theme.panel2);
  tft.drawString("NEAREST", x + UW(8), y + UH(7));

  tft.setTextColor(theme.subtext, theme.panel2);
  String countText = String(aprsState.nearbyCount) + "/" + String(cfg.aprsRangeKm) + "km";
  tft.setTextDatum(TR_DATUM);
  tft.drawString(countText, x + w - UW(8), y + UH(7));
  tft.setTextDatum(TL_DATUM);

  int rowY = y + UH(25);
  const int rowGap = max(2, UH(3));
  int rowH = max(20, UH(22));
  int rowsFit = (h - UH(28)) / (rowH + rowGap);
  if (rowsFit < 1) rowsFit = 1;
  int rows = min(min(rowsFit, 4), (int)aprsState.nearbyCount);

  for (int row = 0; row < rows; ++row) {
    const AprsNearbyRecord& r = aprsState.nearby[row];
    uint16_t rowFill = (row % 2 == 0) ? mix565(theme.panel2, theme.accent, 0.06f) : mix565(theme.panel2, theme.bg, 0.18f);
    fillSoftPanel(x + UW(5), rowY, w - UW(10), rowH, rowFill, theme.border, 6);

    float bearing = aprsBearingDeg(centerLat, centerLng, r.lat, r.lng);
    String meta = String(r.distanceKm, r.distanceKm < 10.0f ? 1 : 0) + "km " + aprsCompassPoint(bearing);
    if (r.speedValid && r.speedKmh >= 1.0f) meta += " " + String(r.speedKmh, 0) + "k";

    const int callsignY = rowY + UH(3) + (largeAprsRadarText ? 6 : 0);

    tft.setTextDatum(TL_DATUM);
    tft.setTextFont(2);
    tft.setTextColor((aprsState.valid && r.callsign == aprsState.callsign) ? theme.good : theme.accent, rowFill);
    tft.drawString(fitTextInCurrentFont(r.callsign, max(30, w - UW(78))), x + UW(11), callsignY);

    tft.setTextDatum(TR_DATUM);
    tft.setTextFont(smallFont);
    tft.setTextColor(theme.warn, rowFill);
    tft.drawString(fitTextInCurrentFont(meta, max(22, UW(66))), x + w - UW(11), rowY + UH(5));
    tft.setTextDatum(TL_DATUM);

    rowY += rowH + rowGap;
  }

}

void drawAprsHeardPage() {
  drawTopTabs();
  const uint8_t smallFont = aprsSmallTextFont();

  fillSoftPanel(UX(6), UY(36), UW(308), UH(184), theme.panel, theme.border, 12);

  tft.setTextDatum(TL_DATUM);
  tft.setTextFont(2);
  tft.setTextColor(theme.accent, theme.panel);
  tft.drawString("APRS AREA RADAR", UX(16), UY(46));

  tft.setTextFont(smallFont);
  tft.setTextColor(theme.subtext, theme.panel);
  String areaLine = String("Radius ") + String(cfg.aprsRangeKm) + " km / center " + aprsAreaCenterLabel();
  tft.drawString(fitTextInCurrentFont(areaLine, UW(286)), UX(16), UY(64));

  if (!aprsFeatureEnabled()) {
    tft.setTextFont(2);
    tft.setTextColor(theme.warn, theme.panel);
    tft.drawString("Enable APRS in Web UI", UX(18), UY(102));
    drawFooter();
    return;
  }

  if (aprsState.fetchInProgress) {
    tft.setTextFont(2);
    tft.setTextColor(theme.subtext, theme.panel);
    tft.drawString("Fetching APRS area data...", UX(18), UY(102));
    drawFooter();
    return;
  }

  if (!aprsState.nearbyValid || aprsState.nearbyCount == 0) {
    tft.setTextFont(2);
    tft.setTextColor(theme.warn, theme.panel);
    String msg = aprsState.nearbyError.length() ? aprsState.nearbyError : String("No APRS stations in range yet");
    tft.drawString(fitTextInCurrentFont(msg, UW(276)), UX(18), UY(98));
    tft.setTextFont(smallFont);
    tft.setTextColor(theme.subtext, theme.panel);
    tft.drawString(fitTextInCurrentFont(String("Open APRS LIVE or tap refresh after heard calls appear"), UW(276)), UX(18), UY(122));
    drawFooter();
    return;
  }

  float centerLat = 0.0f;
  float centerLng = 0.0f;
  if (!aprsConfiguredAreaCenter(centerLat, centerLng)) {
    tft.setTextFont(2);
    tft.setTextColor(theme.warn, theme.panel);
    tft.drawString("APRS area center not set", UX(18), UY(98));
    tft.setTextFont(smallFont);
    tft.setTextColor(theme.subtext, theme.panel);
    tft.drawString(fitTextInCurrentFont(String("Set APRS center or weather lat/lon in Web UI"), UW(276)), UX(18), UY(122));
    drawFooter();
    return;
  }

  const int contentX = UX(14);
  const int contentY = UY(82);
  const int contentW = UW(292);
  const int contentH = UH(132);
  int radarSize = min(contentH, UW(132));
  if (radarSize < UH(92)) radarSize = min(contentH, UW(116));
  const int radarX = contentX;
  const int radarY = contentY + max(0, (contentH - radarSize) / 2);
  const int listGap = UW(8);
  const int listX = radarX + radarSize + listGap;
  const int listW = max(UW(92), contentX + contentW - listX);

  fillSoftPanel(radarX, radarY, radarSize, radarSize, theme.panel2, mix565(theme.border, theme.accent, 0.32f), 10);
  drawAprsRadarCompass(radarX, radarY, radarSize, radarSize, centerLat, centerLng);
  drawAprsRadarList(listX, contentY, listW, contentH, centerLat, centerLng);


  drawFooter();
}

void drawAprsLivePage() {
  drawTopTabs();
  const uint8_t smallFont = aprsSmallTextFont();

  fillSoftPanel(UX(8), UY(36), UW(304), UH(184), theme.panel, theme.border, 12);
  tft.setTextDatum(TL_DATUM);
  tft.setTextFont(2);
  tft.setTextColor(theme.accent, theme.panel);
  tft.drawString("APRS LOCATION", UX(18), UY(46));

  fillSoftPanel(UX(222), UY(48), UW(78), UH(22), theme.panel2, theme.border, 7);
  tft.setTextDatum(MC_DATUM);
  tft.setTextFont(smallFont);
  tft.setTextColor(theme.text, theme.panel2);
  tft.drawString("REFRESH", UX(261), UY(59));
  tft.setTextDatum(TL_DATUM);

  tft.setTextFont(smallFont);
  tft.setTextColor(theme.subtext, theme.panel);
  String aprsSourceLine = String("Data source: aprs.fi / ") + String(cfg.aprsRangeKm) + "km area";
  if (aprsState.nearbyValid) aprsSourceLine += " / " + String(aprsState.nearbyCount) + " heard";
  tft.drawString(fitTextInCurrentFont(aprsSourceLine, UW(196)), UX(18), UY(65));

  if (!aprsFeatureEnabled()) {
    tft.setTextFont(2);
    tft.setTextColor(theme.warn, theme.panel);
    tft.drawString("Enable APRS in Web UI", UX(18), UY(96));
    tft.setTextFont(smallFont);
    tft.setTextColor(theme.subtext, theme.panel);
    tft.drawString("Application > APRS", UX(18), UY(116));
    drawFooter();
    return;
  }

  String lookupCall = aprsLookupCallsign();
  if (!lookupCall.length()) lookupCall = "WAITING";
  bool hasDataForCall = aprsState.valid && aprsState.callsign.length() && (aprsState.sourceCallsign == lookupCall || aprsState.callsign == lookupCall);
  bool primaryOutsideArea = false;
  float primaryDistanceKm = 0.0f;
  if (hasDataForCall) {
    float centerLat = 0.0f;
    float centerLng = 0.0f;
    if (aprsConfiguredAreaCenter(centerLat, centerLng)) {
      primaryDistanceKm = aprsDistanceKm(centerLat, centerLng, aprsState.lat, aprsState.lng);
      if (primaryDistanceKm > (float)cfg.aprsRangeKm) {
        primaryOutsideArea = true;
        hasDataForCall = false;
      }
    }
  }

  const int aprsBoxX = UX(16);
  const int aprsBoxY = UY(82);
  const int aprsBoxW = UW(288);
  const int aprsBoxH = UH(42);
  fillSoftPanel(aprsBoxX, aprsBoxY, aprsBoxW, aprsBoxH, theme.panel2, hasDataForCall ? theme.good : theme.warn, 10);

  tft.setTextFont(4);
  tft.setTextColor(hasDataForCall ? theme.good : theme.warn, theme.panel2);
  String shownAprsCall = hasDataForCall ? clipWithTilde(aprsState.callsign, 10) : clipWithTilde(lookupCall, 10);
  const int aprsCenterY = aprsBoxY + aprsBoxH / 2;

  if (hasDataForCall) {
    const int iconW = 32;
    const int iconH = 32;
    const int iconGap = UW(10);
    int callW = tft.textWidth(shownAprsCall);
    int groupW = iconW + iconGap + callW;
    int groupX = aprsBoxX + (aprsBoxW - groupW) / 2;
    if (groupX < aprsBoxX + UX(6)) groupX = aprsBoxX + UX(6);
    int aprsIconX = groupX;
    int aprsIconY = aprsBoxY + (aprsBoxH - iconH) / 2;
    drawAprsIcon(aprsState.symbol, aprsIconX, aprsIconY, theme.panel2);

    tft.setTextDatum(ML_DATUM);
    tft.drawString(shownAprsCall, aprsIconX + iconW + iconGap, aprsCenterY);
  } else {
    tft.setTextDatum(MC_DATUM);
    tft.drawString(shownAprsCall, aprsBoxX + aprsBoxW / 2, aprsCenterY);
  }
  tft.setTextDatum(TL_DATUM);

  if (hasDataForCall) {
    String coord = String(aprsState.lat, 5) + ", " + String(aprsState.lng, 5);
    drawInfoRow(UX(16), UY(132), UW(288), "COORD", coord, theme.panel, theme.panel2, theme.accent, theme.text);

    String moveSpeed = aprsState.speedValid ? (String(aprsState.speedKmh, 0) + " Km/h") : String("-");
    String moveCourse = aprsState.courseValid ? (String(aprsState.courseDeg) + " deg") : String("-");
    String moveAlt = aprsState.altitudeValid ? (String(aprsState.altitudeM, 0) + " m") : String("-");
    String move = moveSpeed + " / " + moveCourse + " / ALT: " + moveAlt;
    drawInfoRowSized(UX(16), UY(156), UW(288), UW(50), "MOVE", move, theme.panel, theme.panel2, theme.warn, theme.text);

    String detail = firstNonEmpty(aprsState.comment, aprsState.status, aprsState.path, "No APRS comment");
    fillSoftPanel(UX(16), UY(182), UW(288), UH(36), theme.panel2, theme.border, 8);
    tft.setTextDatum(TL_DATUM);
    tft.setTextFont(smallFont);
    tft.setTextColor(theme.accent, theme.panel2);
    tft.drawString("COMMENT", UX(24), UY(188));
    tft.setTextFont(2);
    tft.setTextColor(theme.text, theme.panel2);
    drawWrappedTextInCurrentFont(detail, UX(80), UY(185), UW(216), 2, UH(15));
  } else {
    tft.setTextFont(2);
    tft.setTextColor(theme.subtext, theme.panel);
    if (primaryOutsideArea) {
      tft.drawString("Station outside APRS area", UX(18), UY(140));
      tft.setTextFont(smallFont);
      tft.setTextColor(theme.subtext, theme.panel);
      tft.drawString(fitTextInCurrentFont(String("Distance ") + String(primaryDistanceKm, 0) + " km / limit " + String(cfg.aprsRangeKm) + " km", UW(276)), UX(18), UY(162));
    } else {
      tft.drawString(aprsState.fetchInProgress ? "Fetching APRS.fi ..." : "Waiting for next APRS poll", UX(18), UY(140));
    }
    if (!primaryOutsideArea && aprsState.error.length()) {
      tft.setTextFont(smallFont);
      tft.setTextColor(theme.bad, theme.panel);
      tft.drawString(fitTextInCurrentFont(aprsState.error, UW(276)), UX(18), UY(164));
    }
  }

  drawFooter();
}


uint8_t adsbSmallTextFont() {
  return watchUiHintFont();
}

String adsbLastUpdatedText() {
  if (adsbState.fetchInProgress) return "Fetching...";
  if (adsbState.lastSuccessMillis) return formatMillisAgoBrief(adsbState.lastSuccessMillis);
  if (adsbState.lastAttemptMillis) return adsbState.lastHttpCode ? (String("HTTP ") + String(adsbState.lastHttpCode)) : String("Failed");
  return "Waiting";
}

String adsbAltitudeText(const AdsbAircraftRecord& r) {
  if (!r.altitudeValid) return "ALT -";
  if (r.altitudeFt <= 0) return "GROUND";
  return String(r.altitudeFt) + "ft";
}

String adsbSpeedText(const AdsbAircraftRecord& r) {
  if (!r.speedValid) return "SPD -";
  return String(r.speedKt, 0) + "kt";
}

void drawAdsbAircraftGlyph(int cx, int cy, int size, float headingDeg, uint16_t color, uint16_t bg) {
  size = max(4, size);
  const float rad = headingDeg * 0.017453292519943295f;
  const int noseX = cx + (int)lroundf(sinf(rad) * size);
  const int noseY = cy - (int)lroundf(cosf(rad) * size);
  const int tailX = cx - (int)lroundf(sinf(rad) * size * 0.65f);
  const int tailY = cy + (int)lroundf(cosf(rad) * size * 0.65f);
  const int wingX1 = cx + (int)lroundf(cosf(rad) * size * 0.65f);
  const int wingY1 = cy + (int)lroundf(sinf(rad) * size * 0.65f);
  const int wingX2 = cx - (int)lroundf(cosf(rad) * size * 0.65f);
  const int wingY2 = cy - (int)lroundf(sinf(rad) * size * 0.65f);
  tft.fillCircle(cx, cy, max(2, size / 2), bg);
  tft.drawLine(tailX, tailY, noseX, noseY, color);
  tft.drawLine(wingX1, wingY1, wingX2, wingY2, color);
  tft.fillCircle(noseX, noseY, max(1, size / 4), color);
}

void drawAdsbMetricCard(int x, int y, int w, int h, const String& label, const String& value, uint16_t valueColor) {
  const uint8_t smallFont = adsbSmallTextFont();
  fillSoftPanel(x, y, w, h, theme.panel2, theme.border, 9);
  tft.setTextDatum(MC_DATUM);
  tft.setTextFont(smallFont);
  tft.setTextColor(theme.subtext, theme.panel2);
  tft.drawString(fitTextInCurrentFont(label, w - UW(10)), x + w / 2, y + UH(12));
  tft.setTextFont(2);
  tft.setTextColor(valueColor, theme.panel2);
  tft.drawString(fitTextInCurrentFont(value, w - UW(10)), x + w / 2, y + h - UH(15));
  tft.setTextDatum(TL_DATUM);
}

void drawAdsbRadarCompass(int x, int y, int w, int h, float centerLat, float centerLon) {
  const uint8_t smallFont = adsbSmallTextFont();
  const int cx = x + w / 2;
  const int cy = y + h / 2;
  const int pad = max(max(UW(10), UH(10)), 8);
  int radius = min(w, h) / 2 - pad;
  if (radius < 12) return;

  const uint16_t gridColor = mix565(theme.border, theme.accent, 0.20f);
  const uint16_t ringColor = mix565(theme.border, theme.accent, 0.35f);
  tft.drawCircle(cx, cy, radius, ringColor);
  tft.drawCircle(cx, cy, max(4, radius * 2 / 3), gridColor);
  tft.drawCircle(cx, cy, max(4, radius / 3), gridColor);
  tft.drawFastHLine(cx - radius, cy, radius * 2, gridColor);
  tft.drawFastVLine(cx, cy - radius, radius * 2, gridColor);

  tft.setTextDatum(MC_DATUM);
  tft.setTextFont(smallFont);
  tft.setTextColor(theme.accent, theme.panel2);
  tft.drawString("N", cx, cy - radius - max(5, UH(6)));
  tft.setTextColor(theme.subtext, theme.panel2);
  tft.drawString("S", cx, cy + radius + max(3, UH(5)));
  tft.drawString("W", cx - radius - max(6, UW(7)), cy);
  tft.drawString("E", cx + radius + max(6, UW(7)), cy);

  tft.fillCircle(cx, cy, max(2, UR(3)), theme.warn);
  tft.drawCircle(cx, cy, max(4, UR(5)), theme.border);

  float rangeKm = (float)cfg.adsbRangeKm;
  if (rangeKm < 1.0f) rangeKm = 1.0f;
  const float degToRad = 0.017453292519943295f;

  for (uint8_t i = 0; i < adsbState.aircraftCount; ++i) {
    const AdsbAircraftRecord& rec = adsbState.aircraft[i];
    if (!rec.valid || rec.distanceKm > rangeKm) continue;
    float bearing = aprsBearingDeg(centerLat, centerLon, rec.lat, rec.lon);
    float rr = rec.distanceKm / rangeKm;
    rr = constrain(rr, 0.0f, 1.0f);
    int px = cx + (int)lroundf(sinf(bearing * degToRad) * rr * (float)radius);
    int py = cy - (int)lroundf(cosf(bearing * degToRad) * rr * (float)radius);
    uint16_t planeColor = (i == 0) ? theme.good : (i < 4 ? theme.accent : theme.warn);
    drawAdsbAircraftGlyph(px, py, max(4, UR(i == 0 ? 6 : 5)), rec.trackValid ? rec.trackDeg : bearing, planeColor, theme.panel2);
  }

  tft.setTextDatum(TL_DATUM);
}

void drawAdsbAircraftList(int x, int y, int w, int h, float centerLat, float centerLon) {
  const uint8_t smallFont = adsbSmallTextFont();
  const bool largeText = (max(SCREEN_W, SCREEN_H) >= 800 && min(SCREEN_W, SCREEN_H) >= 480);
  fillSoftPanel(x, y, w, h, theme.panel2, theme.border, 9);

  tft.setTextDatum(TL_DATUM);
  tft.setTextFont(smallFont);
  tft.setTextColor(theme.accent, theme.panel2);
  tft.drawString("NEAREST", x + UW(8), y + UH(7));
  tft.setTextDatum(TR_DATUM);
  tft.setTextColor(theme.subtext, theme.panel2);
  tft.drawString(String(adsbState.aircraftCount) + "/" + String(cfg.adsbRangeKm) + "km", x + w - UW(8), y + UH(7));
  tft.setTextDatum(TL_DATUM);

  int rowY = y + UH(25);
  const int rowGap = max(2, UH(3));
  const int rowH = max(22, UH(24));
  int rowsFit = (h - UH(28)) / (rowH + rowGap);
  if (rowsFit < 1) rowsFit = 1;
  int rows = min(min(rowsFit, 4), (int)adsbState.aircraftCount);

  for (int row = 0; row < rows; ++row) {
    const AdsbAircraftRecord& r = adsbState.aircraft[row];
    uint16_t rowFill = (row % 2 == 0) ? mix565(theme.panel2, theme.accent, 0.06f) : mix565(theme.panel2, theme.bg, 0.18f);
    fillSoftPanel(x + UW(5), rowY, w - UW(10), rowH, rowFill, theme.border, 6);

    float bearing = aprsBearingDeg(centerLat, centerLon, r.lat, r.lon);
    String meta = String(r.distanceKm, r.distanceKm < 10.0f ? 1 : 0) + "km " + aprsCompassPoint(bearing);
    String detail = adsbAltitudeText(r) + " " + adsbSpeedText(r);

    const bool showRowLogo = largeText && w >= UW(130);
    bool logoDrawn = false;
    int nameX = x + UW(11);
    int nameMaxW = max(30, w - UW(78));
    if (showRowLogo) {
      const int logoBox = min(responsiveAdsbLogoSize(), max(24, rowH - max(4, UH(4))));
      const int logoX = x + UW(10);
      const int logoY = rowY + max(0, (rowH - logoBox) / 2);
      logoDrawn = drawAdsbAirlineLogo(r, logoX, logoY, logoBox, logoBox, rowFill);
      if (logoDrawn) {
        nameX = logoX + logoBox + UW(7);
        nameMaxW = max(30, x + w - UW(84) - nameX);
      }
    }

    tft.setTextDatum(TL_DATUM);
    tft.setTextFont(2);
    tft.setTextColor(row == 0 ? theme.good : theme.accent, rowFill);
    tft.drawString(fitTextInCurrentFont(adsbRecordName(r), nameMaxW), nameX, rowY + UH(3) + (largeText ? 5 : 0));

    tft.setTextDatum(TR_DATUM);
    tft.setTextFont(smallFont);
    tft.setTextColor(theme.warn, rowFill);
    tft.drawString(fitTextInCurrentFont(meta, max(22, UW(66))), x + w - UW(11), rowY + UH(4));
    tft.setTextColor(theme.subtext, rowFill);
    tft.drawString(fitTextInCurrentFont(detail, max(22, UW(92))), x + w - UW(11), rowY + rowH - UH(10));
    tft.setTextDatum(TL_DATUM);

    rowY += rowH + rowGap;
  }
}

String adsbAircraftPopupTitle(const AdsbAircraftRecord& r) {
  String name = adsbRecordName(r);
  if (!name.length()) name = trimSafe(r.hex);
  if (!name.length()) name = "Aircraft";
  return name;
}

String adsbAircraftPopupBody(const AdsbAircraftRecord& r) {
  String body;
  auto addLine = [&](const String& label, const String& value) {
    String v = trimSafe(value);
    if (!v.length()) return;
    body += label + ": " + v + "\n";
  };

  float centerLat = 0.0f;
  float centerLon = 0.0f;
  bool haveCenter = adsbConfiguredAreaCenter(centerLat, centerLon);
  String name = adsbRecordName(r);
  addLine("Aircraft", name.length() ? name : String("-"));
  addLine("Flight", trimSafe(r.flight));
  addLine("Hex", trimSafe(r.hex));
  addLine("Squawk", trimSafe(r.squawk));
  if (haveCenter) {
    String dist = String(r.distanceKm, r.distanceKm < 10.0f ? 1 : 0) + " km " + aprsCompassPoint(aprsBearingDeg(centerLat, centerLon, r.lat, r.lon));
    addLine("Distance", dist);
  } else {
    addLine("Distance", String(r.distanceKm, r.distanceKm < 10.0f ? 1 : 0) + " km");
  }
  addLine("Position", String(r.lat, 5) + ", " + String(r.lon, 5));
  addLine("Altitude", adsbAltitudeText(r));
  addLine("Speed", adsbSpeedText(r));
  if (r.trackValid) addLine("Course", String(r.trackDeg) + " deg");
  if (r.seenSec >= 0.0f) addLine("Last Seen", String(r.seenSec, r.seenSec < 10.0f ? 1 : 0) + " s ago");
  addLine("Source", "dump1090 / ADS-B");

  body.trim();
  return body.length() ? body : String("No aircraft details available.");
}

void changeAdsbInfoPopupScroll(int deltaLines) {
  adsbInfoPopupScrollLines = constrain(adsbInfoPopupScrollLines + deltaLines, 0, max(0, adsbInfoPopupMaxScrollLines));
  requestRedraw();
}

void drawAdsbInfoPopup() {
  if (selectedAdsbAircraftIndex < 0 || selectedAdsbAircraftIndex >= (int)adsbState.aircraftCount) return;
  const AdsbAircraftRecord& rec = adsbState.aircraft[selectedAdsbAircraftIndex];

  const int popupX = UX(12);
  const int popupY = UY(32);
  const int popupW = SCREEN_W - UX(24);
  const int popupH = SCREEN_H - UY(58);
  fillPanel(popupX, popupY, popupW, popupH, theme.panel2, theme.border);

  tft.setTextDatum(TL_DATUM);
  tft.setTextFont(popupTextFont());
  tft.setTextColor(theme.good, theme.panel2);
  tft.drawString("AIRCRAFT DETAILS", popupX + UW(10), popupY + UH(10));

  const int logoBox = min(max(UW(42), 36), max(40, popupW / 5));
  const int logoX = popupX + popupW - logoBox - UW(10);
  const int logoY = popupY + UH(10);
  fillPanel(logoX, logoY, logoBox, logoBox, theme.panel2, theme.border);
  const int logoPad = max(2, min(logoBox / 8, 8));
  bool logoDrawn = drawAdsbAirlineLogo(rec, logoX + logoPad, logoY + logoPad, logoBox - logoPad * 2, logoBox - logoPad * 2, theme.panel2);
  if (!logoDrawn) {
    drawAdsbAircraftGlyph(logoX + logoBox / 2, logoY + logoBox / 2, max(6, min(logoBox / 4, 11)), rec.trackValid ? rec.trackDeg : 0, theme.good, theme.panel2);
  }

  float centerLat = 0.0f;
  float centerLon = 0.0f;
  bool haveCenter = adsbConfiguredAreaCenter(centerLat, centerLon);
  String distanceText = String(rec.distanceKm, rec.distanceKm < 10.0f ? 1 : 0) + " km";
  if (haveCenter) distanceText += " " + aprsCompassPoint(aprsBearingDeg(centerLat, centerLon, rec.lat, rec.lon));
  String positionText = String(rec.lat, 4) + ", " + String(rec.lon, 4);
  String courseText = rec.trackValid ? (String(rec.trackDeg) + " deg") : String("-");
  String seenText = rec.seenSec >= 0.0f ? (String(rec.seenSec, rec.seenSec < 10.0f ? 1 : 0) + " s ago") : String("-");

  const int rowX = popupX + UW(10);
  const int firstY = popupY + UH(40);
  const int rowStep = max(UH(14), alertPopupLineHeightForFont(2));
  const int valueChars = max(10, min(30, (popupW - UW(104)) / max(6, (int)tft.textWidth("W"))));

  int yy = firstY;
  drawLabelValue(rowX, yy, "Flight:", trimSafe(rec.flight).length() ? clipWithTilde(trimSafe(rec.flight), valueChars) : "-", theme.warn, theme.text, theme.panel2); yy += rowStep;
  drawLabelValue(rowX, yy, "Name:", clipWithTilde(adsbRecordName(rec), valueChars), theme.warn, theme.text, theme.panel2); yy += rowStep;
  drawLabelValue(rowX, yy, "Hex:", trimSafe(rec.hex).length() ? trimSafe(rec.hex) : "-", theme.warn, theme.text, theme.panel2); yy += rowStep;
  drawLabelValue(rowX, yy, "Dist:", clipWithTilde(distanceText, valueChars), theme.warn, theme.good, theme.panel2); yy += rowStep;
  drawLabelValue(rowX, yy, "Alt:", clipWithTilde(adsbAltitudeText(rec), valueChars), theme.warn, theme.text, theme.panel2); yy += rowStep;
  drawLabelValue(rowX, yy, "Speed:", clipWithTilde(adsbSpeedText(rec), valueChars), theme.warn, theme.text, theme.panel2); yy += rowStep;
  if (yy + rowStep < popupY + popupH - UH(8)) { drawLabelValue(rowX, yy, "Course:", courseText, theme.warn, theme.subtext, theme.panel2); yy += rowStep; }
  if (yy + rowStep < popupY + popupH - UH(8)) { drawLabelValue(rowX, yy, "Squawk:", trimSafe(rec.squawk).length() ? trimSafe(rec.squawk) : "-", theme.warn, theme.subtext, theme.panel2); yy += rowStep; }
  if (yy + rowStep < popupY + popupH - UH(8)) { drawLabelValue(rowX, yy, "Seen:", seenText, theme.warn, theme.subtext, theme.panel2); yy += rowStep; }
  if (yy + rowStep < popupY + popupH - UH(8)) drawLabelValue(rowX, yy, "Pos:", clipWithTilde(positionText, valueChars), theme.warn, theme.subtext, theme.panel2);
}

bool tryOpenAdsbRadarAircraftPopup(int x, int y) {
  if (!adsbFeatureEnabled() || !adsbState.valid || adsbState.aircraftCount == 0) return false;

  float centerLat = 0.0f;
  float centerLon = 0.0f;
  if (!adsbConfiguredAreaCenter(centerLat, centerLon)) return false;

  const int contentX = UX(14);
  const int contentY = UY(82);
  const int contentW = UW(292);
  const int contentH = UH(132);
  int radarSize = min(contentH, UW(132));
  if (radarSize < UH(92)) radarSize = min(contentH, UW(116));
  const int radarX = contentX;
  const int listGap = UW(8);
  const int listX = radarX + radarSize + listGap;
  const int listW = max(UW(92), contentX + contentW - listX);

  int rowY = contentY + UH(25);
  const int rowGap = max(2, UH(3));
  const int rowH = max(22, UH(24));
  int rowsFit = (contentH - UH(28)) / (rowH + rowGap);
  if (rowsFit < 1) rowsFit = 1;
  int rows = min(min(rowsFit, 4), (int)adsbState.aircraftCount);

  for (int row = 0; row < rows; ++row) {
    if (pointInRect(x, y, listX + UW(5), rowY, listW - UW(10), rowH)) {
      selectedAdsbAircraftIndex = row;
      adsbInfoPopupScrollLines = 0;
      adsbInfoPopupMaxScrollLines = 0;
      adsbInfoPopupPageStepLines = 1;
      adsbInfoPopupOpen = true;
      requestRedraw();
      return true;
    }
    rowY += rowH + rowGap;
  }

  return false;
}

void drawAdsbLivePage() {
  drawTopTabs();
  const uint8_t smallFont = adsbSmallTextFont();

  fillSoftPanel(UX(8), UY(36), UW(304), UH(184), theme.panel, theme.border, 12);
  tft.setTextDatum(TL_DATUM);
  tft.setTextFont(2);
  tft.setTextColor(theme.accent, theme.panel);
  tft.drawString("ADSB TRACKER", UX(18), UY(46));

  fillSoftPanel(UX(222), UY(48), UW(78), UH(22), theme.panel2, theme.border, 7);
  tft.setTextDatum(MC_DATUM);
  tft.setTextFont(smallFont);
  tft.setTextColor(theme.text, theme.panel2);
  tft.drawString("REFRESH", UX(261), UY(59));
  tft.setTextDatum(TL_DATUM);

  tft.setTextFont(smallFont);
  tft.setTextColor(theme.subtext, theme.panel);
  String sourceLine = String("dump1090 / ") + (trimSafe(cfg.adsbHost).length() ? trimSafe(cfg.adsbHost) : String("not set")) + " / " + String(cfg.adsbRangeKm) + "km";
  tft.drawString(fitTextInCurrentFont(sourceLine, UW(196)), UX(18), UY(65));

  if (!adsbFeatureEnabled()) {
    tft.setTextFont(2);
    tft.setTextColor(theme.warn, theme.panel);
    tft.drawString("Enable ADSB in Web UI", UX(18), UY(96));
    tft.setTextFont(smallFont);
    tft.setTextColor(theme.subtext, theme.panel);
    tft.drawString("Application > ADSB", UX(18), UY(116));
    drawFooter();
    return;
  }

  float centerLat = 0.0f;
  float centerLon = 0.0f;
  if (!adsbConfiguredAreaCenter(centerLat, centerLon)) {
    tft.setTextFont(2);
    tft.setTextColor(theme.warn, theme.panel);
    tft.drawString("ADSB center not set", UX(18), UY(96));
    tft.setTextFont(smallFont);
    tft.setTextColor(theme.subtext, theme.panel);
    tft.drawString(fitTextInCurrentFont("Set ADSB center lat/lon or Weather/APRS location", UW(276)), UX(18), UY(118));
    drawFooter();
    return;
  }

  drawAdsbMetricCard(UX(16), UY(82), UW(68), UH(44), "AIR", String(adsbState.totalAircraft), theme.text);
  drawAdsbMetricCard(UX(90), UY(82), UW(68), UH(44), "POS", String(adsbState.positionAircraft), theme.text);
  drawAdsbMetricCard(UX(164), UY(82), UW(68), UH(44), "NEAR", String(adsbState.aircraftCount), theme.good);
  drawAdsbMetricCard(UX(238), UY(82), UW(66), UH(44), "UPD", adsbLastUpdatedText(), theme.warn);

  if (adsbState.fetchInProgress && adsbState.aircraftCount == 0) {
    tft.setTextFont(2);
    tft.setTextColor(theme.subtext, theme.panel);
    tft.drawString("Fetching ADSB aircraft...", UX(18), UY(148));
    drawFooter();
    return;
  }

  if (!adsbState.valid || adsbState.aircraftCount == 0) {
    tft.setTextFont(2);
    tft.setTextColor(theme.warn, theme.panel);
    String msg = adsbState.error.length() ? adsbState.error : String("No aircraft in range yet");
    tft.drawString(fitTextInCurrentFont(msg, UW(276)), UX(18), UY(146));
    tft.setTextFont(smallFont);
    tft.setTextColor(theme.subtext, theme.panel);
    tft.drawString(fitTextInCurrentFont(String("URL: ") + adsbAircraftUrl(), UW(276)), UX(18), UY(168));
    drawFooter();
    return;
  }

  const AdsbAircraftRecord& r = adsbState.aircraft[0];
  const int cardX = UX(16);
  const int cardY = UY(136);
  const int cardW = UW(288);
  const int cardH = UH(78);
  fillSoftPanel(cardX, cardY, cardW, cardH, theme.panel2, theme.border, 10);
  const int logoBox = min(responsiveAdsbLogoSize(), max(24, cardH - UH(12)));
  const int logoX = cardX + UW(8);
  const int logoY = cardY + max(0, (cardH - logoBox) / 2);
  bool logoDrawn = drawAdsbAirlineLogo(r, logoX, logoY, logoBox, logoBox, theme.panel2);
  if (!logoDrawn) {
    drawAdsbAircraftGlyph(logoX + logoBox / 2, logoY + logoBox / 2, max(6, min(logoBox / 4, 14)), r.trackValid ? r.trackDeg : 0, theme.good, theme.panel2);
  }
  const int textX = logoX + logoBox + UW(10);
  const int textW = max(UW(70), UX(196) - textX);
  tft.setTextDatum(TL_DATUM);
  tft.setTextFont(4);
  tft.setTextColor(theme.good, theme.panel2);
  tft.drawString(fitTextInCurrentFont(adsbRecordName(r), textW), textX, cardY + UH(10));
  tft.setTextFont(2);
  tft.setTextColor(theme.text, theme.panel2);
  String detail = String(r.distanceKm, r.distanceKm < 10.0f ? 1 : 0) + " km " + aprsCompassPoint(aprsBearingDeg(centerLat, centerLon, r.lat, r.lon));
  tft.drawString(fitTextInCurrentFont(detail, textW + UW(30)), textX, cardY + cardH - UH(28));
  tft.setTextDatum(TR_DATUM);
  tft.setTextFont(smallFont);
  tft.setTextColor(theme.warn, theme.panel2);
  tft.drawString(fitTextInCurrentFont(adsbAltitudeText(r), UW(94)), UX(296), UY(148));
  tft.setTextColor(theme.subtext, theme.panel2);
  String trk = r.trackValid ? (String(r.trackDeg) + "deg") : String("trk -");
  tft.drawString(fitTextInCurrentFont(adsbSpeedText(r) + " " + trk, UW(116)), UX(296), UY(174));
  tft.setTextDatum(TL_DATUM);

  drawFooter();
}

void drawAdsbHeardPage() {
  drawTopTabs();
  const uint8_t smallFont = adsbSmallTextFont();

  fillSoftPanel(UX(6), UY(36), UW(308), UH(184), theme.panel, theme.border, 12);
  tft.setTextDatum(TL_DATUM);
  tft.setTextFont(2);
  tft.setTextColor(theme.accent, theme.panel);
  tft.drawString("ADSB RADAR", UX(16), UY(46));

  fillSoftPanel(UX(222), UY(48), UW(78), UH(22), theme.panel2, theme.border, 7);
  tft.setTextDatum(MC_DATUM);
  tft.setTextFont(smallFont);
  tft.setTextColor(theme.text, theme.panel2);
  tft.drawString("REFRESH", UX(261), UY(59));
  tft.setTextDatum(TL_DATUM);

  tft.setTextFont(smallFont);
  tft.setTextColor(theme.subtext, theme.panel);
  String areaLine = String("Radius ") + String(cfg.adsbRangeKm) + " km / center " + adsbAreaCenterLabel();
  tft.drawString(fitTextInCurrentFont(areaLine, UW(196)), UX(16), UY(64));

  if (!adsbFeatureEnabled()) {
    tft.setTextFont(2);
    tft.setTextColor(theme.warn, theme.panel);
    tft.drawString("Enable ADSB in Web UI", UX(18), UY(102));
    drawFooter();
    return;
  }

  float centerLat = 0.0f;
  float centerLon = 0.0f;
  if (!adsbConfiguredAreaCenter(centerLat, centerLon)) {
    tft.setTextFont(2);
    tft.setTextColor(theme.warn, theme.panel);
    tft.drawString("ADSB area center not set", UX(18), UY(98));
    tft.setTextFont(smallFont);
    tft.setTextColor(theme.subtext, theme.panel);
    tft.drawString(fitTextInCurrentFont("Set ADSB center or Weather/APRS lat/lon in Web UI", UW(276)), UX(18), UY(122));
    drawFooter();
    return;
  }

  if (adsbState.fetchInProgress && adsbState.aircraftCount == 0) {
    tft.setTextFont(2);
    tft.setTextColor(theme.subtext, theme.panel);
    tft.drawString("Fetching ADSB aircraft...", UX(18), UY(102));
    drawFooter();
    return;
  }

  if (!adsbState.valid || adsbState.aircraftCount == 0) {
    tft.setTextFont(2);
    tft.setTextColor(theme.warn, theme.panel);
    String msg = adsbState.error.length() ? adsbState.error : String("No aircraft in range yet");
    tft.drawString(fitTextInCurrentFont(msg, UW(276)), UX(18), UY(98));
    tft.setTextFont(smallFont);
    tft.setTextColor(theme.subtext, theme.panel);
    tft.drawString(fitTextInCurrentFont(String("Updated ") + adsbLastUpdatedText(), UW(276)), UX(18), UY(122));
    drawFooter();
    return;
  }

  const int contentX = UX(14);
  const int contentY = UY(82);
  const int contentW = UW(292);
  const int contentH = UH(132);
  int radarSize = min(contentH, UW(132));
  if (radarSize < UH(92)) radarSize = min(contentH, UW(116));
  const int radarX = contentX;
  const int radarY = contentY + max(0, (contentH - radarSize) / 2);
  const int listGap = UW(8);
  const int listX = radarX + radarSize + listGap;
  const int listW = max(UW(92), contentX + contentW - listX);

  fillSoftPanel(radarX, radarY, radarSize, radarSize, theme.panel2, mix565(theme.border, theme.accent, 0.32f), 10);
  drawAdsbRadarCompass(radarX, radarY, radarSize, radarSize, centerLat, centerLon);
  drawAdsbAircraftList(listX, contentY, listW, contentH, centerLat, centerLon);

  drawFooter();
}

void alertPopupButtonRect(uint8_t index, int& x, int& y, int& w, int& h) {
  const int popupW = min(UW(300), SCREEN_W - UW(16));
  const int popupH = min(UH(198), SCREEN_H - UH(16));
  const int popupX = (SCREEN_W - popupW) / 2;
  const int popupY = (SCREEN_H - popupH) / 2;
  const int margin = UW(12);
  const int gap = UW(8);
  h = UH(28);
  w = max(UW(54), (popupW - margin * 2 - gap * 2) / 3);
  y = popupY + popupH - h - UH(10);
  x = popupX + margin + (int)index * (w + gap);
}

void alertPopupPrevButtonRect(int& x, int& y, int& w, int& h) {
  alertPopupButtonRect(0, x, y, w, h);
}

void alertPopupCloseButtonRect(int& x, int& y, int& w, int& h) {
  alertPopupButtonRect(1, x, y, w, h);
}

void alertPopupNextButtonRect(int& x, int& y, int& w, int& h) {
  alertPopupButtonRect(2, x, y, w, h);
}

void alertPopupContentBoxRect(int& x, int& y, int& w, int& h) {
  const int popupW = min(UW(300), SCREEN_W - UW(16));
  const int popupH = min(UH(198), SCREEN_H - UH(16));
  const int popupX = (SCREEN_W - popupW) / 2;
  const int popupY = (SCREEN_H - popupH) / 2;
  const int buttonH = UH(28);
  x = popupX + UW(12);
  y = popupY + UH(68);
  w = popupW - UW(24);
  h = max(UH(52), popupH - UH(68) - buttonH - UH(24));
}

String alertPopupBodyText() {
  String body;
  String sev = trimSafe(alertToastState.severity);
  if (sev.length()) body += "Severity: " + sev + ".\n";
  String detail = trimSafe(alertToastState.detail);
  if (detail.length()) body += detail;
  if (!body.length()) body = "No detailed alert text was provided by this source.";
  return body;
}

String normalizeWrappedPopupText(const String& input) {
  String value = trimSafe(input);
  value.replace("\r", "");
  value.replace("\t", " ");
  value.replace("&nbsp;", " ");
  while (value.indexOf("  ") >= 0) value.replace("  ", " ");
  while (value.indexOf("\n ") >= 0) value.replace("\n ", "\n");
  while (value.indexOf(" \n") >= 0) value.replace(" \n", "\n");
  while (value.indexOf("\n\n\n") >= 0) value.replace("\n\n\n", "\n\n");
  return trimSafe(value);
}

String nextWrappedLine(const String& text, int& pos, int maxWidth) {
  const int len = text.length();
  while (pos < len && (text.charAt(pos) == ' ' || text.charAt(pos) == '\n')) pos++;
  if (pos >= len) return "";

  String out = "";
  while (pos < len) {
    while (pos < len && text.charAt(pos) == ' ') pos++;
    if (pos >= len) break;
    if (text.charAt(pos) == '\n') {
      pos++;
      if (out.length()) break;
      continue;
    }

    int nextSpace = text.indexOf(' ', pos);
    int nextNl = text.indexOf('\n', pos);
    bool forcedBreak = false;
    int nextBreak = nextSpace;
    if (nextBreak < 0 || (nextNl >= 0 && nextNl < nextBreak)) {
      nextBreak = nextNl;
      forcedBreak = (nextNl >= 0);
    }
    if (nextBreak < 0) nextBreak = len;

    String word = text.substring(pos, nextBreak);
    String candidate = out.length() ? (out + " " + word) : word;

    if (tft.textWidth(candidate) <= maxWidth) {
      out = candidate;
      pos = nextBreak;
      if (forcedBreak) {
        pos++;
        break;
      }
      if (pos < len && text.charAt(pos) == ' ') pos++;
      continue;
    }

    if (!out.length()) {
      out = fitTextSliceInCurrentFont(word, maxWidth);
      if (!out.length()) {
        out = String(text.charAt(pos));
        pos++;
      } else {
        pos += max(1, (int)out.length());
      }
    }
    break;
  }
  return out;
}

int countWrappedLinesForCurrentFont(const String& input, int maxWidth) {
  String text = normalizeWrappedPopupText(input);
  if (!text.length()) return 1;
  int pos = 0;
  int lines = 0;
  while (pos < (int)text.length() && lines < 160) {
    String line = nextWrappedLine(text, pos, maxWidth);
    if (!line.length()) break;
    lines++;
  }
  return max(1, lines);
}

void drawWrappedTextWindowCurrentFont(const String& input, int x, int y, int maxWidth, int firstLine, int visibleLines, int lineHeight) {
  String text = normalizeWrappedPopupText(input);
  if (!text.length()) text = "-";
  int pos = 0;
  int lineNo = 0;
  int drawn = 0;
  while (pos < (int)text.length() && drawn < visibleLines && lineNo < 160) {
    String line = nextWrappedLine(text, pos, maxWidth);
    if (!line.length()) break;
    if (lineNo >= firstLine) {
      tft.drawString(line, x, y + drawn * lineHeight);
      drawn++;
    }
    lineNo++;
  }
}

void changeAlertPopupScroll(int deltaLines) {
  alertPopupScrollLines = constrain(alertPopupScrollLines + deltaLines, 0, max(0, alertPopupMaxScrollLines));
  requestRedraw();
}

int alertPopupLineHeightForFont(uint8_t font) {
  if (font >= 8) return UH(64);
  if (font >= 7) return UH(52);
  if (font >= 6) return UH(40);
  if (font >= 4) return UH(30);
  if (font >= 2) return UH(18);
  return UH(12);
}

uint8_t alertPopupBodyFont() {
  return popupTextFont();
}

uint8_t alertPopupLabelFont() {
  return popupTextFont();
}

uint8_t alertPopupValueFont() {
  return alertPopupBodyFont();
}

int alertPopupRichLineHeight() {
  return max(alertPopupLineHeightForFont(alertPopupLabelFont()), alertPopupLineHeightForFont(alertPopupValueFont())) + UH(1);
}

bool alertPopupIsKnownFieldLabel(String label) {
  label = trimSafe(label);
  label.toLowerCase();
  return label == "severity" || label == "area" || label == "event" || label == "description" ||
         label == "instruction" || label == "urgency" || label == "certainty" ||
         label == "effective" || label == "onset" || label == "expires" || label == "sender" || label == "web" ||
         label == "callsign" || label == "last heard" || label == "distance" || label == "position" ||
         label == "speed" || label == "course" || label == "altitude" || label == "message" ||
         label == "comment" || label == "status" || label == "path" || label == "source" || label == "type" ||
         label == "name" || label == "mode" || label == "dest" || label == "target" || label == "timeslot" ||
         label == "grid" || label == "country" || label == "quality" || label == "rssi" || label == "ber" ||
         label == "loss" || label == "duration" || label == "time" || label == "local" || label == "utc" ||
         label == "rx freq" || label == "tx freq" || label == "hex" || label == "flight" || label == "squawk" ||
         label == "aircraft" || label == "heading" || label == "track" || label == "seen" || label == "last seen";
}

bool alertPopupSplitFieldLine(const String& line, String& label, String& value) {
  int colon = line.indexOf(':');
  if (colon <= 0 || colon > 18) return false;
  label = trimSafe(line.substring(0, colon));
  if (!alertPopupIsKnownFieldLabel(label)) return false;
  value = trimSafe(line.substring(colon + 1));
  return true;
}

String alertPopupNextSourceLine(const String& text, int& pos) {
  if (pos >= (int)text.length()) return "";
  int next = text.indexOf('\n', pos);
  String line;
  if (next < 0) {
    line = text.substring(pos);
    pos = text.length();
  } else {
    line = text.substring(pos, next);
    pos = next + 1;
  }
  return trimSafe(line);
}

int countWrappedLinesForFont(const String& input, int maxWidth, uint8_t font) {
  tft.setTextFont(font);
  return countWrappedLinesForCurrentFont(input, maxWidth);
}

int countAlertPopupFieldValueLines(const String& value, int firstWidth, int fullWidth) {
  String text = normalizeWrappedPopupText(value);
  if (!text.length()) return 1;
  tft.setTextFont(alertPopupValueFont());
  int pos = 0;
  int lines = 0;
  while (pos < (int)text.length() && lines < 160) {
    String line = nextWrappedLine(text, pos, lines == 0 ? firstWidth : fullWidth);
    if (!line.length()) break;
    lines++;
  }
  return max(1, lines);
}

int countAlertPopupRichLines(const String& input, int maxWidth) {
  String text = normalizeWrappedPopupText(input);
  if (!text.length()) return 1;
  int pos = 0;
  int lines = 0;
  while (pos < (int)text.length() && lines < 180) {
    String sourceLine = alertPopupNextSourceLine(text, pos);
    if (!sourceLine.length()) continue;
    String label, value;
    if (alertPopupSplitFieldLine(sourceLine, label, value)) {
      tft.setTextFont(alertPopupLabelFont());
      const int labelW = tft.textWidth(label + ":") + UW(5);
      const int firstW = max(UW(24), maxWidth - labelW);
      lines += countAlertPopupFieldValueLines(value, firstW, maxWidth);
    } else {
      lines += countWrappedLinesForFont(sourceLine, maxWidth, alertPopupValueFont());
    }
  }
  return max(1, lines);
}

void drawAlertPopupRichTextWindow(const String& input, int x, int y, int maxWidth, int firstLine, int visibleLines, int lineHeight, uint16_t labelColor, uint16_t valueColor, uint16_t bgColor) {
  String text = normalizeWrappedPopupText(input);
  if (!text.length()) text = "-";

  int pos = 0;
  int lineNo = 0;
  int drawn = 0;
  while (pos < (int)text.length() && drawn < visibleLines && lineNo < 180) {
    String sourceLine = alertPopupNextSourceLine(text, pos);
    if (!sourceLine.length()) continue;

    String label, value;
    if (alertPopupSplitFieldLine(sourceLine, label, value)) {
      String labelText = label + ":";
      tft.setTextFont(alertPopupLabelFont());
      const int labelW = tft.textWidth(labelText) + UW(5);
      const int firstW = max(UW(24), maxWidth - labelW);
      String wrappedValue = normalizeWrappedPopupText(value);
      int valuePos = 0;
      int localLine = 0;
      bool emitted = false;
      while ((wrappedValue.length() && valuePos < (int)wrappedValue.length() && lineNo < 180) || (!wrappedValue.length() && !emitted)) {
        tft.setTextFont(alertPopupValueFont());
        String valueSlice = wrappedValue.length() ? nextWrappedLine(wrappedValue, valuePos, localLine == 0 ? firstW : maxWidth) : String("");
        if (wrappedValue.length() && !valueSlice.length()) break;
        if (lineNo >= firstLine && drawn < visibleLines) {
          const int yy = y + drawn * lineHeight;
          if (localLine == 0) {
            tft.setTextFont(alertPopupLabelFont());
            tft.setTextColor(labelColor, bgColor);
            tft.drawString(labelText, x, yy);
            if (valueSlice.length()) {
              tft.setTextFont(alertPopupValueFont());
              tft.setTextColor(valueColor, bgColor);
              const int valueY = yy + max(0, (alertPopupLineHeightForFont(alertPopupLabelFont()) - alertPopupLineHeightForFont(alertPopupValueFont())) / 2);
              tft.drawString(valueSlice, x + labelW, valueY);
            }
          } else {
            tft.setTextFont(alertPopupValueFont());
            tft.setTextColor(valueColor, bgColor);
            const int valueY = yy + max(0, (alertPopupLineHeightForFont(alertPopupLabelFont()) - alertPopupLineHeightForFont(alertPopupValueFont())) / 2);
            tft.drawString(valueSlice, x, valueY);
          }
          drawn++;
        }
        lineNo++;
        localLine++;
        emitted = true;
        if (!wrappedValue.length()) break;
      }
    } else {
      tft.setTextFont(alertPopupValueFont());
      String paragraph = normalizeWrappedPopupText(sourceLine);
      int paragraphPos = 0;
      while (paragraphPos < (int)paragraph.length() && lineNo < 180 && drawn < visibleLines) {
        String line = nextWrappedLine(paragraph, paragraphPos, maxWidth);
        if (!line.length()) break;
        if (lineNo >= firstLine) {
          tft.setTextFont(alertPopupValueFont());
          tft.setTextColor(valueColor, bgColor);
          const int yy = y + drawn * lineHeight + max(0, (alertPopupLineHeightForFont(alertPopupLabelFont()) - alertPopupLineHeightForFont(alertPopupValueFont())) / 2);
          tft.drawString(line, x, yy);
          drawn++;
        }
        lineNo++;
      }
    }
  }
}


bool handleAlertPopupTap(int x, int y) {
  if (!alertToastVisible()) return false;
  int px, py, pw, ph;
  int cx, cy, cw, ch;
  int nx, ny, nw, nh;
  alertPopupPrevButtonRect(px, py, pw, ph);
  alertPopupCloseButtonRect(cx, cy, cw, ch);
  alertPopupNextButtonRect(nx, ny, nw, nh);

  if (pointInRect(x, y, cx, cy, cw, ch)) {
    clearAlertToast();
    requestRedraw();
    return true;
  }
  if (pointInRect(x, y, px, py, pw, ph)) {
    if (alertPopupMaxScrollLines > 0) changeAlertPopupScroll(-max(1, alertPopupPageStepLines));
    return true;
  }
  if (pointInRect(x, y, nx, ny, nw, nh)) {
    if (alertPopupMaxScrollLines > 0) changeAlertPopupScroll(max(1, alertPopupPageStepLines));
    return true;
  }

  if (alertPopupMaxScrollLines > 0) {
    const int popupH = min(UH(198), SCREEN_H - UH(16));
    const int popupY = (SCREEN_H - popupH) / 2;
    if (y < popupY + popupH / 2) changeAlertPopupScroll(-2);
    else changeAlertPopupScroll(2);
  }
  return true;
}

void drawAlertToastOverlay() {
  if (!alertToastVisible()) return;
  const uint8_t titleFont = watchUiTitleFont();
  const int popupW = min(UW(300), SCREEN_W - UW(16));
  const int popupH = min(UH(198), SCREEN_H - UH(16));
  const int popupX = (SCREEN_W - popupW) / 2;
  const int popupY = (SCREEN_H - popupH) / 2;
  uint16_t border = theme.warn;
  String sev = trimSafe(alertToastState.severity);
  sev.toUpperCase();
  if (sev.indexOf("EXTREME") >= 0 || sev.indexOf("SEVERE") >= 0) border = theme.bad;

  fillSoftPanel(popupX, popupY, popupW, popupH, theme.panel2, border, 14);

  tft.setTextDatum(TL_DATUM);
  tft.setTextFont(titleFont);
  tft.setTextColor(border, theme.panel2);
  String source = alertToastState.source.length() ? alertToastState.source : String("ALERT");
  tft.drawString(fitTextInCurrentFont(source, popupW - UW(24)), popupX + UW(12), popupY + UH(10));

  tft.setTextFont(popupTextFont());
  tft.setTextColor(theme.text, theme.panel2);
  const int titleX = popupX + UW(12);
  const int titleY = popupY + UH(31);
  const int titleW = popupW - UW(24);
  const int titleLineH = max(UH(12), alertPopupLineHeightForFont(popupTextFont()));
  const int titleLines = max(1, min(2, (UH(34) / titleLineH) + 1));
  drawWrappedTextWindowCurrentFont(alertToastState.title, titleX, titleY, titleW, 0, titleLines, titleLineH);

  int boxX, boxY, boxW, boxH;
  alertPopupContentBoxRect(boxX, boxY, boxW, boxH);
  fillSoftPanel(boxX, boxY, boxW, boxH, theme.panel, mix565(theme.border, border, 0.28f), 8);

  const int lineH = max(UH(12), alertPopupRichLineHeight());
  const int textX = boxX + UW(8);
  const int textY = boxY + UH(7);
  const int textW = max(UW(40), boxW - UW(16));
  const int visibleLines = max(1, (boxH - UH(22)) / lineH);
  alertPopupPageStepLines = visibleLines;
  String body = alertPopupBodyText();
  int totalLines = countAlertPopupRichLines(body, textW);
  alertPopupMaxScrollLines = max(0, totalLines - visibleLines);
  alertPopupScrollLines = constrain(alertPopupScrollLines, 0, alertPopupMaxScrollLines);

  drawAlertPopupRichTextWindow(body, textX, textY, textW, alertPopupScrollLines, visibleLines, lineH, theme.text, theme.subtext, theme.panel);

  if (alertPopupMaxScrollLines > 0) {
    tft.setTextFont(popupTextFont());
    tft.setTextColor(border, theme.panel);
    const int pageNo = (alertPopupScrollLines / max(1, visibleLines)) + 1;
    const int pageCount = max(1, (totalLines + visibleLines - 1) / max(1, visibleLines));
    String posText = String(pageNo) + "/" + String(pageCount);
    tft.drawString(fitTextInCurrentFont(posText, UW(58)), boxX + UW(8), boxY + boxH - UH(14));
  }

  int px, py, pw, ph;
  int cx, cy, cw, ch;
  int nx, ny, nw, nh;
  alertPopupPrevButtonRect(px, py, pw, ph);
  alertPopupCloseButtonRect(cx, cy, cw, ch);
  alertPopupNextButtonRect(nx, ny, nw, nh);

  const bool canPrev = alertPopupScrollLines > 0;
  const bool canNext = alertPopupScrollLines < alertPopupMaxScrollLines;
  const uint16_t disabledFill = mix565(theme.panel, theme.subtext, 0.08f);
  const uint16_t activeFill = mix565(theme.panel2, border, 0.16f);

  fillSoftPanel(px, py, pw, ph, canPrev ? activeFill : disabledFill, border, 7);
  fillSoftPanel(cx, cy, cw, ch, theme.panel, border, 7);
  fillSoftPanel(nx, ny, nw, nh, canNext ? activeFill : disabledFill, border, 7);

  tft.setTextFont(popupTextFont());
  tft.setTextDatum(MC_DATUM);
  tft.setTextColor(canPrev ? theme.text : theme.subtext, canPrev ? activeFill : disabledFill);
  tft.drawString("PREV", px + pw / 2, py + ph / 2);
  tft.setTextColor(theme.text, theme.panel);
  tft.drawString("CLOSE", cx + cw / 2, cy + ch / 2);
  tft.setTextColor(canNext ? theme.text : theme.subtext, canNext ? activeFill : disabledFill);
  tft.drawString("NEXT", nx + nw / 2, ny + nh / 2);
  tft.setTextDatum(TL_DATUM);
}

void redrawScrollingTextFieldPartial(const String& value, int x, int y, int maxWidth, int clearHeight,
                                     uint8_t font, uint8_t datum, uint16_t fg, uint16_t bg) {
  if (maxWidth <= 0 || clearHeight <= 0) return;

  int clearY = y;
  if (datum == ML_DATUM || datum == MC_DATUM || datum == MR_DATUM) {
    clearY = y - clearHeight / 2;
  }

  tft.fillRect(x, clearY, maxWidth, clearHeight, bg);
  tft.setTextDatum(datum);
  tft.setTextFont(font);
  tft.setTextColor(fg, bg);
  tft.drawString(scrollingTextFrameInCurrentFont(value, maxWidth), x, y);
  tft.setTextDatum(TL_DATUM);
}

void redrawCompactScrollingValueBoxPartial(int x, int y, int w, int h,
                                           const String& value, uint16_t valueColor) {
  int valueX = x + UW(8);
  int valueW = max(UW(12), w - UW(16));
  int clearH = max(1, h - max(2, UH(4)));

  redrawScrollingTextFieldPartial(value.length() ? value : String("-"), valueX, y + h / 2,
                                  valueW, clearH, 2, ML_DATUM, valueColor, theme.panel2);
}

bool displayUsesLargeHamqslFonts() {
  return displayUsesLargeWatchUiFonts();
}

uint8_t hamqslSmallTextFont() {
  return displayUsesLargeHamqslFonts() ? 2 : 1;
}

uint8_t weatherSmallTextFont() {
  return displayUsesLargeHamqslFonts() ? 2 : 1;
}

uint8_t weatherIconUiSize() {
  return displayUsesLargeWatchUiFonts() ? 64 : 32;
}

uint8_t aprsSmallTextFont() {
  return displayUsesLargeHamqslFonts() ? 2 : 1;
}

uint8_t svxlinkSmallTextFont() {
  return displayUsesLargeHamqslFonts() ? 2 : 1;
}

uint8_t frnSmallTextFont() {
  return displayUsesLargeWatchUiFonts() ? 2 : 1;
}

void drawWeatherMetricCardSized(int x, int y, int w, int h, const String& label, const String& value, uint16_t valueColor, uint8_t labelFont) {
  uint16_t cardFill = mix565(theme.panel2, theme.accent, 0.05f);
  uint16_t cardBorder = mix565(theme.border, theme.accent, 0.22f);
  fillSoftPanel(x, y, w, h, cardFill, cardBorder, 9);
  tft.setTextDatum(TL_DATUM);
  tft.setTextFont(labelFont);
  tft.setTextColor(theme.subtext, cardFill);
  tft.drawString(fitTextInCurrentFont(label, w - UW(14)), x + UW(8), y + UH(11));

  tft.setTextFont(2);
  tft.setTextColor(valueColor, cardFill);
  tft.drawString(fitTextInCurrentFont(value.length() ? value : String("-"), w - UW(14)), x + UW(8), y + UH(26));
}

void drawWeatherMetricCard(int x, int y, int w, int h, const String& label, const String& value, uint16_t valueColor) {
  drawWeatherMetricCardSized(x, y, w, h, label, value, valueColor, weatherSmallTextFont());
}

void drawWeatherForecastListRow(int x, int y, int w, int h, uint8_t index, uint8_t labelFont) {
  if (index >= weatherState.forecastCount || index >= WEATHER_FORECAST_DAYS || !weatherState.forecast[index].valid) return;

  const WeatherForecastDay& day = weatherState.forecast[index];
  uint16_t rowFill = mix565(theme.panel2, theme.accent, 0.06f);
  uint16_t rowBorder = mix565(theme.border, theme.accent, 0.25f);
  fillSoftPanel(x, y, w, h, rowFill, rowBorder, 9);
  tft.fillRoundRect(x + UW(5), y + UH(5), max(2, w - UW(10)), max(1, UH(3)), UR(2), mix565(theme.accent, TFT_WHITE, 0.10f));

  tft.setTextDatum(TL_DATUM);

  const int dayX = x + UW(8);
  const int dayW = UW(46);
  tft.setTextFont(2);
  tft.setTextColor(theme.accent, rowFill);
  tft.drawString(fitTextInCurrentFont(day.dayLabel.length() ? day.dayLabel : String("DAY"), dayW), dayX, y + UH(8));

  const uint8_t iconSize = weatherIconUiSize();
  const int iconX = x + UW(58);
  const int iconY = y + max(UH(7), (h - (int)iconSize) / 2);
  String iconPath = weatherForecastIconPath(index, iconSize);
  if (iconPath.length()) {
    drawPngFromSD(iconPath.c_str(), iconX, iconY, iconSize, iconSize, rowFill);
    tft.drawRoundRect(x, y, w, h, UR(9), rowBorder);
    if (w > 2 && h > 2) tft.drawRoundRect(x + 1, y + 1, w - 2, h - 2, UR(9), mix565(rowFill, TFT_WHITE, 0.10f));
    tft.fillRoundRect(x + UW(5), y + UH(5), max(2, w - UW(10)), max(1, UH(3)), UR(2), mix565(theme.accent, TFT_WHITE, 0.10f));
  } else {
    tft.setTextDatum(MC_DATUM);
    tft.setTextFont(2);
    tft.setTextColor(theme.accent, rowFill);
    tft.drawString("WX", iconX + iconSize / 2, y + h / 2);
    tft.setTextDatum(TL_DATUM);
  }

  const int textX = x + UW(100);
  const int textW = max(UW(40), w - (textX - x) - UW(10));
  String range = String((int)lroundf(day.tempMinC)) + "/" + String((int)lroundf(day.tempMaxC)) + " C";
  tft.setTextFont(2);
  tft.setTextColor(theme.text, rowFill);
  tft.drawString(fitTextInCurrentFont(range, textW), textX, y + UH(10));

  String detail = weatherForecastSummaryShort(day.summary);
  if (day.popPercent > 0) detail += " " + String(day.popPercent) + "%";
  tft.setTextFont(labelFont);
  tft.setTextColor(theme.subtext, rowFill);
  tft.drawString(fitTextInCurrentFont(detail, textW), textX, y + UH(27));
}

void drawWeatherForecastCard(int x, int y, int w, int h, uint8_t index, uint8_t labelFont) {
  if (index >= weatherState.forecastCount || index >= WEATHER_FORECAST_DAYS || !weatherState.forecast[index].valid) return;

  const WeatherForecastDay& day = weatherState.forecast[index];
  uint16_t cardFill = mix565(theme.panel2, theme.accent, 0.06f);
  uint16_t cardBorder = mix565(theme.border, theme.accent, 0.25f);
  fillSoftPanel(x, y, w, h, cardFill, cardBorder, 9);

  const uint8_t iconSize = weatherIconUiSize();
  String iconPath = weatherForecastIconPath(index, iconSize);
  const int iconX = x + UW(8);
  const int iconY = y + max(UH(14), (h - (int)iconSize) / 2 + UH(6));
  if (iconPath.length()) {
    drawPngFromSD(iconPath.c_str(), iconX, iconY, iconSize, iconSize, cardFill);
    tft.drawRoundRect(x, y, w, h, UR(9), cardBorder);
    if (w > 2 && h > 2) tft.drawRoundRect(x + 1, y + 1, w - 2, h - 2, UR(9), mix565(cardFill, TFT_WHITE, 0.10f));
  } else {
    tft.setTextDatum(MC_DATUM);
    tft.setTextFont(2);
    tft.setTextColor(theme.accent, cardFill);
    tft.drawString("WX", iconX + iconSize / 2, y + h / 2);
    tft.setTextDatum(TL_DATUM);
  }

  String dayLabel = day.dayLabel.length() ? day.dayLabel : String("DAY");
  const int headerX = x + UW(6);
  const int headerY = y + UH(3);
  const int headerW = max(UW(20), w - UW(12));
  tft.fillRect(headerX, headerY, headerW, UH(13), cardFill);
  tft.setTextDatum(TL_DATUM);
  tft.setTextFont(labelFont);
  tft.setTextColor(theme.accent, cardFill);
  tft.drawString(fitTextInCurrentFont(dayLabel, headerW), headerX, headerY);

  int textX = x + UW(46);
  int textW = max(UW(24), w - UW(54));
  tft.setTextDatum(TL_DATUM);
  tft.setTextFont(2);
  tft.setTextColor(theme.text, cardFill);
  String range = String((int)lroundf(day.tempMinC)) + "/" + String((int)lroundf(day.tempMaxC)) + " C";
  tft.drawString(fitTextInCurrentFont(range, textW), textX, y + UH(18));

  tft.setTextFont(labelFont);
  tft.setTextColor(theme.subtext, cardFill);
  String detail = weatherForecastSummaryShort(day.summary);
  if (day.popPercent > 0) detail += " " + String(day.popPercent) + "%";
  tft.drawString(fitTextInCurrentFont(detail, textW), textX, y + UH(34));
}

void drawWeatherForecastRow(uint8_t labelFont) {
  const int x = UX(16);
  const int y = UY(168);
  const int totalW = UW(288);
  const int gap = UW(6);
  const int cardW = (totalW - gap * 2) / 3;
  const int cardH = UH(48);

  for (uint8_t i = 0; i < weatherState.forecastCount && i < WEATHER_FORECAST_DAYS; i++) {
    drawWeatherForecastCard(x + i * (cardW + gap), y, cardW, cardH, i, labelFont);
  }
}

void drawHamqslConditionPill(int x, int y, int w, int h, const String& label, const String& value) {
  uint16_t fill = mix565(theme.panel2, hamqslConditionColor(value), 0.08f);
  uint16_t border = mix565(theme.border, hamqslConditionColor(value), 0.35f);
  fillSoftPanel(x, y, w, h, fill, border, 7);
  tft.setTextDatum(TL_DATUM);
  tft.setTextFont(hamqslSmallTextFont());
  tft.setTextColor(theme.subtext, fill);
  tft.drawString(fitTextInCurrentFont(label, w - UW(8)), x + UW(5), y + UH(4));
  tft.setTextFont(2);
  tft.setTextColor(hamqslConditionColor(value), fill);
  tft.drawString(fitTextInCurrentFont(value.length() ? value : String("-"), w - UW(8)), x + UW(5), y + UH(16));
}


static int screenMirrorAreaX() { return 0; }
static int screenMirrorAreaY() { return UY(34); }
static int screenMirrorAreaW() { return SCREEN_W; }
static int screenMirrorAreaH() { return max(1, UY(188)); }

static int screenMirrorFrameWidth() {
#if DISPLAY_BACKEND_IS_DESKTOP
  return max(1, screenMirrorAreaW());
#else
  return max(1, (int)cfg.screenMirrorFrameWidth);
#endif
}

static int screenMirrorFrameHeight() {
#if DISPLAY_BACKEND_IS_DESKTOP
  return max(1, screenMirrorAreaH());
#else
  return max(1, (int)cfg.screenMirrorFrameHeight);
#endif
}

static WebSocketsServer* screenMirrorWs = nullptr;
static uint16_t screenMirrorWsActivePort = 0;
static uint8_t* screenMirrorJpegBuffer = nullptr;
static size_t screenMirrorJpegBufferCapacity = 0;
static size_t screenMirrorJpegBufferPos = 0;
static size_t screenMirrorExpectedJpegSize = 0;
static size_t screenMirrorReadyJpegSize = 0;
static bool screenMirrorFrameReady = false;
static bool screenMirrorFrameInProgress = false;
static bool screenMirrorIncomingRgb565 = false;
static bool screenMirrorReadyRgb565 = false;
static bool screenMirrorClientConnected = false;
static uint8_t screenMirrorClientNum = 0;
static bool screenMirrorClientNumValid = false;
static unsigned long screenMirrorLastFrameMillis = 0;
static unsigned long screenMirrorLastClientMillis = 0;
static unsigned long screenMirrorLastRequestMillis = 0;
static uint32_t screenMirrorFrameCounter = 0;
static uint32_t screenMirrorRequestCounter = 0;
static String screenMirrorLastStatus = "Waiting for PC sender";
static int screenMirrorDrawX = 0;
static int screenMirrorDrawY = 0;
static int screenMirrorDrawW = SCREEN_MIRROR_FRAME_WIDTH_DEFAULT;
static int screenMirrorDrawH = SCREEN_MIRROR_FRAME_HEIGHT_DEFAULT;

#ifndef USE_DESKTOP
static void releaseScreenMirrorScratchBufferForTraffic() {
  if (!screenMirrorJpegBuffer) return;
  free(screenMirrorJpegBuffer);
  screenMirrorJpegBuffer = nullptr;
  screenMirrorJpegBufferCapacity = 0;
  screenMirrorJpegBufferPos = 0;
  screenMirrorExpectedJpegSize = 0;
  screenMirrorReadyJpegSize = 0;
  screenMirrorFrameReady = false;
  screenMirrorFrameInProgress = false;
  Serial.printf("[TRAFFIC][TLS-RESERVE] released screen-mirror scratch; heap=%u largest=%u\n",
                (unsigned)ESP.getFreeHeap(),
                (unsigned)heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT));
}
#endif

static bool screenMirrorPageVisibleForFrameDraw() {
  if (!isCurrentWatchScreenMirror() || screensaverActive) return false;
  return currentPage == PAGE_LIVE || currentPage == PAGE_LAST;
}

static bool screenMirrorOverlayPopupOpen() {
  return detailPopupOpen || modeConfirmPopupOpen || quickActionPopupOpen ||
         watchSourcePopupOpen || aprsCommentPopupOpen || adsbInfoPopupOpen ||
         alertToastVisible();
}

static void screenMirrorRedrawOverlayPopupIfNeeded() {
  if (!screenMirrorOverlayPopupOpen()) return;

  if (detailPopupOpen && selectedHeardIndex >= 0 && selectedHeardIndex < heardCount) {
    drawDetailPopup(heardList[selectedHeardIndex]);
  }
  if (modeConfirmPopupOpen) {
    drawModeConfirmPopup();
  }
  if (quickActionPopupOpen) {
    drawQuickActionsPopup();
  }
  if (watchSourcePopupOpen) {
    drawWatchSourcePopup();
  }
  if (aprsCommentPopupOpen) {
    drawAprsCommentPopup();
  }
  if (adsbInfoPopupOpen) {
    drawAdsbInfoPopup();
  }
  if (alertToastVisible()) {
    drawAlertToastOverlay();
  }
}

static void screenMirrorComputeFrameRect(int& x, int& y, int& w, int& h) {
  int areaX = screenMirrorAreaX();
  int areaY = screenMirrorAreaY();
  int areaW = screenMirrorAreaW();
  int areaH = screenMirrorAreaH();
  w = screenMirrorFrameWidth();
  h = screenMirrorFrameHeight();
  x = areaX + max(0, (areaW - w) / 2);
  y = areaY + max(0, (areaH - h) / 2);
  if (w > areaW) x = areaX;
  if (h > areaH) y = areaY;
}

static bool screenMirrorTftOutput(int16_t x, int16_t y, uint16_t w, uint16_t h, uint16_t* bitmap) {
  const int areaX = screenMirrorAreaX();
  const int areaY = screenMirrorAreaY();
  const int areaW = screenMirrorAreaW();
  const int areaH = screenMirrorAreaH();
  if (x >= areaX + areaW || y >= areaY + areaH) return true;
  if (x + (int)w <= areaX || y + (int)h <= areaY) return true;
  uint16_t drawH = (uint16_t)min((int)h, areaY + areaH - (int)y);
  if (drawH == 0) return true;
#if DISPLAY_BACKEND == DISPLAY_BACKEND_2432S028R || DISPLAY_BACKEND_IS_GFX_COMPAT
  tft.pushImage(x, y, w, drawH, bitmap);
#endif
  return true;
}

static bool screenMirrorEnsureJpegBuffer(size_t needed, bool rgb565 = false) {
  size_t limit = (size_t)cfg.screenMirrorMaxJpegKb * 1024U;
  if (rgb565) {
    const size_t expected = (size_t)screenMirrorFrameWidth() * (size_t)screenMirrorFrameHeight() * 2U;
    if (needed != expected) return false;
    limit = expected;
  }
  if (needed == 0 || needed > limit) return false;
  if (screenMirrorJpegBuffer && screenMirrorJpegBufferCapacity >= needed) return true;
  if (screenMirrorJpegBuffer) {
    free(screenMirrorJpegBuffer);
    screenMirrorJpegBuffer = nullptr;
    screenMirrorJpegBufferCapacity = 0;
  }
#if defined(ESP32)
  screenMirrorJpegBuffer = (uint8_t*)ps_malloc(needed);
#endif
  if (!screenMirrorJpegBuffer) screenMirrorJpegBuffer = (uint8_t*)malloc(needed);
  if (!screenMirrorJpegBuffer) return false;
  screenMirrorJpegBufferCapacity = needed;
  return true;
}

static void screenMirrorDrawStatusOverlay() {
  if (!screenMirrorPageVisibleForFrameDraw()) return;
  int areaX = screenMirrorAreaX();
  int areaY = screenMirrorAreaY();
  int areaW = screenMirrorAreaW();
  int areaH = screenMirrorAreaH();
  if (screenMirrorFrameCounter > 0 && screenMirrorClientConnected) return;

  fillSoftPanel(areaX + UX(10), areaY + UY(18), areaW - UX(20), min(areaH - UY(36), UH(84)), theme.panel, screenMirrorClientConnected ? theme.good : theme.warn, 12);
  tft.setTextDatum(MC_DATUM);
  tft.setTextFont(2);
  tft.setTextColor(screenMirrorClientConnected ? theme.good : theme.warn, theme.panel);
  tft.drawString(screenMirrorClientConnected ? "Screen Mirror connected" : "Screen Mirror waiting", SCREEN_W / 2, areaY + UY(46));
  tft.setTextFont(smallFont);
  tft.setTextColor(theme.subtext, theme.panel);
  String status = screenMirrorLastStatus.length() ? screenMirrorLastStatus : String("Start the PC sender and connect to this display IP.");
  tft.drawString(fitTextInCurrentFont(status, areaW - UX(36)), SCREEN_W / 2, areaY + UY(70));
  tft.setTextDatum(TL_DATUM);
}

static bool screenMirrorSendToActiveClient(String msg) {
  if (!screenMirrorWs) return false;
  return screenMirrorWs->broadcastTXT(msg);
}

static void screenMirrorRequestNextFrame(bool force) {
  if (!screenMirrorClientConnected || !screenMirrorWs) return;
  if (screenMirrorFrameReady || screenMirrorFrameInProgress || screenMirrorExpectedJpegSize) return;
  const unsigned long now = millis();
  const unsigned long interval = (unsigned long)constrain((int)cfg.screenMirrorRefreshMs,
                                                         (int)SCREEN_MIRROR_REFRESH_MS_MIN,
                                                         (int)SCREEN_MIRROR_REFRESH_MS_MAX);
  if (!force && screenMirrorLastRequestMillis && now - screenMirrorLastRequestMillis < interval) return;
  screenMirrorLastRequestMillis = now;
  screenMirrorRequestCounter++;
#if DISPLAY_BACKEND_IS_DESKTOP
  String request = String("REQUEST_FRAME_RGB565:") + String(screenMirrorFrameWidth()) + "x" + String(screenMirrorFrameHeight());
#else
  String request = "REQUEST_FRAME";
#endif
  bool sent = screenMirrorSendToActiveClient(request);
  screenMirrorLastStatus = String(sent ? "Requested frame #" : "Request send FAILED #") + String(screenMirrorRequestCounter);
}

static void screenMirrorDecodeReadyFrame() {
  if (!screenMirrorJpegBuffer || !screenMirrorFrameReady || !screenMirrorReadyJpegSize) return;
  const size_t frameSize = screenMirrorReadyJpegSize;
  screenMirrorFrameReady = false;
  screenMirrorReadyJpegSize = 0;

  screenMirrorComputeFrameRect(screenMirrorDrawX, screenMirrorDrawY, screenMirrorDrawW, screenMirrorDrawH);
  screenMirrorLastFrameMillis = millis();
  screenMirrorFrameCounter++;

  int frameResult = 0;
  bool drawAttempted = false;
  const bool readyRgb565 = screenMirrorReadyRgb565;
  screenMirrorReadyRgb565 = false;
  if (screenMirrorPageVisibleForFrameDraw()) {
    drawAttempted = true;
#if DISPLAY_BACKEND_IS_DESKTOP
    if (!readyRgb565) {
      frameResult = -2;
    } else {
      const int fw = screenMirrorFrameWidth();
      const int fh = screenMirrorFrameHeight();
      const size_t expected = (size_t)fw * (size_t)fh * 2U;
      if (frameSize != expected) {
        frameResult = -3;
      } else {
        std::vector<uint16_t> pixels((size_t)fw * (size_t)fh);
        for (size_t i = 0; i < pixels.size(); ++i) {
          const uint8_t* src = screenMirrorJpegBuffer + i * 2U;
          pixels[i] = (uint16_t)(((uint16_t)src[0] << 8) | src[1]);
        }
        screenMirrorTftOutput((int16_t)screenMirrorDrawX, (int16_t)screenMirrorDrawY, (uint16_t)fw, (uint16_t)fh, pixels.data());
      }
    }
#else
    TJpgDec.setSwapBytes(true);
    TJpgDec.setJpgScale(1);
    TJpgDec.setCallback(screenMirrorTftOutput);
    frameResult = (int)TJpgDec.drawJpg(screenMirrorDrawX, screenMirrorDrawY, screenMirrorJpegBuffer, frameSize);
#endif
    screenMirrorRedrawOverlayPopupIfNeeded();
#if DISPLAY_BACKEND_IS_GFX_COMPAT
    tft.flush();
#endif
  }

  screenMirrorSendToActiveClient("FRAME_DONE");
  if (drawAttempted && frameResult != 0) {
    screenMirrorLastStatus = String(readyRgb565 ? "RGB565 draw failed " : "JPEG decode failed ") + String(frameResult) + " (" + String(frameSize / 1024) + " KB)";
  } else {
    screenMirrorLastStatus = "Last frame: " + String(frameSize / 1024) + " KB #" + String(screenMirrorFrameCounter);
  }
}

static void screenMirrorWsEvent(uint8_t num, int type, uint8_t* payload, size_t length) {
  switch (type) {
    case WStype_CONNECTED:
      screenMirrorClientConnected = true;
      screenMirrorClientNum = num;
      screenMirrorClientNumValid = true;
      screenMirrorLastClientMillis = millis();
      screenMirrorExpectedJpegSize = 0;
      screenMirrorJpegBufferPos = 0;
      screenMirrorFrameInProgress = false;
      screenMirrorIncomingRgb565 = false;
      screenMirrorReadyRgb565 = false;
      screenMirrorLastRequestMillis = 0;
      screenMirrorLastStatus = "PC sender connected";
      setFooterText("Screen Mirror connected", false);
      requestRedraw();
      screenMirrorRequestNextFrame(true);
      break;

    case WStype_DISCONNECTED:
      if (screenMirrorClientNumValid && num == screenMirrorClientNum) {
        screenMirrorClientConnected = false;
        screenMirrorClientNumValid = false;
      }
      screenMirrorExpectedJpegSize = 0;
      screenMirrorJpegBufferPos = 0;
      screenMirrorFrameInProgress = false;
      screenMirrorIncomingRgb565 = false;
      screenMirrorReadyRgb565 = false;
      screenMirrorLastStatus = "PC sender disconnected";
      setFooterText("Screen Mirror disconnected", false);
      requestRedraw();
      break;

    case WStype_TEXT: {
      String text((const char*)payload, length);
      const bool rgb565Header = text.startsWith("RGB565_FRAME_SIZE:");
      const bool jpegHeader = text.startsWith("JPEG_FRAME_SIZE:");
      if (rgb565Header || jpegHeader) {
        size_t sz = (size_t)text.substring(rgb565Header ? 18 : 16).toInt();
        screenMirrorExpectedJpegSize = 0;
        screenMirrorJpegBufferPos = 0;
        screenMirrorFrameInProgress = false;
        screenMirrorIncomingRgb565 = rgb565Header;
        if (screenMirrorFrameReady) {
          screenMirrorLastStatus = "Dropped frame: draw busy";
          screenMirrorSendToActiveClient("FRAME_DONE");
          return;
        }
#if !DISPLAY_BACKEND_IS_DESKTOP
        if (rgb565Header) {
          screenMirrorLastStatus = "RGB565 is desktop-only";
          screenMirrorSendToActiveClient("FRAME_DONE");
          return;
        }
#endif
        if (!screenMirrorEnsureJpegBuffer(sz, rgb565Header)) {
          screenMirrorLastStatus = rgb565Header ? "RGB565 size mismatch or no memory" : "JPEG too large or no memory";
          screenMirrorSendToActiveClient("FRAME_DONE");
          requestRedraw();
          return;
        }
        screenMirrorExpectedJpegSize = sz;
        screenMirrorFrameInProgress = true;
      }
      break;
    }

    case WStype_BIN:
      if (!screenMirrorExpectedJpegSize || !screenMirrorJpegBuffer || screenMirrorFrameReady) return;
      if (screenMirrorJpegBufferPos + length > screenMirrorExpectedJpegSize || screenMirrorJpegBufferPos + length > screenMirrorJpegBufferCapacity) {
        screenMirrorExpectedJpegSize = 0;
        screenMirrorJpegBufferPos = 0;
        screenMirrorFrameInProgress = false;
        screenMirrorLastStatus = "Frame buffer overflow";
        screenMirrorSendToActiveClient("FRAME_DONE");
        requestRedraw();
        return;
      }
      memcpy(screenMirrorJpegBuffer + screenMirrorJpegBufferPos, payload, length);
      screenMirrorJpegBufferPos += length;
      if (screenMirrorJpegBufferPos >= screenMirrorExpectedJpegSize) {
        screenMirrorReadyJpegSize = screenMirrorExpectedJpegSize;
        screenMirrorReadyRgb565 = screenMirrorIncomingRgb565;
        screenMirrorFrameReady = true;
        screenMirrorExpectedJpegSize = 0;
        screenMirrorJpegBufferPos = 0;
        screenMirrorFrameInProgress = false;
      }
      break;

    default:
      break;
  }
}

void screenMirrorBeginIfNeeded() {
  if (!screenMirrorFeatureEnabled()) return;
  if (screenMirrorWs && screenMirrorWsActivePort == cfg.screenMirrorPort) return;
  screenMirrorStop();
  screenMirrorWs = new WebSocketsServer(cfg.screenMirrorPort);
  if (!screenMirrorWs) {
    screenMirrorLastStatus = "WebSocket allocation failed";
    return;
  }
  screenMirrorWsActivePort = cfg.screenMirrorPort;
#if DISPLAY_BACKEND_IS_DESKTOP
  screenMirrorWs->onEvent(screenMirrorWsEvent);
  screenMirrorWs->begin();
  if (!screenMirrorWs->isRunning()) {
    delete screenMirrorWs;
    screenMirrorWs = nullptr;
    screenMirrorWsActivePort = 0;
    screenMirrorLastStatus = "Could not listen on port " + String(cfg.screenMirrorPort);
    return;
  }
#else
  screenMirrorWs->begin();
  screenMirrorWs->onEvent(screenMirrorWsEvent);
#endif
  screenMirrorLastStatus = "Listening on port " + String(cfg.screenMirrorPort);
}

void screenMirrorStop() {
  if (screenMirrorWs) {
    screenMirrorWs->close();
    delete screenMirrorWs;
    screenMirrorWs = nullptr;
  }
  screenMirrorWsActivePort = 0;
  screenMirrorClientConnected = false;
  screenMirrorClientNumValid = false;
  screenMirrorExpectedJpegSize = 0;
  screenMirrorJpegBufferPos = 0;
  screenMirrorFrameReady = false;
  screenMirrorReadyJpegSize = 0;
  screenMirrorFrameInProgress = false;
  screenMirrorIncomingRgb565 = false;
  screenMirrorReadyRgb565 = false;
  screenMirrorLastStatus = "Screen Mirror stopped";
}

void screenMirrorService() {
  if (!screenMirrorFeatureEnabled()) return;
  screenMirrorBeginIfNeeded();
  if (screenMirrorWs) screenMirrorWs->loop();
  if (screenMirrorFrameReady) screenMirrorDecodeReadyFrame();
  if (isCurrentWatchScreenMirror() && !screensaverActive) screenMirrorRequestNextFrame(false);
}

bool screenMirrorHandleTouch(int x, int y) {
  if (!screenMirrorFeatureEnabled() || !screenMirrorWs) return false;
  int fx, fy, fw, fh;
  screenMirrorComputeFrameRect(fx, fy, fw, fh);
  int visibleX = max(fx, screenMirrorAreaX());
  int visibleY = max(fy, screenMirrorAreaY());
  int visibleW = min(fx + fw, screenMirrorAreaX() + screenMirrorAreaW()) - visibleX;
  int visibleH = min(fy + fh, screenMirrorAreaY() + screenMirrorAreaH()) - visibleY;
  if (visibleW <= 0 || visibleH <= 0) return false;
  if (!pointInRect(x, y, visibleX, visibleY, visibleW, visibleH)) return false;

  int tx = constrain(x - fx, 0, screenMirrorFrameWidth() - 1);
  int ty = constrain(y - fy, 0, screenMirrorFrameHeight() - 1);
  screenMirrorWs->broadcastTXT("TOUCH:" + String(tx) + "," + String(ty));
  screenMirrorLastStatus = "Touch sent: " + String(tx) + "," + String(ty);
  setFooterText(screenMirrorLastStatus, false);
  return true;
}

void drawScreenMirrorPage() {
  drawTopTabs();
  int areaX = screenMirrorAreaX();
  int areaY = screenMirrorAreaY();
  int areaW = screenMirrorAreaW();
  int areaH = screenMirrorAreaH();
  tft.fillRect(areaX, areaY, areaW, areaH, TFT_BLACK);
  tft.drawRect(areaX, areaY, areaW, areaH, theme.border);

  screenMirrorBeginIfNeeded();
  if (!screenMirrorFeatureEnabled()) {
    fillSoftPanel(areaX + UX(10), areaY + UY(22), areaW - UX(20), min(areaH - UY(44), UH(92)), theme.panel, theme.warn, 12);
    tft.setTextDatum(MC_DATUM);
    tft.setTextFont(2);
    tft.setTextColor(theme.warn, theme.panel);
    tft.drawString("Screen Mirror disabled", SCREEN_W / 2, areaY + UY(52));
    tft.setTextFont(smallFont);
    tft.setTextColor(theme.subtext, theme.panel);
    tft.drawString(fitTextInCurrentFont("Enable it in Web UI > Application > Screen Mirror.", areaW - UX(36)), SCREEN_W / 2, areaY + UY(78));
    tft.setTextDatum(TL_DATUM);
  } else {
    screenMirrorDrawStatusOverlay();
  }

  drawFooter();
}

void drawHamqslLivePage() {
  drawTopTabs();
  const uint8_t smallFont = hamqslSmallTextFont();

  const int pageX = UX(8);
  const int pageY = UY(36);
  const int pageW = UW(304);
  const int pageH = UH(184);
  uint16_t softPanel = mix565(theme.panel, theme.accent, 0.04f);
  fillSoftPanel(pageX, pageY, pageW, pageH, softPanel, theme.border, 13);

  tft.setTextDatum(TL_DATUM);
  tft.setTextFont(2);
  tft.setTextColor(theme.accent, softPanel);
  tft.drawString("HAMQSL WATCH", UX(18), UY(45));

  const int refreshX = UX(222);
  const int refreshY = UY(44);
  const int refreshW = UW(78);
  const int refreshH = UH(22);
  fillSoftPanel(refreshX, refreshY, refreshW, refreshH, mix565(theme.panel2, theme.accent, 0.10f), mix565(theme.border, theme.accent, 0.35f), 7);
  tft.setTextDatum(MC_DATUM);
  tft.setTextFont(smallFont);
  tft.setTextColor(theme.text, mix565(theme.panel2, theme.accent, 0.10f));
  tft.drawString("REFRESH", refreshX + refreshW / 2, refreshY + refreshH / 2);
  tft.setTextDatum(TL_DATUM);

  tft.setTextFont(smallFont);
  tft.setTextColor(theme.subtext, softPanel);
  String meta = hamqslConfigured() ? (String("HAMQSL/N0NBH - ") + hamqslLastUpdatedText()) : String("Configure HAMQSL in Web UI");
  tft.drawString(fitTextInCurrentFont(meta, UW(196)), UX(18), UY(64));

  if (!hamqslFeatureEnabled()) {
    fillSoftPanel(UX(16), UY(86), UW(288), UH(100), theme.panel2, mix565(theme.warn, theme.border, 0.50f), 12);
    tft.setTextDatum(MC_DATUM);
    tft.setTextFont(4);
    tft.setTextColor(theme.warn, theme.panel2);
    tft.drawString("SOL", UX(160), UY(112));
    tft.setTextFont(2);
    tft.setTextColor(theme.text, theme.panel2);
    tft.drawString("HAMQSL is disabled", UX(160), UY(145));
    tft.setTextFont(smallFont);
    tft.setTextColor(theme.subtext, theme.panel2);
    tft.drawString("Enable it in Web UI > HAMQSL", UX(160), UY(166));
    tft.setTextDatum(TL_DATUM);
    drawFooter();
    return;
  }

  if (!hamqslConfigured()) {
    fillSoftPanel(UX(16), UY(82), UW(288), UH(72), theme.panel2, mix565(theme.warn, theme.border, 0.45f), 12);
    tft.setTextDatum(TL_DATUM);
    tft.setTextFont(2);
    tft.setTextColor(theme.warn, theme.panel2);
    tft.drawString("HAMQSL setup incomplete", UX(28), UY(96));
    tft.setTextFont(smallFont);
    tft.setTextColor(theme.subtext, theme.panel2);
    tft.drawString("Add the solar XML URL in Web UI.", UX(28), UY(120));
    drawInfoRowSized(UX(16), UY(170), UW(288), UW(66), "SOURCE", trimSafe(cfg.hamqslUrl).length() ? "Ready" : "Missing", softPanel, theme.panel2, theme.warn, theme.text);
    drawFooter();
    return;
  }

  if (!hamqslState.valid) {
    fillSoftPanel(UX(16), UY(82), UW(288), UH(86), theme.panel2, hamqslState.fetchInProgress ? theme.good : mix565(theme.warn, theme.border, 0.35f), 12);
    tft.setTextDatum(MC_DATUM);
    tft.setTextFont(2);
    tft.setTextColor(hamqslState.fetchInProgress ? theme.good : theme.warn, theme.panel2);
    tft.drawString(hamqslState.fetchInProgress ? "Fetching HAMQSL..." : "No HAMQSL data yet", UX(160), UY(108));
    tft.setTextFont(smallFont);
    tft.setTextColor(theme.subtext, theme.panel2);
    String msg = hamqslState.error.length() ? hamqslState.error : (hamqslState.lastHttpCode ? (String("Last HTTP: ") + String(hamqslState.lastHttpCode)) : String("Tap REFRESH or wait for auto update"));
    tft.drawString(fitTextInCurrentFont(msg, UW(250)), UX(160), UY(132));
    tft.setTextDatum(TL_DATUM);
    drawInfoRowSized(UX(16), UY(176), UW(288), UW(68), "SOURCE", "HAMQSL XML", softPanel, theme.panel2, theme.warn, theme.text);
    drawFooter();
    return;
  }

  drawWeatherMetricCardSized(UX(16), UY(76), UW(68), UH(46), "SFI", hamqslState.solarFlux, theme.text, smallFont);
  drawWeatherMetricCardSized(UX(90), UY(76), UW(68), UH(46), "SUN", hamqslState.sunspots, theme.text, smallFont);
  String ak = String("A") + (hamqslState.aIndex.length() ? hamqslState.aIndex : String("-")) + " K" + (hamqslState.kIndex.length() ? hamqslState.kIndex : String("-"));
  drawWeatherMetricCardSized(UX(164), UY(76), UW(68), UH(46), "A/K", ak, theme.text, smallFont);
  drawWeatherMetricCardSized(UX(238), UY(76), UW(66), UH(46), "NOISE", hamqslState.signalNoise.length() ? hamqslState.signalNoise : hamqslState.geomagField, hamqslConditionColor(hamqslState.signalNoise.length() ? hamqslState.signalNoise : hamqslState.geomagField), smallFont);

  fillSoftPanel(UX(16), UY(128), UW(288), UH(70), mix565(theme.panel2, theme.accent, 0.06f), mix565(theme.border, theme.accent, 0.30f), 10);
  tft.setTextDatum(TL_DATUM);
  tft.setTextFont(smallFont);
  tft.setTextColor(theme.accent, mix565(theme.panel2, theme.accent, 0.06f));
  tft.drawString("HF BAND CONDITIONS", UX(24), UY(135));
  tft.setTextColor(theme.subtext, mix565(theme.panel2, theme.accent, 0.06f));
  tft.drawString("DAY", UX(158), UY(135));
  tft.drawString("NIGHT", UX(222), UY(135));

  for (uint8_t i = 0; i < hamqslState.hfBandCount && i < 4; i++) {
    int y = UY(150) + i * UH(11);
    const HamqslBandCondition& b = hamqslState.hfBands[i];
    tft.setTextFont(smallFont);
    tft.setTextColor(theme.text, mix565(theme.panel2, theme.accent, 0.06f));
    tft.drawString(b.name, UX(24), y);
    tft.setTextColor(hamqslConditionColor(b.day), mix565(theme.panel2, theme.accent, 0.06f));
    tft.drawString(fitTextInCurrentFont(b.day.length() ? b.day : String("-"), UW(58)), UX(158), y);
    tft.setTextColor(hamqslConditionColor(b.night), mix565(theme.panel2, theme.accent, 0.06f));
    tft.drawString(fitTextInCurrentFont(b.night.length() ? b.night : String("-"), UW(58)), UX(222), y);
  }

  String lower = String("X ") + (hamqslState.xray.length() ? hamqslState.xray : String("-"));
  if (hamqslState.muf.length()) lower += "  MUF " + hamqslState.muf;
  else if (hamqslState.fof2.length()) lower += "  foF2 " + hamqslState.fof2;
  if (hamqslState.vhfConditionCount > 0) {
    const HamqslVhfCondition& v = hamqslState.vhfConditions[0];
    lower += "  " + v.name + ": " + v.condition;
  }
  tft.setTextFont(smallFont);
  tft.setTextColor(theme.subtext, softPanel);
  tft.drawString(fitTextInCurrentFont(lower, UW(286)), UX(18), UY(204));

  drawFooter();
}

void drawWeatherForecastPage() {
  drawTopTabs();
  const uint8_t smallFont = weatherSmallTextFont();

  const int pageX = UX(8);
  const int pageY = UY(36);
  const int pageW = UW(304);
  const int pageH = UH(184);
  uint16_t softPanel = mix565(theme.panel, theme.accent, 0.04f);
  fillSoftPanel(pageX, pageY, pageW, pageH, softPanel, theme.border, 13);

  tft.setTextDatum(TL_DATUM);
  tft.setTextFont(2);
  tft.setTextColor(theme.accent, softPanel);
  tft.drawString("WEATHER FORECAST", UX(18), UY(45));

  const int refreshX = UX(222);
  const int refreshY = UY(44);
  const int refreshW = UW(78);
  const int refreshH = UH(22);
  fillSoftPanel(refreshX, refreshY, refreshW, refreshH, mix565(theme.panel2, theme.accent, 0.10f), mix565(theme.border, theme.accent, 0.35f), 7);
  tft.setTextDatum(MC_DATUM);
  tft.setTextFont(smallFont);
  tft.setTextColor(theme.text, mix565(theme.panel2, theme.accent, 0.10f));
  tft.drawString("REFRESH", refreshX + refreshW / 2, refreshY + refreshH / 2);
  tft.setTextDatum(TL_DATUM);

  tft.setTextFont(smallFont);
  tft.setTextColor(theme.subtext, softPanel);
  String headerMeta = weatherConfigured() ? (String("Next days - ") + weatherLastUpdatedText()) : String("Configure OpenWeather in Web UI");
  tft.drawString(fitTextInCurrentFont(headerMeta, UW(196)), UX(18), UY(64));

  if (!weatherFeatureEnabled()) {
    fillSoftPanel(UX(16), UY(86), UW(288), UH(100), theme.panel2, mix565(theme.warn, theme.border, 0.50f), 12);
    tft.setTextDatum(MC_DATUM);
    tft.setTextFont(2);
    tft.setTextColor(theme.warn, theme.panel2);
    tft.drawString("Weather is disabled", UX(160), UY(116));
    tft.setTextFont(smallFont);
    tft.setTextColor(theme.subtext, theme.panel2);
    tft.drawString("Enable it in Web UI > Settings > Weather", UX(160), UY(144));
    tft.setTextDatum(TL_DATUM);
    drawFooter();
    return;
  }

  if (!weatherConfigured()) {
    fillSoftPanel(UX(16), UY(82), UW(288), UH(90), theme.panel2, mix565(theme.warn, theme.border, 0.45f), 12);
    tft.setTextDatum(TL_DATUM);
    tft.setTextFont(2);
    tft.setTextColor(theme.warn, theme.panel2);
    tft.drawString("Weather setup incomplete", UX(28), UY(96));
    tft.setTextFont(smallFont);
    tft.setTextColor(theme.subtext, theme.panel2);
    tft.drawString("Add latitude, longitude and API key.", UX(28), UY(122));
    tft.drawString("Forecast uses OpenWeather 5-day data.", UX(28), UY(142));
    drawFooter();
    return;
  }

  if (weatherState.forecastCount == 0) {
    fillSoftPanel(UX(16), UY(82), UW(288), UH(100), theme.panel2, weatherState.fetchInProgress ? theme.good : mix565(theme.warn, theme.border, 0.35f), 12);
    tft.setTextDatum(MC_DATUM);
    tft.setTextFont(2);
    tft.setTextColor(weatherState.fetchInProgress ? theme.good : theme.warn, theme.panel2);
    tft.drawString(weatherState.fetchInProgress ? "Fetching forecast..." : "No forecast data yet", UX(160), UY(110));
    tft.setTextFont(smallFont);
    tft.setTextColor(theme.subtext, theme.panel2);
    String msg = weatherState.forecastError.length() ? weatherState.forecastError : (weatherState.forecastLastHttpCode ? (String("Forecast HTTP: ") + String(weatherState.forecastLastHttpCode)) : String("Tap REFRESH or wait for auto update"));
    tft.drawString(fitTextInCurrentFont(msg, UW(250)), UX(160), UY(136));
    tft.setTextDatum(TL_DATUM);
    drawFooter();
    return;
  }

  const int listX = UX(16);
  const int listY = UY(78);
  const int listW = UW(288);
  const int rowH = UH(38);
  const int gap = UH(5);
  for (uint8_t i = 0; i < weatherState.forecastCount && i < WEATHER_FORECAST_DAYS; i++) {
    drawWeatherForecastListRow(listX, listY + i * (rowH + gap), listW, rowH, i, smallFont);
  }

  String lower = weatherState.valid ? (String("Current ") + String((int)lroundf(weatherState.tempC)) + " C  " + weatherDetailSummary()) : String("Forecast from OpenWeather 5-day / 3-hour data");
  tft.setTextFont(smallFont);
  tft.setTextColor(theme.subtext, softPanel);
  tft.drawString(fitTextInCurrentFont(lower, UW(286)), UX(18), UY(204));

  drawFooter();
}

void drawWeatherLivePage() {
  drawTopTabs();
  const uint8_t smallFont = weatherSmallTextFont();

  const int pageX = UX(8);
  const int pageY = UY(36);
  const int pageW = UW(304);
  const int pageH = UH(184);
  const int pageR = 13;
  uint16_t softPanel = mix565(theme.panel, theme.accent, 0.04f);
  fillSoftPanel(pageX, pageY, pageW, pageH, softPanel, theme.border, pageR);

  tft.setTextDatum(TL_DATUM);
  tft.setTextFont(2);
  tft.setTextColor(theme.accent, softPanel);
  tft.drawString("WEATHER WATCH", UX(18), UY(45));

  const int refreshX = UX(222);
  const int refreshY = UY(44);
  const int refreshW = UW(78);
  const int refreshH = UH(22);
  fillSoftPanel(refreshX, refreshY, refreshW, refreshH, mix565(theme.panel2, theme.accent, 0.10f), mix565(theme.border, theme.accent, 0.35f), 7);
  tft.setTextDatum(MC_DATUM);
  tft.setTextFont(smallFont);
  tft.setTextColor(theme.text, mix565(theme.panel2, theme.accent, 0.10f));
  tft.drawString("REFRESH", refreshX + refreshW / 2, refreshY + refreshH / 2);
  tft.setTextDatum(TL_DATUM);

  tft.setTextFont(smallFont);
  tft.setTextColor(theme.subtext, softPanel);
  String headerMeta = weatherConfigured() ? ("Updated " + weatherLastUpdatedText()) : String("Configure OpenWeather in Web UI");
  tft.drawString(fitTextInCurrentFont(headerMeta, UW(196)), UX(18), UY(64));

  if (!weatherFeatureEnabled()) {
    fillSoftPanel(UX(16), UY(86), UW(288), UH(100), theme.panel2, mix565(theme.warn, theme.border, 0.50f), 12);
    tft.setTextDatum(MC_DATUM);
    tft.setTextFont(4);
    tft.setTextColor(theme.warn, theme.panel2);
    tft.drawString("WX", UX(160), UY(112));
    tft.setTextFont(2);
    tft.setTextColor(theme.text, theme.panel2);
    tft.drawString("Weather is disabled", UX(160), UY(145));
    tft.setTextFont(smallFont);
    tft.setTextColor(theme.subtext, theme.panel2);
    tft.drawString("Enable it in Web UI > Settings > Weather", UX(160), UY(166));
    tft.setTextDatum(TL_DATUM);
    drawFooter();
    return;
  }

  if (!weatherConfigured()) {
    fillSoftPanel(UX(16), UY(82), UW(288), UH(58), theme.panel2, mix565(theme.warn, theme.border, 0.45f), 12);
    tft.setTextDatum(TL_DATUM);
    tft.setTextFont(2);
    tft.setTextColor(theme.warn, theme.panel2);
    tft.drawString("Weather setup incomplete", UX(28), UY(94));
    tft.setTextFont(smallFont);
    tft.setTextColor(theme.subtext, theme.panel2);
    tft.drawString("Add latitude, longitude and API key.", UX(28), UY(116));

    drawInfoRowSized(UX(16), UY(150), UW(288), UW(66), "LAT/LON", trimSafe(cfg.weatherLat).length() && trimSafe(cfg.weatherLon).length() ? "Ready" : "Missing", softPanel, theme.panel2, theme.warn, theme.text);
    drawInfoRowSized(UX(16), UY(176), UW(288), UW(66), "API KEY", trimSafe(cfg.weatherApiKey).length() ? "Ready" : "Missing", softPanel, theme.panel2, theme.warn, theme.text);
    drawFooter();
    return;
  }

  if (!weatherState.valid) {
    fillSoftPanel(UX(16), UY(82), UW(288), UH(80), theme.panel2, weatherState.fetchInProgress ? theme.good : mix565(theme.warn, theme.border, 0.35f), 12);
    tft.setTextDatum(MC_DATUM);
    tft.setTextFont(2);
    tft.setTextColor(weatherState.fetchInProgress ? theme.good : theme.warn, theme.panel2);
    tft.drawString(weatherState.fetchInProgress ? "Fetching weather..." : "No weather data yet", UX(160), UY(108));
    tft.setTextFont(smallFont);
    tft.setTextColor(theme.subtext, theme.panel2);
    String msg = weatherState.lastHttpCode ? ("Last HTTP: " + String(weatherState.lastHttpCode)) : String("Tap REFRESH or wait for auto update");
    tft.drawString(msg, UX(160), UY(132));
    tft.setTextDatum(TL_DATUM);

    drawInfoRowSized(UX(16), UY(176), UW(288), UW(68), "LOCATION", trimSafe(cfg.weatherLat) + ", " + trimSafe(cfg.weatherLon), softPanel, theme.panel2, theme.warn, theme.text);
    drawFooter();
    return;
  }

  const int heroX = UX(16);
  const int heroY = UY(78);
  const int heroW = UW(288);
  const int heroH = UH(84);
  uint16_t heroFill = mix565(theme.panel2, theme.accent, 0.08f);
  uint16_t heroBorder = mix565(theme.border, theme.accent, 0.38f);
  fillSoftPanel(heroX, heroY, heroW, heroH, heroFill, heroBorder, 13);

  const int iconTileX = heroX + UW(8);
  const int iconTileY = heroY + UH(10);
  const int iconTileW = UW(66);
  const int iconTileH = UH(62);
  uint16_t iconFill = mix565(theme.panel, theme.accent, 0.10f);
  fillSoftPanel(iconTileX, iconTileY, iconTileW, iconTileH, iconFill, mix565(theme.border, theme.accent, 0.30f), 12);

  const uint8_t iconSize = weatherIconUiSize();
  String iconPath = weatherIconPathForCodeSized(weatherState.icon, iconSize);
  if (iconPath.length()) {
    drawPngFromSD(iconPath.c_str(), iconTileX + (iconTileW - iconSize) / 2, iconTileY + (iconTileH - iconSize) / 2, iconSize, iconSize, iconFill);
  } else {
    tft.setTextDatum(MC_DATUM);
    tft.setTextFont(4);
    tft.setTextColor(theme.accent, iconFill);
    tft.drawString("WX", iconTileX + iconTileW / 2, iconTileY + iconTileH / 2);
    tft.setTextDatum(TL_DATUM);
  }

  const int textX = iconTileX + iconTileW + UW(12);
  const int textW = heroW - (textX - heroX) - UW(12);
  String place = weatherState.location.length() ? weatherState.location : String("Weather");

  tft.setTextDatum(TL_DATUM);
  tft.setTextFont(smallFont);
  tft.setTextColor(theme.subtext, heroFill);
  tft.drawString(fitTextInCurrentFont(place, textW), textX, heroY + UH(8));

  tft.setTextFont(4);
  tft.setTextColor(theme.good, heroFill);
  String tempText = String((int)lroundf(weatherState.tempC)) + " C";
  tft.drawString(fitTextInCurrentFont(tempText, textW), textX, heroY + UH(23));

  tft.setTextFont(2);
  tft.setTextColor(theme.text, heroFill);
#if DISPLAY_BACKEND_IS_GFX_COMPAT
  tft.drawString(fitTextInCurrentFont(weatherDetailSummary(), textW), textX, heroY + UH(50));
#else
  tft.drawString(fitTextInCurrentFont(weatherDetailSummary(), textW), textX, heroY + UH(46));
#endif

  tft.setTextFont(smallFont);
  tft.setTextColor(theme.subtext, heroFill);
  String windAndRange = "Wind " + weatherWindText() + "  L/H " + String((int)lroundf(weatherState.tempMinC)) + "/" + String((int)lroundf(weatherState.tempMaxC)) + " C";
  tft.drawString(fitTextInCurrentFont(windAndRange, textW), textX, heroY + UH(70));

  if (displayUsesLargeHamqslFonts() && weatherState.forecastCount > 0) {
    drawWeatherForecastRow(smallFont);
  } else {
    drawWeatherMetricCard(UX(16), UY(168), UW(68), UH(48), "FEELS", String((int)lroundf(weatherState.feelsLikeC)) + " C", theme.text);
    drawWeatherMetricCard(UX(90), UY(168), UW(68), UH(48), "HUMID", String(weatherState.humidity) + "%", theme.text);
    drawWeatherMetricCard(UX(164), UY(168), UW(68), UH(48), "HPA", weatherState.pressureHpa > 0 ? String(weatherState.pressureHpa) : String("-"), theme.text);
    drawWeatherMetricCard(UX(238), UY(168), UW(66), UH(48), "VIS", weatherVisibilityText(), theme.text);
  }

  drawFooter();
}

bool redrawMmdvmLiveScrollingTextAreas() {
  if (currentPage != PAGE_LIVE || isFrnBackend() || isSvxlinkBackend() || isAprsBackend() || isWeatherBackend() || isHamqslBackend() || isAdsbBackend()) return false;
  if (detailPopupOpen || modeConfirmPopupOpen || quickActionPopupOpen || watchSourcePopupOpen || aprsCommentPopupOpen || adsbInfoPopupOpen || alertToastVisible()) return false;

  HeardRecord rec;
  bool active = isLiveActive();
  if (active) rec = liveRecord;

  if (shouldShowDmrTimeslotLivePanel(active, rec)) {
    drawDmrTimeslotLivePanel(UX(10), UY(112), UW(300), UH(68));
    return true;
  }

  String statusLine = liveStatusText(active, rec);
  String targetLine = active ? resolveTargetDisplay(rec) : String("-");

  int panelX = UX(10);
  int panelY = UY(112);
  int panelW = UW(300);
  int panelH = UH(68);
  int metaY = panelY + panelH - UH(28);
  int statusW = (panelW - UW(22)) / 2;
  int targetW = panelW - UW(22) - statusW;
  int statusX = panelX + UW(8);
  int targetX = statusX + statusW + UW(6);
  int metaH = UH(24);

  redrawCompactScrollingValueBoxPartial(statusX, metaY, statusW, metaH,
                                        statusLine, active ? theme.good : theme.text);
  redrawCompactScrollingValueBoxPartial(targetX, metaY, targetW, metaH,
                                        targetLine, theme.text);
  return true;
}

void redrawSvxlinkLiveLastHeardScrollerPartial() {
  int x = UX(8);
  int y = UY(118);
  int w = UW(304);
  int h = UH(50);

  bool hasLastHeard = heardCount > 0;
  HeardRecord rec;
  if (hasLastHeard) rec = heardList[0];

  String targetLine = hasLastHeard ? resolveTargetDisplay(rec) : String("Waiting for SVXLink activity");
  String timeText = "";
  if (hasLastHeard && rec.timeUtc.length()) {
    timeText = rec.timeUtc.length() > 11 ? rec.timeUtc.substring(11) : rec.timeUtc;
  }

  String detailLine = targetLine;
  if (timeText.length()) detailLine += "  " + timeText;

  const int flagW = responsiveFlagIconSize();
  int flagX = x + UW(12);
  int textX = flagX + flagW + UW(10);
  int textW = max(UW(40), w - (textX - x) - UW(12));

  const uint8_t svxSmallFont = svxlinkSmallTextFont();
  redrawScrollingTextFieldPartial(detailLine, textX, y + h - UH(14),
                                  textW, max(8, UH(12)), svxSmallFont, TL_DATUM,
                                  theme.subtext, theme.panel2);
}

bool redrawSvxlinkLiveScrollingTextAreas() {
  if (currentPage != PAGE_LIVE || !isSvxlinkBackend()) return false;
  if (detailPopupOpen || modeConfirmPopupOpen || quickActionPopupOpen || watchSourcePopupOpen || aprsCommentPopupOpen || adsbInfoPopupOpen || alertToastVisible()) return false;

  redrawSvxlinkLiveLastHeardScrollerPartial();

  String defaultTgText = svxlinkDefaultTg.length() ? svxlinkDefaultTg : String("-");
  String monitorTgsText = svxlinkMonitorTgs.length() ? svxlinkMonitorTgs : String("-");
  String activeTgText = svxlinkActiveTg.length() ? svxlinkActiveTg : String("-");

  redrawScrollingTextFieldPartial(defaultTgText, UX(18), UY(199), UW(84),
                                  max(12, UH(17)), 2, TL_DATUM, theme.text, theme.panel);
  redrawScrollingTextFieldPartial(monitorTgsText, UX(112), UY(199), UW(108),
                                  max(12, UH(17)), 2, TL_DATUM, theme.warn, theme.panel);
  redrawScrollingTextFieldPartial(activeTgText, UX(230), UY(199), UW(72),
                                  max(12, UH(17)), 2, TL_DATUM, theme.accent, theme.panel);
  return true;
}

bool redrawSvxlinkHeardScrollingTextAreas() {
  if (currentPage != PAGE_LAST || !isSvxlinkBackend()) return false;
  if (detailPopupOpen || modeConfirmPopupOpen || quickActionPopupOpen || watchSourcePopupOpen || aprsCommentPopupOpen || adsbInfoPopupOpen || alertToastVisible()) return false;

  normalizeSvxlinkHeardBrowseState();
  int pageStart = lastHeardPageIndex * LAST_HEARD_ROWS_PER_PAGE;
  int rows = max(0, min((int)LAST_HEARD_ROWS_PER_PAGE, heardCount - pageStart));
  int y = UY(104);

  for (int row = 0; row < rows; row++) {
    HeardRecord& r = heardList[pageStart + row];
    uint16_t lineBg = (row % 2 == 0) ? theme.panel2 : mix565(theme.panel2, theme.bg, 0.18f);
    redrawScrollingTextFieldPartial(resolveTargetDisplay(r), UX(98), y + UY(5), UW(132),
                                    max(12, UH(17)), 2, TL_DATUM, theme.warn, lineBg);
    y += UH(28);
  }

  return true;
}

bool redrawScrollingTextAreasForCurrentPage() {
  if (screensaverActive) return false;
  if (currentPage == PAGE_LIVE) {
    if (isFrnBackend()) return false;
    if (isSvxlinkBackend()) return redrawSvxlinkLiveScrollingTextAreas();
    if (isAprsBackend() || isWeatherBackend() || isHamqslBackend() || isAdsbBackend() || isScreenMirrorBackend()) return false;
    return redrawMmdvmLiveScrollingTextAreas();
  }
  if (currentPage == PAGE_LAST && isSvxlinkBackend()) {
    return redrawSvxlinkHeardScrollingTextAreas();
  }
  return false;
}



String htmlDecodeDvswitchCell(String value) {
  value.replace("&nbsp;", " "); value.replace("&#160;", " "); value.replace("&amp;", "&");
  value.replace("&lt;", "<"); value.replace("&gt;", ">"); value.replace("&quot;", "\"");
  String out; out.reserve(value.length()); bool inTag = false;
  for (size_t i = 0; i < value.length(); ++i) {
    char c = value[i];
    if (c == '<') { inTag = true; continue; }
    if (c == '>') { inTag = false; continue; }
    if (!inTag) out += c;
  }
  while (out.indexOf("  ") >= 0) out.replace("  ", " ");
  return trimSafe(out);
}

int dvswitchExtractCells(const String& row, String* cells, int maxCells) {
  int count = 0, pos = 0;
  while (count < maxCells) {
    int td = row.indexOf("<td", pos); if (td < 0) break;
    int gt = row.indexOf('>', td); if (gt < 0) break;
    int end = row.indexOf("</td>", gt); if (end < 0) break;
    cells[count++] = htmlDecodeDvswitchCell(row.substring(gt + 1, end));
    pos = end + 5;
  }
  return count;
}

String normalizeDvswitchMode(String mode, String& timeslot) {
  mode = trimSafe(mode); timeslot = "";
  String upper = mode; upper.toUpperCase();
  if (upper.startsWith("DMR SLOT")) {
    int p = upper.lastIndexOf(' '); if (p >= 0) timeslot = upper.substring(p + 1);
    return "DMR";
  }
  if (upper == "D-STAR") return "DSTAR";
  if (upper == "SYSTEM FUSION") return "YSF";
  return upper;
}

bool parseDvswitchLastHeardHtml(const String& html) {
  HeardRecord parsed[MAX_HEARD]; int parsedCount = 0; int pos = 0;
  while (parsedCount < MAX_HEARD) {
    int tr = html.indexOf("<tr", pos); if (tr < 0) break;
    int end = html.indexOf("</tr>", tr); if (end < 0) break;
    String row = html.substring(tr, end + 5); pos = end + 5;
    String cells[12]; int n = dvswitchExtractCells(row, cells, 12);
    if (n < 6 || cells[0].startsWith("Time (")) continue;
    HeardRecord r;
    r.timeUtc = cells[0];
    r.mode = normalizeDvswitchMode(cells[1], r.timeslot);
    r.callsign = cells[2];
    int offset = n >= 9 ? 1 : 0;
    r.target = cells[3 + offset];
    r.src = cells[4 + offset];
    if (n > 5 + offset) r.duration = cells[5 + offset];
    if (n > 6 + offset) r.loss = cells[6 + offset];
    if (n > 7 + offset) r.ber = cells[7 + offset];
    r.valid = true;
    if (!r.callsign.length()) continue;
    parsed[parsedCount++] = r;
  }
  if (!parsedCount) return false;
  bool changed = heardCount != parsedCount;
  for (int i = 0; !changed && i < parsedCount; i++) {
    const HeardRecord& a = heardList[i];
    const HeardRecord& b = parsed[i];
    changed = a.callsign != b.callsign || a.mode != b.mode ||
              a.target != b.target || a.timeslot != b.timeslot ||
              a.src != b.src || a.rxFreq != b.rxFreq || a.txFreq != b.txFreq;
  }
  heardCount = parsedCount;
  for (int i=0;i<parsedCount;i++) heardList[i] = parsed[i];
  liveRecord = heardList[0]; liveRecord.valid = true; liveRecordMillis = millis();
  updateDmrTimeslotLiveRecordsFromList(heardList, heardCount);
  if (changed) requestRedraw();
  return true;
}

String dvswitchExtractStatusMode(const String& html) {
  String upper = html;
  upper.toUpperCase();

  int modeHeader = upper.indexOf(">MODE</TH>");
  if (modeHeader >= 0) {
    int td = upper.indexOf("<TD", modeHeader);
    int gt = td >= 0 ? upper.indexOf('>', td) : -1;
    int end = gt >= 0 ? upper.indexOf("</TD>", gt) : -1;
    if (gt >= 0 && end > gt) {
      String value = htmlDecodeDvswitchCell(html.substring(gt + 1, end));
      value.toUpperCase();
      value.trim();
      if (value.length()) return value;
    }
  }

  const char* prefixes[] = {"LISTENING ", "RX ", "TX "};
  for (uint8_t i = 0; i < 3; i++) {
    int p = upper.indexOf(prefixes[i]);
    if (p < 0) continue;
    p += strlen(prefixes[i]);
    int end = p;
    while (end < (int)upper.length()) {
      char c = upper[end];
      if (!(c >= 'A' && c <= 'Z') && c != '-' && c != '_') break;
      end++;
    }
    String value = upper.substring(p, end);
    value.trim();
    if (value.length()) return value;
  }

  return "";
}

bool parseDvswitchStatusHtml(const String& html) {
  String selected = dvswitchExtractStatusMode(html);
  selected.toUpperCase();
  selected.replace("D-STAR", "DSTAR");
  selected.replace("SYSTEM FUSION", "YSF");
  if (selected == "YSFN" || selected == "YSFW") selected = "YSF";
  if (!selected.length()) return false;

  ModeStatus oldDMR = modeDMR;
  ModeStatus oldDSTAR = modeDSTAR;
  ModeStatus oldYSF = modeYSF;
  ModeStatus oldP25 = modeP25;
  ModeStatus oldNXDN = modeNXDN;
  ModeStatus oldPOCSAG = modePOCSAG;

  modeDMR.known = modeDSTAR.known = modeYSF.known = true;
  modeP25.known = modeNXDN.known = modePOCSAG.known = true;
  modeDMR.enabled = selected == "DMR";
  modeDSTAR.enabled = selected == "DSTAR";
  modeYSF.enabled = selected == "YSF";
  modeP25.enabled = selected == "P25";
  modeNXDN.enabled = selected == "NXDN";
  modePOCSAG.enabled = selected == "POCSAG";

  bool changed = !modeStatusEqual(oldDMR, modeDMR) ||
                 !modeStatusEqual(oldDSTAR, modeDSTAR) ||
                 !modeStatusEqual(oldYSF, modeYSF) ||
                 !modeStatusEqual(oldP25, modeP25) ||
                 !modeStatusEqual(oldNXDN, modeNXDN) ||
                 !modeStatusEqual(oldPOCSAG, modePOCSAG);
  if (changed) requestRedraw();

  setFooterText("DVSwitch mode: " + selected, false);
  return true;
}

bool fetchDvswitchData() {
  if (!dvswitchFeatureEnabled() || WiFi.status() != WL_CONNECTED) return false;
  unsigned long started = millis(); int code = 0; String payload; bool ok = false;
  if (httpGetString(dvswitchUrl(cfg.dvswitchLastHeardPath), payload, code, "text/html")) ok = parseDvswitchLastHeardHtml(payload);
  payload = ""; code = 0;
  if (httpGetString(dvswitchUrl(cfg.dvswitchStatusPath), payload, code, "text/html")) ok = parseDvswitchStatusHtml(payload) || ok;
  if (!ok) setFooterText(code > 0 ? "DVSwitch HTTP: " + String(code) : "DVSwitch parse failed");
  noteApiFetchResult(ok, code, millis() - started);
  return ok;
}


void frnDiag(const String& message) {
#ifdef USE_DESKTOP
  desktopTrace("[DESKTOP][FRN] %s\n", message.c_str());
#else
  Serial.print("[FRN] ");
  Serial.println(message);
#endif
}

void frnVerbose(const String& message) {
#if FRN_VERBOSE_LOG
  frnDiag(message);
#else
  (void)message;
#endif
}

String frnDiagSanitize(String value) {
  value.replace("\r", "<CR>");
  value.replace("\n", "<LF>");
  if (value.length() > 220) value = value.substring(0, 220) + "...";
  return value;
}

String frnSafeProtocolField(String value) {
  value.replace("\r", " ");
  value.replace("\n", " ");
  value.replace("<", "(");
  value.replace(">", ")");
  value.trim();
  return value;
}

String frnProtocolPasswordField(String value) {
  value.replace("\r", "");
  value.replace("\n", "");
  return value;
}

String frnParserPhaseLabel() {
  switch (frnState.parser) {
    case FRN_LOGIN_VERSION: return "login/version";
    case FRN_LOGIN_ACCESS: return "login/access";
    case FRN_READY: return frnState.loggedIn ? "online" : "ready";
    case FRN_CLIENT_HEADER: return "client-list/header";
    case FRN_CLIENT_LIST: return "client-list";
    case FRN_OTHER_LIST: return "server-list";
    case FRN_VOICE_PACKET: return "voice";
    case FRN_DO_TX_INDEX: return "tx-index";
    default: return "disconnected";
  }
}

bool frnReadShortReply(WiFiClient& client, String& reply, unsigned long timeoutMs) {
  reply = "";
  unsigned long started = millis();
  unsigned long lastByte = started;
  bool gotAny = false;
  while (millis() - started < timeoutMs) {
    while (client.available() > 0) {
      int ch = client.read();
      if (ch < 0) break;
      gotAny = true;
      lastByte = millis();
      if (ch == '\n' || ch == '\r') {
        if (reply.length()) {
          reply.trim();
          return true;
        }
        continue;
      }
      if (reply.length() < 128) reply += (char)ch;
    }
    if (gotAny && (!client.connected() || millis() - lastByte > 120UL)) break;
    if (!client.connected() && !gotAny) break;
    delay(5);
  }
  reply.trim();
  return reply.length() > 0;
}

bool frnTryDynamicPassword(String& passwordOut) {
  passwordOut = "";
  if (!cfg.frnEmail.length() || !cfg.frnPassword.length()) {
    frnVerbose("Sysman DP skipped: email/password missing");
    return false;
  }

  frnVerbose(String("Sysman DP connect -> ") + FRN_SYSMAN_HOST + ":" + String(FRN_SYSMAN_PORT));
  WiFiClient sysman;
  sysman.setTimeout(100);
  if (!sysman.connect(FRN_SYSMAN_HOST, FRN_SYSMAN_PORT, 2500)) {
    frnDiag("Sysman DP TCP connect failed");
    return false;
  }

  String request = "DP:<EA>" + frnSafeProtocolField(cfg.frnEmail) + "</EA><PW>" +
                   frnProtocolPasswordField(cfg.frnPassword) + "</PW>\r\n";
  frnVerbose("Sysman DP request sent");
  size_t written = sysman.write((const uint8_t*)request.c_str(), request.length());
  if (written != request.length()) {
    frnDiag(String("Sysman DP short write: ") + String(written) + "/" + String(request.length()));
    sysman.stop();
    return false;
  }

  String reply;
  bool ok = frnReadShortReply(sysman, reply, FRN_SYSMAN_TIMEOUT_MS);
  bool wasConnected = sysman.connected();
  sysman.stop();
  if (!ok || !reply.length()) {
    frnDiag(String("Sysman DP no usable reply; socket-was-") + (wasConnected ? "open" : "closed"));
    return false;
  }
  if (reply == "-") {
    frnDiag("Sysman DP reply: '-' (dynamic password rejected/unavailable)");
    return false;
  }
  if (reply.indexOf('<') >= 0 || reply.indexOf('>') >= 0 || reply.length() > 64) {
    frnDiag(String("Sysman DP unexpected reply shape; length=") + String(reply.length()));
    return false;
  }
  frnVerbose("Sysman DP success");
  passwordOut = reply;
  return true;
}

String frnTagValue(const String& line, const char* tag) {
  String openTag = String("<") + tag + ">";
  String closeTag = String("</") + tag + ">";
  int a = line.indexOf(openTag);
  if (a < 0) return "";
  a += openTag.length();
  int b = line.indexOf(closeTag, a);
  if (b < 0) return "";
  return line.substring(a, b);
}

uint32_t frnPasswordHash() {
  uint32_t h = 2166136261UL;
  for (size_t i = 0; i < cfg.frnPassword.length(); ++i) {
    h ^= (uint8_t)cfg.frnPassword[i];
    h *= 16777619UL;
  }
  return h;
}

String frnCurrentConfigSignature() {
  return cfg.frnServer + "|" + String(cfg.frnPort) + "|" + cfg.frnNet + "|" + cfg.frnEmail + "|" +
         cfg.frnCallsignUser + "|" + String(frnPasswordHash());
}

void frnClearClients() {
  for (uint8_t i = 0; i < FRN_MAX_CLIENTS; ++i) frnState.clients[i] = FrnClientInfo();
  frnState.storedClientCount = 0;
  frnState.totalClientCount = 0;
  frnState.activeClient = FrnClientInfo();
  frnState.activeClientValid = false;
}

void frnUpdateActiveClient() {
  frnState.activeClientValid = false;
  if (frnState.activeIndex > 0 && frnState.activeIndex <= frnState.storedClientCount) {
    frnState.activeClient = frnState.clients[frnState.activeIndex - 1];
    frnState.activeClientValid = true;
  }
}

void frnSetActiveIndex(uint16_t index) {
  if (frnState.activeIndex == index) return;
  frnState.activeIndex = index;
  if (index > 0) frnState.lastVoiceMillis = millis();
  frnUpdateActiveClient();
  if (isCurrentWatchFrn()) requestRedraw();
}

void frnResetParserOnly() {
  frnState.awaitingResponse = false;
  frnState.parser = FRN_DISCONNECTED;
  frnState.lineBuffer = "";
  frnState.listLinesRemaining = -1;
  frnState.incomingClientCount = 0;
  frnState.voiceBytesRemaining = 0;
  frnState.voiceIndexCount = 0;
}

void frnResetConnection(bool immediate) {
  if (frnTcp.connected()) frnTcp.stop();
  frnState.connected = false;
  frnState.loggedIn = false;
  frnState.accessLevel = "";
  frnState.serverVersion = "";
  frnState.authMode = "configured";
  frnState.loginPassword = "";
  frnState.lastDisconnectPhase = "";
  frnState.lastLoginReply = "";
  frnState.lastPacketInfo = "";
  frnState.firstPollAt = 0;
  frnSetActiveIndex(0);
  frnResetParserOnly();
  if (immediate) {
    frnState.nextConnectAt = 0;
    frnState.reconnectDelayMs = 10000UL;
  }
  if (!frnFeatureEnabled()) frnState.statusText = cfg.frnEnabled ? "FRN config incomplete" : "Disabled";
  else frnState.statusText = "Disconnected";
  if (isCurrentWatchFrn()) requestRedraw();
}

void frnScheduleReconnect(const String& reason, bool authFailure) {
  String phase = frnParserPhaseLabel();
  frnDiag(String("disconnect: reason='") + reason + "' phase=" + phase);
#if FRN_VERBOSE_LOG
  if (frnState.lastLoginReply.length())
    frnDiag(String("last login reply: '") + frnDiagSanitize(frnState.lastLoginReply) + "'");
  if (frnState.lastPacketInfo.length())
    frnDiag(String("last packet: ") + frnState.lastPacketInfo);
#endif
  if (frnTcp.connected()) frnTcp.stop();
  frnState.connected = false;
  frnState.loggedIn = false;
  frnState.awaitingResponse = false;
  frnState.lastDisconnectPhase = phase;
  frnState.parser = FRN_DISCONNECTED;
  frnState.statusText = reason;
  frnSetActiveIndex(0);
  unsigned long delayMs = authFailure ? FRN_LOGIN_RETRY_MS : FRN_RECONNECT_RETRY_MS;
  frnState.nextConnectAt = millis() + delayMs;
  if (isCurrentWatchFrn()) requestRedraw();
}

void frnSendRaw(const String& text) {
  if (!frnTcp.connected()) return;
  if (text.startsWith("CT:")) frnVerbose(String("TX CT login (redacted), bytes=") + String(text.length()));
  else frnVerbose(String("TX '") + frnDiagSanitize(text) + "'");
  size_t written = frnTcp.write((const uint8_t*)text.c_str(), text.length());
  if (written != text.length()) {
    frnScheduleReconnect("FRN send failed", false);
    return;
  }
  frnState.lastIoMillis = millis();
}

void frnFinishResponse() {
  frnState.parser = FRN_READY;
  frnState.awaitingResponse = false;
  frnState.lastIoMillis = millis();
}

bool frnParseClientLine(const String& line, FrnClientInfo& out) {
  out = FrnClientInfo();
  out.callsignUser = frnTagValue(line, "ON");
  out.country = frnTagValue(line, "NN");
  out.city = frnTagValue(line, "CT");
  out.bandChannel = frnTagValue(line, "BC");
  out.description = frnTagValue(line, "DS");
  out.id = frnTagValue(line, "ID");
  out.status = frnTagValue(line, "S").toInt();
  out.muted = frnTagValue(line, "M").toInt() != 0;
  int type = frnTagValue(line, "CL").toInt();
  out.clientType = (uint8_t)constrain(type, 0, 2);
  return out.callsignUser.length() > 0;
}

void frnHandleLine(String line) {
  line.trim();
  if (frnState.parser == FRN_LOGIN_VERSION) {
    frnState.lastLoginReply = line;
    frnVerbose(String("RX login/version: '") + frnDiagSanitize(line) + "'");
    bool versionOk = line == "0";
    if (!versionOk && line.length() >= 7) {
      versionOk = true;
      for (size_t i = 0; i < line.length(); ++i) if (line[i] < '0' || line[i] > '9') { versionOk = false; break; }
    }
    if (!versionOk) {
      frnScheduleReconnect("FRN login stage 1 failed", true);
      return;
    }
    frnState.serverVersion = line;
    frnState.parser = FRN_LOGIN_ACCESS;
    frnState.statusText = "Logging in";
    return;
  }

  if (frnState.parser == FRN_LOGIN_ACCESS) {
    frnState.lastLoginReply = line;
    frnVerbose(String("RX login/access: '") + frnDiagSanitize(line) + "'");
    String access = frnTagValue(line, "AL");
    String upper = line;
    upper.toUpperCase();
    if (!access.length()) {
      if (upper.indexOf("OWNER") >= 0) access = "OWNER";
      else if (upper.indexOf("ADMIN") >= 0) access = "ADMIN";
      else if (upper.indexOf("OK") >= 0) access = "OK";
    }
    if (upper.indexOf("WRONG") >= 0 || upper.indexOf("BLOCK") >= 0 || !access.length()) {
      frnScheduleReconnect(upper.indexOf("BLOCK") >= 0 ? "FRN account blocked" : "FRN login rejected", true);
      return;
    }
    frnState.accessLevel = access;
    frnState.loggedIn = true;
    frnState.statusText = frnState.authMode == "dynamic" ? "Online (dynamic auth)" : "Online";
    frnState.reconnectDelayMs = 10000UL;
    frnSendRaw("RX0\r\n");
    frnState.firstPollAt = millis() + FRN_FIRST_POLL_DELAY_MS;
    frnDiag(String("online: access=") + frnState.accessLevel +
            ", auth=" + frnState.authMode + ", server-version=" + frnState.serverVersion);
    frnFinishResponse();
    if (isCurrentWatchFrn()) requestRedraw();
    return;
  }

  if (frnState.parser != FRN_CLIENT_LIST && frnState.parser != FRN_OTHER_LIST) return;

  if (frnState.listLinesRemaining < 0) {
    if (!line.length()) return;
    char* endp = nullptr;
    long count = strtol(line.c_str(), &endp, 10);
    if (endp == line.c_str() || *endp != '\0' || count < 0 || count > FRN_MAX_LIST_ITEMS) {
      frnScheduleReconnect("FRN invalid list", false);
      return;
    }
    frnState.listLinesRemaining = (int)count;
    if (frnState.parser == FRN_CLIENT_LIST) {
      frnState.totalClientCount = (uint16_t)count;
      frnState.incomingClientCount = 0;
      frnState.storedClientCount = 0;
    }
    if (count == 0) {
      if (frnState.parser == FRN_CLIENT_LIST) frnUpdateActiveClient();
      frnFinishResponse();
      if (isCurrentWatchFrn()) requestRedraw();
    }
    return;
  }

  if (frnState.parser == FRN_CLIENT_LIST) {
    uint16_t listIndex = frnState.incomingClientCount + 1;
    FrnClientInfo parsed;
    if (frnParseClientLine(line, parsed)) {
      if (frnState.storedClientCount < FRN_MAX_CLIENTS) {
        frnState.clients[frnState.storedClientCount++] = parsed;
      }
      if (listIndex == frnState.activeIndex) {
        frnState.activeClient = parsed;
        frnState.activeClientValid = true;
      }
    }
    frnState.incomingClientCount++;
  }

  frnState.listLinesRemaining--;
  if (frnState.listLinesRemaining <= 0) {
    if (frnState.parser == FRN_CLIENT_LIST && !frnState.activeClientValid) frnUpdateActiveClient();
    frnFinishResponse();
    if (isCurrentWatchFrn()) requestRedraw();
  }
}

void frnConsumeLineByte(uint8_t b) {
  if (b == '\r') return;
  if (b == '\n') {
    String line = frnState.lineBuffer;
    frnState.lineBuffer = "";
    frnHandleLine(line);
    return;
  }
  if (frnState.lineBuffer.length() >= FRN_MAX_LINE_LEN) {
    frnScheduleReconnect("FRN line too long", false);
    return;
  }
  frnState.lineBuffer += (char)b;
}

void frnHandleCommandByte(uint8_t cmd) {
  frnState.lastPacketInfo = String("type=") + String(cmd);
  frnVerbose(String("RX packet type=") + String(cmd));
  switch (cmd) {
    case 0:
      frnSetActiveIndex(0);
      frnFinishResponse();
      break;
    case 1:
      frnState.parser = FRN_DO_TX_INDEX;
      frnState.voiceIndexCount = 0;
      break;
    case 2:
      frnState.parser = FRN_VOICE_PACKET;
      frnState.voiceBytesRemaining = 327;
      frnState.voiceIndexCount = 0;
      break;
    case 3:
      frnState.parser = FRN_CLIENT_HEADER;
      frnState.voiceIndexCount = 0;
      frnState.activeClientValid = false;
      break;
    case 4: case 5: case 6: case 7: case 8: case 9: case 10:
      frnState.parser = FRN_OTHER_LIST;
      frnState.listLinesRemaining = -1;
      frnState.lineBuffer = "";
      break;
    default:
      frnScheduleReconnect("FRN unknown packet", false);
      break;
  }
}

void frnProcessIncoming() {
  while (frnTcp.connected() && frnTcp.available() > 0) {
    uint8_t b = (uint8_t)frnTcp.read();
    frnState.lastIoMillis = millis();

    if (frnState.parser == FRN_LOGIN_VERSION || frnState.parser == FRN_LOGIN_ACCESS ||
        frnState.parser == FRN_CLIENT_LIST || frnState.parser == FRN_OTHER_LIST) {
      frnConsumeLineByte(b);
      continue;
    }

    if (frnState.parser == FRN_READY) {
      if (!frnState.awaitingResponse) continue;
      frnHandleCommandByte(b);
      continue;
    }

    if (frnState.parser == FRN_CLIENT_HEADER) {
      frnState.voiceIndexBytes[frnState.voiceIndexCount++] = b;
      if (frnState.voiceIndexCount == 2) {
        uint16_t idx = ((uint16_t)frnState.voiceIndexBytes[0] << 8) | frnState.voiceIndexBytes[1];
        frnSetActiveIndex(idx);
        frnState.parser = FRN_CLIENT_LIST;
        frnState.listLinesRemaining = -1;
        frnState.lineBuffer = "";
      }
      continue;
    }

    if (frnState.parser == FRN_DO_TX_INDEX) {
      frnState.voiceIndexBytes[frnState.voiceIndexCount++] = b;
      if (frnState.voiceIndexCount == 2) {
        uint16_t idx = ((uint16_t)frnState.voiceIndexBytes[0] << 8) | frnState.voiceIndexBytes[1];
        frnSetActiveIndex(idx);
        frnFinishResponse();
      }
      continue;
    }

    if (frnState.parser == FRN_VOICE_PACKET) {
      if (frnState.voiceIndexCount < 2) {
        frnState.voiceIndexBytes[frnState.voiceIndexCount++] = b;
        if (frnState.voiceIndexCount == 2) {
          uint16_t idx = ((uint16_t)frnState.voiceIndexBytes[0] << 8) | frnState.voiceIndexBytes[1];
          frnSetActiveIndex(idx);
        }
      }
      if (frnState.voiceBytesRemaining > 0) frnState.voiceBytesRemaining--;
      if (frnState.voiceBytesRemaining == 0) frnFinishResponse();
      continue;
    }
  }
}

void frnTryConnect() {
  frnDiag(String("connecting: ") + cfg.frnServer + ":" + String(cfg.frnPort) +
          " / " + cfg.frnNet);
  frnState.statusText = "Getting FRN password";
  if (isCurrentWatchFrn()) requestRedraw();
  String dynPassword;
  if (frnTryDynamicPassword(dynPassword)) {
    frnState.loginPassword = dynPassword;
    frnState.authMode = "dynamic";
  } else {
    frnState.loginPassword = cfg.frnPassword;
    frnState.authMode = "configured";
  }
  frnVerbose(String("auth mode=") + frnState.authMode);

  frnState.statusText = "Connecting";
  if (isCurrentWatchFrn()) requestRedraw();
  if (!frnTcp.connect(cfg.frnServer.c_str(), cfg.frnPort, 2500)) {
    frnDiag("server TCP connect failed");
    frnScheduleReconnect("FRN TCP connect failed", false);
    return;
  }
  frnVerbose("server TCP connected");
  frnTcp.setNoDelay(true);
  frnTcp.setTimeout(50);
  frnState.connected = true;
  frnState.loggedIn = false;
  frnState.awaitingResponse = false;
  frnState.parser = FRN_LOGIN_VERSION;
  frnState.lineBuffer = "";
  frnState.lastIoMillis = millis();
  frnState.statusText = frnState.authMode == "dynamic" ? "Logging in (dynamic)" : "Logging in";

  String login = "CT:<VX>2014000</VX><EA>" + frnSafeProtocolField(cfg.frnEmail) + "</EA><PW>" +
                 frnProtocolPasswordField(frnState.loginPassword) + "</PW><ON>" + frnSafeProtocolField(cfg.frnCallsignUser) +
                 "</ON><CL>2</CL><BC>PC Only</BC><DS>" + frnSafeProtocolField(cfg.frnDescription) +
                 "</DS><NN>" + frnSafeProtocolField(cfg.frnCountry) + "</NN><CT>" + frnSafeProtocolField(cfg.frnCity) +
                 "</CT><NT>" + frnSafeProtocolField(cfg.frnNet) + "</NT>\n";
  frnSendRaw(login);
}

void frnService() {
  String sig = frnCurrentConfigSignature();
  if (sig != frnState.configSignature) {
    frnState.configSignature = sig;
    frnResetConnection(true);
    frnClearClients();
  }

  if (!frnFeatureEnabled()) {
    if (frnState.connected || frnState.statusText != (cfg.frnEnabled ? "FRN config incomplete" : "Disabled")) frnResetConnection(false);
    return;
  }

  if (WiFi.status() != WL_CONNECTED) {
    if (frnState.connected) frnResetConnection(false);
    return;
  }

  unsigned long now = millis();
  if (!frnTcp.connected()) {
    if (frnState.connected) {
      bool loginPhase = !frnState.loggedIn &&
                        (frnState.parser == FRN_LOGIN_VERSION || frnState.parser == FRN_LOGIN_ACCESS);
      frnScheduleReconnect("FRN disconnected", loginPhase);
    }
    if ((long)(now - frnState.nextConnectAt) >= 0) frnTryConnect();
    return;
  }

  frnState.connected = true;
  frnProcessIncoming();
  if (!frnTcp.connected()) {
    bool loginPhase = !frnState.loggedIn &&
                      (frnState.parser == FRN_LOGIN_VERSION || frnState.parser == FRN_LOGIN_ACCESS);
    frnScheduleReconnect("FRN disconnected", loginPhase);
    return;
  }

  if ((frnState.parser == FRN_LOGIN_VERSION || frnState.parser == FRN_LOGIN_ACCESS) &&
      now - frnState.lastIoMillis > FRN_RESPONSE_TIMEOUT_MS) {
    frnScheduleReconnect("FRN login timeout", false);
    return;
  }

  if (frnState.awaitingResponse && now - frnState.responseStartedMillis > FRN_RESPONSE_TIMEOUT_MS) {
    frnScheduleReconnect("FRN poll timeout", false);
    return;
  }

  if (frnState.loggedIn && frnState.parser == FRN_READY && !frnState.awaitingResponse &&
      (frnState.firstPollAt == 0 || (long)(now - frnState.firstPollAt) >= 0) &&
      now - frnState.lastPollMillis >= FRN_POLL_INTERVAL_MS) {
    frnState.firstPollAt = 0;
    frnSendRaw("P\r\n");
    frnState.awaitingResponse = true;
    frnState.responseStartedMillis = now;
    frnState.lastPollMillis = now;
  }
}

String frnClientTypeLabel(uint8_t type) {
  if (type == 0) return "Crosslink";
  if (type == 1) return "Gateway";
  return "PC";
}

String frnActiveName() {
  if (frnState.activeClientValid && frnState.activeClient.callsignUser.length()) return frnState.activeClient.callsignUser;
  if (frnState.activeIndex > 0) return String("Client #") + String(frnState.activeIndex);
  return "-";
}

void drawFrnLivePage() {
  drawTopTabs();
  const uint8_t frnSmallFont = frnSmallTextFont();

  fillSoftPanel(UX(8), UY(38), UW(304), UH(38), theme.panel2, theme.border, 10);
  tft.setTextDatum(ML_DATUM);
  tft.setTextFont(2);
  tft.setTextColor(theme.accent, theme.panel2);
  tft.drawString("FRN MONITOR", UX(18), UY(49));
  tft.setTextColor(frnState.loggedIn ? theme.good : theme.warn, theme.panel2);
  tft.drawString(fitTextInCurrentFont(frnState.statusText, UW(110)), UX(194), UY(49));
  tft.setTextFont(frnSmallFont);
  tft.setTextColor(theme.subtext, theme.panel2);
  String endpoint = cfg.frnServer + ":" + String(cfg.frnPort) + "  /  " + cfg.frnNet;
  tft.drawString(fitTextInCurrentFont(endpoint, UW(284)), UX(18), UY(66));

  bool active = frnState.activeIndex > 0;
  fillSoftPanel(UX(8), UY(82), UW(304), UH(86), theme.panel, active ? theme.live : theme.border, 12);
  tft.setTextDatum(MC_DATUM);
  tft.setTextFont(frnSmallFont);
  tft.setTextColor(active ? theme.live : theme.subtext, theme.panel);
  tft.drawString(active ? "LIVE TRANSMITTER" : "LISTENING", UX(160), UY(96));
  tft.setTextFont(4);
  tft.setTextColor(active ? theme.good : theme.text, theme.panel);
  tft.drawString(fitTextInCurrentFont(active ? frnActiveName() : String("No active client"), UW(276)), UX(160), UY(119));

  tft.setTextFont(2);
  String where = "";
  String channel = "";
  if (active && frnState.activeClientValid) {
    if (frnState.activeClient.city.length()) where = frnState.activeClient.city;
    if (frnState.activeClient.country.length()) {
      if (where.length()) where += " / ";
      where += frnState.activeClient.country;
    }
    channel = frnState.activeClient.bandChannel;
  }
  if (!where.length()) where = active ? "Client information unavailable" : "Waiting for FRN activity";
  if (!channel.length()) channel = "-";
  tft.setTextColor(theme.subtext, theme.panel);
  tft.drawString(fitTextInCurrentFont(where, UW(274)), UX(160), UY(143));
  tft.setTextColor(theme.warn, theme.panel);
  tft.drawString(fitTextInCurrentFont(channel, UW(274)), UX(160), UY(158));

  fillSoftPanel(UX(8), UY(176), UW(94), UH(38), theme.panel2, theme.border, 8);
  fillSoftPanel(UX(108), UY(176), UW(96), UH(38), theme.panel2, theme.border, 8);
  fillSoftPanel(UX(210), UY(176), UW(102), UH(38), theme.panel2, theme.border, 8);
  tft.setTextFont(frnSmallFont);
  tft.setTextColor(theme.subtext, theme.panel2);
  tft.drawString("CLIENTS", UX(55), UY(185));
  tft.drawString("ACCESS", UX(156), UY(185));
  tft.drawString("TYPE", UX(261), UY(185));
  tft.setTextFont(2);
  tft.setTextColor(theme.text, theme.panel2);
  tft.drawString(String(frnState.totalClientCount), UX(55), UY(201));
  tft.drawString(fitTextInCurrentFont(frnState.accessLevel.length() ? frnState.accessLevel : String("-"), UW(86)), UX(156), UY(201));
  String type = frnState.activeClientValid ? frnClientTypeLabel(frnState.activeClient.clientType) : String("Monitor");
  tft.drawString(fitTextInCurrentFont(type, UW(92)), UX(261), UY(201));
  tft.setTextDatum(TL_DATUM);
  drawFooter();
}

void drawFrnClientsPage() {
  drawTopTabs();
  const uint8_t frnSmallFont = frnSmallTextFont();
  fillSoftPanel(UX(6), UY(36), UW(308), UH(184), theme.panel, theme.border, 12);
  tft.setTextDatum(TL_DATUM);
  tft.setTextFont(2);
  tft.setTextColor(theme.accent, theme.panel);
  tft.drawString("FRN CLIENTS", UX(16), UY(46));
  tft.setTextFont(frnSmallFont);
  tft.setTextColor(theme.subtext, theme.panel);
  tft.drawString("Connected: " + String(frnState.totalClientCount) + "   Showing: " + String(frnState.storedClientCount), UX(16), UY(64));

  int y = UY(82);
  const int rows = min((int)frnState.storedClientCount, 5);
  for (int i = 0; i < rows; ++i) {
    const FrnClientInfo& c = frnState.clients[i];
    bool active = frnState.activeIndex == (uint16_t)(i + 1);
    uint16_t bg = (i % 2 == 0) ? theme.panel2 : mix565(theme.panel2, theme.bg, 0.18f);
    fillSoftPanel(UX(12), y, UW(296), UH(24), bg, active ? theme.live : theme.border, 5);
    tft.setTextDatum(ML_DATUM);
    tft.setTextFont(2);
    tft.setTextColor(active ? theme.good : theme.text, bg);
    tft.drawString(fitTextInCurrentFont((active ? String("TX  ") : String("    ")) + c.callsignUser, UW(166)), UX(20), y + UH(12));
    tft.setTextDatum(MR_DATUM);
    tft.setTextFont(frnSmallFont);
    String right = c.bandChannel.length() ? c.bandChannel : (c.city.length() ? c.city : frnClientTypeLabel(c.clientType));
    tft.setTextColor(active ? theme.warn : theme.subtext, bg);
    tft.drawString(fitTextInCurrentFont(right, UW(112)), UX(300), y + UH(12));
    y += UH(27);
  }
  if (rows == 0) {
    tft.setTextDatum(MC_DATUM);
    tft.setTextFont(2);
    tft.setTextColor(theme.subtext, theme.panel);
    tft.drawString(frnState.loggedIn ? "Waiting for client list" : frnState.statusText, UX(160), UY(130));
  }
  tft.setTextDatum(TL_DATUM);
  drawFooter();
}

bool fetchModeStatus() {
  if (WiFi.status() != WL_CONNECTED) {
    wifiOk = false;
    setFooterText("Wi-Fi disconnected");
    requestRedraw();
    noteApiFetchResult(false, -1, 0);
    return false;
  }

  unsigned long startMs = millis();
  bool ok = false;
  String payload;
  int code = 0;

  if (httpGetString(dashboardStatusUrl(), payload, code)) {
    ok = parseDashboardStatusHtml(payload) || ok;
  }

  String freqUrl = dashboardFreqUrl();
  if (freqUrl != dashboardStatusUrl()) {
    payload = "";
    code = 0;
    if (httpGetString(freqUrl, payload, code)) {
      ok = parseDashboardStatusHtml(payload) || ok;
    }
  }

  if (!ok) {
    if (code == -1) setFooterText("Dashboard begin failed");
    else if (code != 0 && code != 200) setFooterText("Dashboard HTTP: " + String(code));
    else setFooterText("Dashboard parse failed");
  }

  noteApiFetchResult(ok, code, millis() - startMs);
  return ok;
}

bool fetchLastHeard() {
  if (WiFi.status() != WL_CONNECTED) {
    wifiOk = false;
    setFooterText("Wi-Fi disconnected");
    requestRedraw();
    noteApiFetchResult(false, -1, 0);
    return false;
  }

  unsigned long startMs = millis();
  int code = 0;
  String url = heardUrl();
  if (!url.length()) {
    setFooterText("Backend host missing");
    requestRedraw();
    noteApiFetchResult(false, -1, millis() - startMs);
    return false;
  }

  String payload;
  bool httpOk = httpGetString(url, payload, code, "application/json");
  if (!httpOk) {
    if (code == -1) setFooterText("HTTP begin failed");
    else if (code == -98) setFooterText("Network busy");
    else setFooterText("HTTP error: " + String(code));
    requestRedraw();
    noteApiFetchResult(false, code, millis() - startMs);
    return false;
  }

  bool ok = parseHeardArray(payload);
  if (!ok && normalizedBackend() == "pistaros") {
    setFooterText(lastError);
    requestRedraw();
  }
  noteApiFetchResult(ok, code, millis() - startMs);
  return ok;
}

bool fetchAllData() {
  if (isCurrentWatchWeather()) {
    unsigned long weatherRefreshMs = max(60000UL, (unsigned long)cfg.weatherRefreshMinutes * 60000UL);
    if (!weatherState.lastAttemptMillis || millis() - weatherState.lastAttemptMillis >= weatherRefreshMs) {
      return fetchWeatherData();
    }
    return false;
  }

  if (isCurrentWatchHamqsl()) {
    unsigned long hamqslRefreshMs = max((unsigned long)HAMQSL_REFRESH_MINUTES_MIN * 60000UL, (unsigned long)cfg.hamqslRefreshMinutes * 60000UL);
    if (!hamqslState.lastAttemptMillis || millis() - hamqslState.lastAttemptMillis >= hamqslRefreshMs) {
      return fetchHamqslData();
    }
    return false;
  }

  if (isCurrentWatchAdsb()) {
    return fetchAdsbData(false);
  }

  if (isCurrentWatchScreenMirror()) {
    return false;
  }

  if (isCurrentWatchFrn()) {
    frnService();
    return frnState.connected;
  }

  if (isCurrentWatchDvswitch()) {
    return fetchDvswitchData();
  }

  if (isCurrentWatchSvxlink()) {
    bool svxOk = fetchSvxlinkData();
    bool aprsOk = aprsFeatureEnabled() ? fetchAprsData(false) : false;
    return svxOk || aprsOk;
  }

  bool ok = false;

  if (nextFetchHeard || normalizedBackend() == "pistaros") {
    ok = fetchLastHeard();
  } else {
    ok = fetchModeStatus();
  }

  if (ok) saveActiveHeardCache();
  nextFetchHeard = !nextFetchHeard;

  if (isCurrentWatchAprs()) {
    bool aprsOk = fetchAprsData(false);
    return ok || aprsOk;
  }

  return ok;
}

#ifndef CYD_TOUCH_SWAP_XY
  #define CYD_TOUCH_SWAP_XY 1
#endif
#ifndef CYD_TOUCH_FLIP_X
  #define CYD_TOUCH_FLIP_X 1
#endif
#ifndef CYD_TOUCH_FLIP_Y
  #define CYD_TOUCH_FLIP_Y 1
#endif

static const bool TOUCH_SWAP_XY = (CYD_TOUCH_SWAP_XY != 0);
static const bool TOUCH_FLIP_X  = (CYD_TOUCH_FLIP_X != 0);
static const bool TOUCH_FLIP_Y  = (CYD_TOUCH_FLIP_Y != 0);
static const unsigned long TOUCH_DEBOUNCE_MS = 220;
static const unsigned long TOUCH_POLL_GRACE_MS = 700;

static int mapTouchAxisClamped(int raw, int rawMin, int rawMax, int pixelMax, bool invert) {
  if (rawMax <= rawMin || pixelMax <= 0) return 0;
  raw = constrain(raw, rawMin, rawMax);
  const int32_t span = rawMax - rawMin;
  int32_t pixel = ((int32_t)(raw - rawMin) * pixelMax + span / 2) / span;
  if (invert) pixel = pixelMax - pixel;
  return constrain((int)pixel, 0, pixelMax);
}

bool getTouchPoint(int& x, int& y) {
#if MMDVM_CYD_NO_TOUCH
  (void)x;
  (void)y;
  return false;
#else
  if (!ts.touched()) return false;

  TS_Point p = ts.getPoint();

#if DISPLAY_BACKEND_IS_GFX_COMPAT
  x = constrain((int)p.x, 0, SCREEN_W - 1);
  y = constrain((int)p.y, 0, SCREEN_H - 1);
  if (cfg.flipScreen) {
    x = (SCREEN_W - 1) - x;
    y = (SCREEN_H - 1) - y;
  }
  return true;
#elif DISPLAY_BACKEND == DISPLAY_BACKEND_2432S028R
  const int rawX = p.x;
  const int rawY = p.y;

  if (TOUCH_SWAP_XY) {
    x = mapTouchAxisClamped(rawY, touchMinY, touchMaxY, SCREEN_W - 1, TOUCH_FLIP_X);
    y = mapTouchAxisClamped(rawX, touchMinX, touchMaxX, SCREEN_H - 1, TOUCH_FLIP_Y);
  } else {
    x = mapTouchAxisClamped(rawX, touchMinX, touchMaxX, SCREEN_W - 1, TOUCH_FLIP_X);
    y = mapTouchAxisClamped(rawY, touchMinY, touchMaxY, SCREEN_H - 1, TOUCH_FLIP_Y);
  }

  if (cfg.flipScreen) {
    x = (SCREEN_W - 1) - x;
    y = (SCREEN_H - 1) - y;
  }
  return true;
#else
  int rawX = p.x;
  int rawY = p.y;

  if (TOUCH_SWAP_XY) {
    x = mapTouchAxisClamped(rawY, touchMinY, touchMaxY, SCREEN_W - 1, TOUCH_FLIP_X);
    y = mapTouchAxisClamped(rawX, touchMinX, touchMaxX, SCREEN_H - 1, TOUCH_FLIP_Y);
  } else {
    x = mapTouchAxisClamped(rawX, touchMinX, touchMaxX, SCREEN_W - 1, TOUCH_FLIP_X);
    y = mapTouchAxisClamped(rawY, touchMinY, touchMaxY, SCREEN_H - 1, TOUCH_FLIP_Y);
  }
  if (cfg.flipScreen) {
    x = (SCREEN_W - 1) - x;
    y = (SCREEN_H - 1) - y;
  }
  return true;
#endif
#endif
}

#if MMDVM_CYD_BUTTON_NAV
void selectNextCydButtonView() {
  cydButtonViewIndex = (cydButtonViewIndex + 1) % CYD_BUTTON_VIEW_COUNT;
  const CydButtonView& view = CYD_BUTTON_VIEWS[cydButtonViewIndex];
  if (view.selectSource) setCurrentWatchSource(view.source);

  previousPage = currentPage;
  currentPage = view.page;
  detailPopupOpen = false;
  modeConfirmPopupOpen = false;
  quickActionPopupOpen = false;
  watchSourcePopupOpen = false;
  aprsCommentPopupOpen = false;
  adsbInfoPopupOpen = false;
  selectedHeardIndex = -1;
  lastHeardPageIndex = 0;
  noteUserInteraction(false);
  requestRedraw();
}
#endif

#if MMDVM_CYD_BUTTON_NAV || MMDVM_CYD_DEEP_SLEEP
void handleCydBootButton() {
  bool actionQueueOverflow = false;
  while (true) {
    uint8_t action = 0;
    portENTER_CRITICAL(&cydButtonEventMux);
    if (cydButtonActionTail != cydButtonActionHead) {
      action = cydButtonActionQueue[cydButtonActionTail];
      cydButtonActionTail = (cydButtonActionTail + 1) % CYD_BUTTON_ACTION_QUEUE_SIZE;
    }
    if (cydButtonActionHead == cydButtonActionTail) {
      actionQueueOverflow = cydButtonActionQueueOverflow;
      cydButtonActionQueueOverflow = false;
    }
    portEXIT_CRITICAL(&cydButtonEventMux);
    if (!action) break;

    if (action == CYD_BUTTON_ACTION_LONG_PRESS) enterCydDeepSleep();
#if MMDVM_CYD_BUTTON_NAV
    else selectNextCydButtonView();
#endif
  }
  if (actionQueueOverflow) Serial.println("[WARN] BOOT button action queue overflow; some actions were dropped.");
}

// Capture button actions even while synchronous network requests block loop().
void IRAM_ATTR cydBootButtonISR() {
  const uint32_t now = millis();
  const bool pressed = digitalRead(CYD_BOOT_BUTTON_PIN) == LOW;
  portENTER_CRITICAL_ISR(&cydButtonEventMux);
  if (now - cydButtonIsrLastEdgeAt < CYD_BUTTON_DEBOUNCE_MS) {
    portEXIT_CRITICAL_ISR(&cydButtonEventMux);
    return;
  }
  cydButtonIsrLastEdgeAt = now;

  if (pressed && !cydButtonIsrPressed) {
    cydButtonIsrPressed = true;
    cydButtonIsrLongPressHandled = false;
    cydButtonIsrPressedAt = now;
  } else if (!pressed && cydButtonIsrPressed) {
    const uint32_t pressDuration = now - cydButtonIsrPressedAt;
    cydButtonIsrPressed = false;
    if (!cydButtonIsrLongPressHandled && pressDuration >= CYD_BUTTON_DEBOUNCE_MS) {
      uint8_t action = 0;
#if MMDVM_CYD_BUTTON_NAV
      action = pressDuration >= CYD_BUTTON_LONG_PRESS_MS
        ? CYD_BUTTON_ACTION_LONG_PRESS
        : CYD_BUTTON_ACTION_SHORT_CLICK;
#else
      if (pressDuration >= CYD_BUTTON_LONG_PRESS_MS) action = CYD_BUTTON_ACTION_LONG_PRESS;
#endif
      if (action) {
        const uint8_t nextHead = (cydButtonActionHead + 1) % CYD_BUTTON_ACTION_QUEUE_SIZE;
        if (nextHead != cydButtonActionTail) {
          cydButtonActionQueue[cydButtonActionHead] = action;
          cydButtonActionHead = nextHead;
        } else cydButtonActionQueueOverflow = true;
      }
    }
  }

  portEXIT_CRITICAL_ISR(&cydButtonEventMux);
}
#endif

bool watchSourceAvailable(int source) {
  if (source == WATCH_MMDVM) return true;
  if (source == WATCH_DVSWITCH) return dvswitchFeatureEnabled();
  if (source == WATCH_SVXLINK) return svxlinkFeatureEnabled();
  if (source == WATCH_FRN) return frnFeatureEnabled();
  if (source == WATCH_APRS) return aprsFeatureEnabled();
  if (source == WATCH_WEATHER) return weatherFeatureEnabled();
  if (source == WATCH_HAMQSL) return hamqslFeatureEnabled();
  if (source == WATCH_ADSB) return adsbFeatureEnabled();
  return false;
}

bool handleWatchSourceSwipe(int dx) {
  if (screensaverActive || setupRequired) return false;
  if (detailPopupOpen || modeConfirmPopupOpen || quickActionPopupOpen || watchSourcePopupOpen || aprsCommentPopupOpen || adsbInfoPopupOpen || alertToastVisible()) return false;
  if (currentPage != PAGE_LIVE && currentPage != PAGE_LAST) return false;

  const int sources[8] = { WATCH_MMDVM, WATCH_DVSWITCH, WATCH_SVXLINK, WATCH_FRN, WATCH_APRS, WATCH_WEATHER, WATCH_HAMQSL, WATCH_ADSB };
  int currentIndex = 0;
  for (int i = 0; i < 8; ++i) {
    if (sources[i] == currentWatchSource) {
      currentIndex = i;
      break;
    }
  }

  const int step = (dx < 0) ? 1 : -1;
  for (int offset = 1; offset <= 8; ++offset) {
    int idx = (currentIndex + step * offset + 16) % 8;
    int candidate = sources[idx];
    if (!watchSourceAvailable(candidate)) continue;
    if (candidate == currentWatchSource) return false;
    setCurrentWatchSource((WatchSource)candidate);
    currentPage = PAGE_LIVE;
    if (candidate == WATCH_WEATHER) {
      redrawCurrentPageImmediate(true);
    }
    if (candidate == WATCH_WEATHER && weatherConfigured()) fetchWeatherData();
    if (candidate == WATCH_HAMQSL && hamqslConfigured()) fetchHamqslData();
    if (candidate == WATCH_ADSB && adsbFeatureEnabled()) fetchAdsbData(true);
    if (candidate == WATCH_DVSWITCH) fetchDvswitchData();
    if (candidate == WATCH_MMDVM) setFooterText("WATCH: MMDVM", true);
    else if (candidate == WATCH_DVSWITCH) setFooterText("WATCH: DVSwitch", true);
    else if (candidate == WATCH_SVXLINK) setFooterText("WATCH: SVXLink", true);
    else if (candidate == WATCH_FRN) setFooterText("WATCH: FRN", true);
    else if (candidate == WATCH_APRS) setFooterText("WATCH: APRS", true);
    else if (candidate == WATCH_WEATHER) setFooterText("WATCH: Weather", true);
    else if (candidate == WATCH_HAMQSL) setFooterText("WATCH: HAMQSL", true);
    else if (candidate == WATCH_ADSB) setFooterText("WATCH: ADSB", true);
    requestRedraw();
    return true;
  }
  return false;
}

void handleTouch() {
  static unsigned long lastTouch = 0;
  static unsigned long touchHeldSince = 0;
  static bool touchHeld = false;
  static int touchStartX = 0;
  static int touchStartY = 0;
  static bool swipeConsumed = false;

  int x, y;
  bool touched = getTouchPoint(x, y);
  unsigned long now = millis();

  if (!touched) {
    touchHeld = false;
    touchHeldSince = 0;
    swipeConsumed = false;
    return;
  }

  if (!touchHeld) {
    touchHeldSince = now;
    touchStartX = x;
    touchStartY = y;
    swipeConsumed = false;
  } else if (!swipeConsumed) {
    int dx = x - touchStartX;
    int dy = y - touchStartY;
    if (alertToastVisible()) {
      int verticalThreshold = max(UH(24), SCREEN_H / 10);
      if (abs(dy) >= verticalThreshold && abs(dy) > abs(dx)) {
        changeAlertPopupScroll((dy < 0) ? 3 : -3);
        swipeConsumed = true;
        lastTouch = now;
        lastInteractionMillis = now;
        return;
      }
    } else if (aprsCommentPopupOpen) {
      int verticalThreshold = max(UH(24), SCREEN_H / 10);
      if (abs(dy) >= verticalThreshold && abs(dy) > abs(dx)) {
        changeAprsInfoPopupScroll((dy < 0) ? 3 : -3);
        swipeConsumed = true;
        lastTouch = now;
        lastInteractionMillis = now;
        return;
      }

    }
    int threshold = max(UW(54), SCREEN_W / 5);
    if (!alertToastVisible() && abs(dx) >= threshold && abs(dx) > abs(dy) * 2 && touchStartY > UY(34)) {
      swipeConsumed = handleWatchSourceSwipe(dx);
      if (swipeConsumed) {
        lastTouch = now;
        lastInteractionMillis = now;
        return;
      }
    }
  }

  if (screensaverActive) {
    touchHeld = true;
    lastTouch = now;
    lastInteractionMillis = now;
    setScreensaverActive(false);
    tft.fillScreen(theme.bg);
    requestRedraw();
    return;
  }

  if (touchHeld && touchHeldSince && (now - touchHeldSince > 1500UL)) {
    touchHeld = false;
    touchHeldSince = now;
  }

  if (touchHeld || swipeConsumed) return;
  if (now - lastTouch < TOUCH_DEBOUNCE_MS) return;

  touchHeld = true;
  touchHeldSince = now;
  lastTouch = now;
  lastInteractionMillis = now;
  noteUserInteraction(true);

  if (alertToastVisible()) {
    handleAlertPopupTap(x, y);
    return;
  }

  if (aprsCommentPopupOpen) {
    handleAprsCommentPopupTap(x, y);
    return;
  }

  if (watchSourcePopupOpen) {
    const bool dvswitchEnabled = dvswitchFeatureEnabled();
  const bool svxEnabled = svxlinkFeatureEnabled();
    const bool frnEnabled = frnFeatureEnabled();
    const bool aprsEnabled = aprsFeatureEnabled();
    const bool weatherEnabled = weatherFeatureEnabled();
    const bool hamqslEnabled = hamqslFeatureEnabled();
  const bool adsbEnabled = adsbFeatureEnabled();
    const bool screenMirrorEnabled = screenMirrorFeatureEnabled();
    const int optionCount = 1 + (dvswitchEnabled ? 1 : 0) + (svxEnabled ? 1 : 0) + (frnEnabled ? 1 : 0) + (aprsEnabled ? 1 : 0) + (weatherEnabled ? 1 : 0) + (hamqslEnabled ? 1 : 0) + (adsbEnabled ? 1 : 0) + (screenMirrorEnabled ? 1 : 0);
    const int cols = (optionCount >= 7) ? 3 : ((optionCount >= 4) ? 2 : optionCount);
    const int rows = (optionCount + cols - 1) / cols;
    const int popupW = (optionCount >= 4) ? UW(308) : ((optionCount >= 3) ? UW(304) : UW(248));
    const int popupH = (optionCount >= 4) ? (rows >= 3 ? UH(180) : UH(148)) : UH(112);
    const int popupX = (SCREEN_W - popupW) / 2;
    const int popupY = (SCREEN_H - popupH) / 2;
    const int btnW = (optionCount >= 7) ? UW(86) : ((optionCount >= 4) ? UW(118) : ((optionCount >= 3) ? UW(82) : UW(92)));
    const int btnH = UH(30);
    const int gapX = (optionCount >= 7) ? UW(8) : UW(10);
    const int gapY = UH(10);
    const int totalBtnW = cols * btnW + (cols - 1) * gapX;
    const int startX = popupX + (popupW - totalBtnW) / 2;
    const int row1Y = popupY + UH(52);

    auto optX = [&](int i) -> int { return startX + (i % cols) * (btnW + gapX); };
    auto optY = [&](int i) -> int { return row1Y + (i / cols) * (btnH + gapY); };
    auto hitOption = [&](int i) -> bool { return i >= 0 && pointInRect(x, y, optX(i), optY(i), btnW, btnH); };

    int optIndex = 0;
    const int mmdvmI = optIndex++;
    const int dvswitchI = dvswitchEnabled ? optIndex++ : -1;
  const int svxI = svxEnabled ? optIndex++ : -1;
    const int frnI = frnEnabled ? optIndex++ : -1;
    const int aprsI = aprsEnabled ? optIndex++ : -1;
    const int weatherI = weatherEnabled ? optIndex++ : -1;
    const int hamqslI = hamqslEnabled ? optIndex++ : -1;
  const int adsbI = adsbEnabled ? optIndex++ : -1;
    const int screenMirrorI = screenMirrorEnabled ? optIndex++ : -1;

    if (hitOption(mmdvmI)) {
      watchSourcePopupOpen = false;
      setCurrentWatchSource(WATCH_MMDVM);
      currentPage = watchSourcePopupTargetPage;
      requestRedraw();
      return;
    }
    if (hitOption(dvswitchI)) {
      watchSourcePopupOpen = false;
      setCurrentWatchSource(WATCH_DVSWITCH);
      currentPage = watchSourcePopupTargetPage;
      fetchDvswitchData();
      requestRedraw();
      return;
    }
    if (hitOption(svxI)) {
      watchSourcePopupOpen = false;
      setCurrentWatchSource(WATCH_SVXLINK);
      currentPage = watchSourcePopupTargetPage;
      requestRedraw();
      return;
    }
    if (hitOption(frnI)) {
      watchSourcePopupOpen = false;
      setCurrentWatchSource(WATCH_FRN);
      currentPage = watchSourcePopupTargetPage;
      frnService();
      requestRedraw();
      return;
    }
    if (hitOption(aprsI)) {
      watchSourcePopupOpen = false;
      setCurrentWatchSource(WATCH_APRS);
      currentPage = PAGE_LIVE;
      requestRedraw();
      return;
    }
    if (hitOption(weatherI)) {
      watchSourcePopupOpen = false;
      setCurrentWatchSource(WATCH_WEATHER);
      currentPage = watchSourcePopupTargetPage;
      redrawCurrentPageImmediate(true);
      if (weatherConfigured()) {
        fetchWeatherData();
      }
      requestRedraw();
      return;
    }
    if (hitOption(hamqslI)) {
      watchSourcePopupOpen = false;
      setCurrentWatchSource(WATCH_HAMQSL);
      currentPage = PAGE_LIVE;
      if (hamqslConfigured()) fetchHamqslData();
      requestRedraw();
      return;
    }
    if (hitOption(adsbI)) {
      watchSourcePopupOpen = false;
      setCurrentWatchSource(WATCH_ADSB);
      currentPage = PAGE_LIVE;
      if (adsbFeatureEnabled()) fetchAdsbData(true);
      requestRedraw();
      return;
    }
    if (hitOption(screenMirrorI)) {
      watchSourcePopupOpen = false;
      setCurrentWatchSource(WATCH_SCREEN_MIRROR);
      currentPage = PAGE_LIVE;
      screenMirrorBeginIfNeeded();
      requestRedraw();
      return;
    }
    if (!pointInRect(x, y, popupX, popupY, popupW, popupH)) {
      watchSourcePopupOpen = false;
      requestRedraw();
      return;
    }
    return;
  }

  if (modeConfirmPopupOpen) {
    int popupX, popupY, popupW, popupH;
    int noX, noY, noW, noH;
    int yesX, yesY, yesW, yesH;
    getModeConfirmPopupLayout(popupX, popupY, popupW, popupH, noX, noY, noW, noH, yesX, yesY, yesW, yesH);

    if (piStarControlUrl.length()) {
#if DISPLAY_BACKEND_IS_DESKTOP
      if (pointInRect(x, y, yesX, yesY, yesW, yesH) && SDL_OpenURL(piStarControlUrl.c_str()) != 0)
        setFooterText("Could not open Pi-Star OS in browser");
#endif
      piStarControlUrl = "";
      modeConfirmPopupOpen = false;
      requestRedraw();
      return;
    }
    if (pointInRect(x, y, yesX, yesY, yesW, yesH)) {
      String label = modeConfirmTargetLabel;
      bool enable = modeConfirmEnableRequested;
      bool dvswitch = modeConfirmIsDvswitch;
      modeConfirmPopupOpen = false;
      modeConfirmIsDvswitch = false;
      requestRedraw();
      startModeToggleTask(label, enable, dvswitch);
    } else {
      modeConfirmPopupOpen = false;
      modeConfirmIsDvswitch = false;
      requestRedraw();
    }
    return;
  }

  if (quickActionPopupOpen) {
    const bool dvs = activeQuickActionIsDvswitch;
    const int popupW = dvs ? UW(304) : UW(250);
    const int popupH = dvs ? UH(180) : UH(128);
    const int popupX = (SCREEN_W - popupW) / 2;
    const int popupY = (SCREEN_H - popupH) / 2;
    const int btnW = dvs ? UW(86) : UW(106);
    const int btnH = UH(24);
    const int gapX = dvs ? UW(8) : UW(10);
    const int gapY = dvs ? UH(8) : UH(10);
    const int cols = dvs ? 3 : 2;
    const int totalW = cols * btnW + (cols - 1) * gapX;
    const int startX = popupX + (popupW - totalW) / 2;
    const int startY = popupY + UH(42);
    const int closeX = popupX + UW(78);
    const int closeY = popupY + popupH - UH(30);
    const int closeW = UW(94);
    const int closeH = UH(20);

    if (pointInRect(x, y, closeX, closeY, closeW, closeH)) {
      quickActionPopupOpen = false;
      requestRedraw();
      return;
    }

    uint8_t limit = quickActionSlotLimit(activeQuickActionIsSvxlink, activeQuickActionIsDvswitch);
    for (uint8_t i = 0; i < limit; i++) {
      int col = i % cols;
      int row = i / cols;
      int bx = startX + col * (btnW + gapX);
      int by = startY + row * (btnH + gapY);
      if (pointInRect(x, y, bx, by, btnW, btnH)) {
        if (!isQuickActionSlotConfigured(i, activeQuickActionIsSvxlink, activeQuickActionIsDvswitch)) {
          setFooterText("Preset slot is empty.");
          return;
        }
        bool svx = activeQuickActionIsSvxlink; bool dvsAction = activeQuickActionIsDvswitch;
        quickActionPopupOpen = false; requestRedraw(); startQuickActionTask(i, svx, dvsAction);
        return;
      }
    }

    quickActionPopupOpen = false;

    requestRedraw();
    return;
  }

  if (adsbInfoPopupOpen) {
    adsbInfoPopupOpen = false;
    selectedAdsbAircraftIndex = -1;
    adsbInfoPopupScrollLines = 0;
    adsbInfoPopupMaxScrollLines = 0;
    adsbInfoPopupPageStepLines = 1;
    requestRedraw();
    return;
  }

  if (detailPopupOpen) {
    detailPopupOpen = false;
    selectedHeardIndex = -1;
    detailInfoPopupScrollLines = 0;
    detailInfoPopupMaxScrollLines = 0;
    detailInfoPopupPageStepLines = 1;
    requestRedraw();
    return;
  }


  if (y <= UY(32)) {
    const int tabGap = UW(4);
    const int tabW = UW(54);
    const int startX = UX(6);
    const bool showApTab = setupRequired && apModeActive;
    const bool showStatTab = !showApTab;

    const int clockW = UW(68);
    const int clockH = UH(24);
    const int clockX = UX(246);
    const int clockY = UY(6);

    if (x >= clockX && x < clockX + clockW && y >= clockY && y < clockY + clockH) {
      previousPage = currentPage;
      currentPage = PAGE_ABOUT;
      requestRedraw();
      return;
    }

    int tabIndex = -1;
    for (int i = 0; i < 4; i++) {
      int tabX = startX + i * (tabW + tabGap);
      if (x >= tabX && x < tabX + tabW) {
        tabIndex = i;
        break;
      }
    }

    if (isCurrentWatchHamqsl() || isCurrentWatchScreenMirror()) {
      if (tabIndex == 0) {
        if (svxlinkFeatureEnabled() || aprsFeatureEnabled() || weatherFeatureEnabled() || hamqslFeatureEnabled() || adsbFeatureEnabled() || screenMirrorFeatureEnabled()) {
          watchSourcePopupTargetPage = PAGE_LIVE;
          watchSourcePopupOpen = true;
          requestRedraw();
          return;
        }
        currentPage = PAGE_LIVE;
      }
      else if (tabIndex == 1) currentPage = PAGE_STATUS;
      else if (tabIndex == 2 && showApTab) currentPage = PAGE_AP;
      else if (tabIndex == 2 && showStatTab) currentPage = PAGE_INFO;
      else return;

      requestRedraw();
      return;
    }

    if (tabIndex == 0) {
      if (svxlinkFeatureEnabled() || aprsFeatureEnabled() || weatherFeatureEnabled() || hamqslFeatureEnabled() || adsbFeatureEnabled() || screenMirrorFeatureEnabled()) {
        watchSourcePopupTargetPage = PAGE_LIVE;
        watchSourcePopupOpen = true;
        requestRedraw();
        return;
      }
      currentPage = PAGE_LIVE;
    }
    else if (tabIndex == 1) {
      currentPage = PAGE_LAST;
      if (isCurrentWatchWeather() && weatherConfigured()) {
        fetchWeatherForecastData();
      }
    }
    else if (tabIndex == 2) currentPage = PAGE_STATUS;
    else if (tabIndex == 3 && showApTab) currentPage = PAGE_AP;
    else if (tabIndex == 3 && showStatTab) currentPage = PAGE_INFO;
    else return;

    requestRedraw();
    return;
  }

  if (!setupRequired && currentPage == PAGE_LIVE) {
    if (isCurrentWatchScreenMirror()) {
      if (screenMirrorHandleTouch(x, y)) return;
      return;
    }
    if (isCurrentWatchWeather()) {
      if (pointInRect(x, y, UX(222), UY(44), UW(78), UH(22))) {
        weatherState.lastAttemptMillis = 0;
        bool refreshed = fetchWeatherData();
        if (refreshed) setFooterText("Weather refresh requested", true);
        else if (weatherState.lastHttpCode) setFooterText("Weather HTTP: " + String(weatherState.lastHttpCode), false);
        requestRedraw();
        return;
      }
    } else if (isCurrentWatchHamqsl()) {
      if (pointInRect(x, y, UX(222), UY(44), UW(78), UH(22))) {
        hamqslState.lastAttemptMillis = 0;
        bool refreshed = fetchHamqslData();
        if (refreshed) setFooterText("HAMQSL refresh requested", true);
        else if (hamqslState.error.length()) setFooterText(hamqslState.error, false);
        else if (hamqslState.lastHttpCode) setFooterText("HAMQSL HTTP: " + String(hamqslState.lastHttpCode), false);
        requestRedraw();
        return;
      }
    } else if (isCurrentWatchAprs()) {
      if (pointInRect(x, y, UX(222), UY(44), UW(78), UH(22))) {
        aprsState.lastSuccessMillis = 0;
        lastPoll = 0;
        bool refreshed = fetchAprsData(true);
        if (refreshed) setFooterText("APRS refresh requested", true);
        else if (aprsState.error.length()) setFooterText(aprsState.error, false);
        requestRedraw();
        return;
      }
    } else if (isCurrentWatchAdsb()) {
      if (pointInRect(x, y, UX(222), UY(44), UW(78), UH(22))) {
        adsbState.lastAttemptMillis = 0;
        bool refreshed = fetchAdsbData(true);
        if (refreshed) setFooterText("ADSB refresh requested", true);
        else if (adsbState.error.length()) setFooterText(adsbState.error, false);
        requestRedraw();
        return;
      }
    } else if (isCurrentWatchDvswitch()) {
      String modeLabel;
      if (liveModeButtonTouchHit(x, y, modeLabel)) {
        openModeConfirmPopup(modeLabel, true);
        return;
      }
      if (pointInRect(x, y, UX(112), UY(190), UW(96), UH(24))) {
        if (!hasConfiguredQuickActions(false, true)) { setFooterText("No DVSwitch target presets are configured yet."); return; }
        activeQuickActionIsSvxlink = false; activeQuickActionIsDvswitch = true; quickActionPopupOpen = true; requestRedraw(); return;
      }
    } else if (isCurrentWatchSvxlink()) {
      if (svxlinkAprsAlertVisible() && pointInRect(x, y, UX(172), UY(44), UW(48), UH(22))) {
        openSvxlinkAprsCommentPopup();
        return;
      }
      if (pointInRect(x, y, UX(226), UY(44), UW(76), UH(22))) {
        if (!hasConfiguredQuickActions(true)) {
          setFooterText("No SVXLink actions are configured yet.");
          return;
        }
        activeQuickActionIsSvxlink = true; activeQuickActionIsDvswitch = false;
        quickActionPopupOpen = true;
        requestRedraw();
        return;
      }
    } else {
      String modeLabel;
      if (liveModeButtonTouchHit(x, y, modeLabel)) {
        openModeConfirmPopup(modeLabel);
        return;
      }

      if (pointInRect(x, y, UX(112), UY(190), UW(96), UH(24))) {
        if (normalizedBackend() == "pistaros") {
          showPiStarControls(true);
          return;
        }
        if (!hasConfiguredQuickActions(false)) {
          setFooterText("No quick actions are configured yet.");
          return;
        }
        activeQuickActionIsSvxlink = false; activeQuickActionIsDvswitch = false;
        quickActionPopupOpen = true;
        requestRedraw();
        return;
      }
    }
  }

  if (!setupRequired && currentPage == PAGE_LAST && isCurrentWatchWeather()) {
    if (pointInRect(x, y, UX(222), UY(44), UW(78), UH(22))) {
      weatherState.lastAttemptMillis = 0;
      bool refreshed = fetchWeatherData();
      if (refreshed) setFooterText("Weather refresh requested", true);
      else if (weatherState.lastHttpCode) setFooterText("Weather HTTP: " + String(weatherState.lastHttpCode), false);
      else if (weatherState.forecastError.length()) setFooterText(weatherState.forecastError, false);
      else if (weatherState.forecastLastHttpCode) setFooterText("Forecast HTTP: " + String(weatherState.forecastLastHttpCode), false);
      else setFooterText("Weather refresh failed", false);
      requestRedraw();
      return;
    }
    return;
  }

  if (!setupRequired && currentPage == PAGE_LAST && isCurrentWatchHamqsl()) {
    if (pointInRect(x, y, UX(222), UY(44), UW(78), UH(22))) {
      hamqslState.lastAttemptMillis = 0;
      bool refreshed = fetchHamqslData();
      if (refreshed) setFooterText("HAMQSL refresh requested", true);
      else if (hamqslState.error.length()) setFooterText(hamqslState.error, false);
      else if (hamqslState.lastHttpCode) setFooterText("HAMQSL HTTP: " + String(hamqslState.lastHttpCode), false);
      requestRedraw();
      return;
    }
    return;
  }

  if (!setupRequired && currentPage == PAGE_LAST && isCurrentWatchAprs()) {
    if (tryOpenAprsRadarStationPopup(x, y)) return;
    return;
  }

  if (!setupRequired && currentPage == PAGE_LAST && isCurrentWatchAdsb()) {
    if (tryOpenAdsbRadarAircraftPopup(x, y)) return;
    if (pointInRect(x, y, UX(222), UY(44), UW(78), UH(22))) {
      adsbState.lastAttemptMillis = 0;
      bool refreshed = fetchAdsbData(true);
      if (refreshed) setFooterText("ADSB refresh requested", true);
      else if (adsbState.error.length()) setFooterText(adsbState.error, false);
      requestRedraw();
      return;
    }
    return;
  }

  if (currentPage == PAGE_LAST)
 {
    if (isSvxlinkBackend()) {
      normalizeSvxlinkHeardBrowseState();

      int pageCount = heardCount > 0 ? ((heardCount + LAST_HEARD_ROWS_PER_PAGE - 1) / LAST_HEARD_ROWS_PER_PAGE) : 0;
      if (pointInRect(x, y, UX(14), UY(76), UW(24), UH(20))) {
        if (lastHeardPageIndex > 0) {
          lastHeardPageIndex--;
          requestRedraw();
        }
        return;
      }
      if (pointInRect(x, y, UX(282), UY(76), UW(24), UH(20))) {
        if ((lastHeardPageIndex + 1) < pageCount) {
          lastHeardPageIndex++;
          requestRedraw();
        }
        return;
      }

      int pageStart = lastHeardPageIndex * LAST_HEARD_ROWS_PER_PAGE;
      int rows = max(0, min((int)LAST_HEARD_ROWS_PER_PAGE, heardCount - pageStart));
      for (int row = 0; row < rows; row++) {
        int rowY = UY(104) + (row * UH(28));
        if (x >= UX(14) && x <= SCREEN_W - UX(14) && y >= rowY && y <= rowY + UH(24)) {
          selectedHeardIndex = pageStart + row;
          detailInfoPopupScrollLines = 0;
          detailInfoPopupMaxScrollLines = 0;
          detailInfoPopupPageStepLines = 1;
          detailPopupOpen = true;
          requestRedraw();
          return;
        }
      }
      return;
    }

    normalizeLastHeardBrowseState();

    if (pointInRect(x, y, UX(14), UY(76), UW(24), UH(20))) {
      if (lastHeardPageIndex > 0) {
        lastHeardPageIndex--;
        requestRedraw();
      }
      return;
    }
    if (pointInRect(x, y, UX(44), UY(76), UW(68), UH(20))) {
      lastHeardFilter = (LastHeardFilter)(((int)lastHeardFilter + 1) % 7);
      lastHeardPageIndex = 0;
      requestRedraw();
      return;
    }
    if (pointInRect(x, y, UX(118), UY(76), UW(96), UH(20))) {
      lastHeardSort = (LastHeardSort)(((int)lastHeardSort + 1) % 3);
      lastHeardPageIndex = 0;
      requestRedraw();
      return;
    }

    int visibleIndices[MAX_HEARD];
    int visibleCount = buildLastHeardVisibleIndices(visibleIndices, MAX_HEARD);
    int pageCount = visibleCount > 0 ? ((visibleCount + LAST_HEARD_ROWS_PER_PAGE - 1) / LAST_HEARD_ROWS_PER_PAGE) : 0;
    if (pointInRect(x, y, UX(282), UY(76), UW(24), UH(20))) {
      if ((lastHeardPageIndex + 1) < pageCount) {
        lastHeardPageIndex++;
        requestRedraw();
      }
      return;
    }

    int pageStart = lastHeardPageIndex * LAST_HEARD_ROWS_PER_PAGE;
    int rows = max(0, min((int)LAST_HEARD_ROWS_PER_PAGE, visibleCount - pageStart));
    for (int row = 0; row < rows; row++) {
      int rowY = UY(104) + (row * UH(28));
      if (x >= UX(14) && x <= SCREEN_W - UX(14) && y >= rowY && y <= rowY + UH(24)) {
        selectedHeardIndex = visibleIndices[pageStart + row];
        detailInfoPopupScrollLines = 0;
        detailInfoPopupMaxScrollLines = 0;
        detailInfoPopupPageStepLines = 1;
        detailPopupOpen = true;
        requestRedraw();
        return;
      }
    }
  }

  if (currentPage == PAGE_STATUS) {
    if (x >= BRIGHT_SLIDER_X && x <= BRIGHT_SLIDER_X + BRIGHT_SLIDER_W &&
        y >= BRIGHT_SLIDER_Y - UH(8) && y <= BRIGHT_SLIDER_Y + BRIGHT_SLIDER_H + UH(8)) {
      setBrightnessFromTouchX(x);
      applyBrightness();
      saveConfigToFile();
      requestRedraw();
      return;
    }
  }
}

void initBacklight() {
#if DISPLAY_BACKEND_IS_DESKTOP

#elif DISPLAY_BACKEND_IS_WS_RGB_800_480
  ws8048Backlight(255);
#else
  pinMode(TFT_BL, OUTPUT);
  digitalWrite(TFT_BL, TFT_BACKLIGHT_ON);
#endif
}

static void deselectSpiDevices() {
#if DISPLAY_BACKEND == DISPLAY_BACKEND_2432S028R
  pinMode(TFT_CS, OUTPUT);
  pinMode(SD_CS, OUTPUT);
  digitalWrite(TFT_CS, HIGH);
  digitalWrite(SD_CS, HIGH);
  #if !MMDVM_CYD_NO_TOUCH
    pinMode(TOUCH_CS, OUTPUT);
    digitalWrite(TOUCH_CS, HIGH);
  #endif
#elif DISPLAY_BACKEND_IS_WS_TOUCH_LCD_2_8
  pinMode(TFT_CS, OUTPUT);
  digitalWrite(TFT_CS, HIGH);
  #if !WS28_USE_SD_MMC
    pinMode(SD_CS, OUTPUT);
    digitalWrite(SD_CS, HIGH);
  #endif
#elif DISPLAY_BACKEND_IS_WS_RGB_800_480 && !WS8048_USE_SD_MMC
  #if WS8048_SD_SPI_CS >= 0
    pinMode(WS8048_SD_SPI_CS, OUTPUT);
    digitalWrite(WS8048_SD_SPI_CS, HIGH);
  #endif
#endif
}

void setup() {
#if DISPLAY_BACKEND_IS_DESKTOP
  desktopTrace("[DESKTOP] setup: entered.\n");
#endif
  Serial.begin(115200);
#if MMDVM_CYD_BUTTON_NAV || MMDVM_CYD_DEEP_SLEEP
  gpio_deep_sleep_hold_dis();
  rtc_gpio_hold_dis((gpio_num_t)CYD_RGB_LED_RED_PIN);
  gpio_hold_dis((gpio_num_t)CYD_RGB_LED_RED_PIN);
  gpio_hold_dis((gpio_num_t)CYD_RGB_LED_GREEN_PIN);
  gpio_hold_dis((gpio_num_t)CYD_RGB_LED_BLUE_PIN);
  if (TFT_BL >= 0) gpio_hold_dis((gpio_num_t)TFT_BL);
  pinMode(CYD_RGB_LED_RED_PIN, OUTPUT);
  pinMode(CYD_RGB_LED_GREEN_PIN, OUTPUT);
  pinMode(CYD_RGB_LED_BLUE_PIN, OUTPUT);
  digitalWrite(CYD_RGB_LED_RED_PIN, HIGH);
  digitalWrite(CYD_RGB_LED_GREEN_PIN, HIGH);
  digitalWrite(CYD_RGB_LED_BLUE_PIN, HIGH);
  pinMode(CYD_BOOT_BUTTON_PIN, INPUT_PULLUP);
  cydDeepSleepWakeButtonConsumed = prepareCydDeepSleepWake();
  cydRgbLedSet(CYD_RGB_LED_ON, 0, 0);
  cydButtonIsrPressed = digitalRead(CYD_BOOT_BUTTON_PIN) == LOW;
  cydButtonIsrLongPressHandled = cydDeepSleepWakeButtonConsumed;
  cydButtonIsrPressedAt = millis();
  cydButtonIsrLastEdgeAt = millis() - CYD_BUTTON_DEBOUNCE_MS;
  attachInterrupt(digitalPinToInterrupt(CYD_BOOT_BUTTON_PIN), cydBootButtonISR, CHANGE);
#endif
#if DISPLAY_BACKEND_IS_DESKTOP
  desktopTrace("[DESKTOP] setup: Serial.begin done.\n");
#else
  delay(300);
#endif
  Serial.println();
  Serial.println("Boot start");
  Serial.printf("Firmware build: %s\n", MMDVM_BUILD_TAG);
#ifndef USE_DESKTOP
  Serial.println("Traffic mode: ASYNC 8 KB worker + 16 KB TLS reserve (UI stays responsive)");
#endif
  Serial.printf("Reset reason CPU0: %d\n", (int)rtc_get_reset_reason(0));
  if (!initDramSaverHeapStorage()) {
    Serial.println("[ERROR][RAM] Required display record storage allocation failed; restarting.");
    delay(1000);
#if !DISPLAY_BACKEND_IS_DESKTOP
    ESP.restart();
#else
    return;
#endif
  }
#if DISPLAY_BACKEND_IS_DESKTOP
  desktopTrace("[DESKTOP] setup: first Serial output done.\n");
#endif
#if DISPLAY_BACKEND_IS_DESKTOP
  desktopTrace("[DESKTOP] setup: first web-log output done.\n");
#endif

  if (!networkMutex) networkMutex = xSemaphoreCreateRecursiveMutex();

#if ENABLE_PISTAR_TOUCH_SSH
  libssh_begin();
#endif

  initBacklight();
  deselectSpiDevices();

#if DISPLAY_BACKEND == DISPLAY_BACKEND_2432S028R || DISPLAY_BACKEND == DISPLAY_BACKEND_JC3248W535C
  sdSPI.begin(SD_SCLK, SD_MISO, SD_MOSI, SD_CS);
#elif DISPLAY_BACKEND_IS_WS_TOUCH_LCD_2_8 && !WS28_USE_SD_MMC
  sdSPI.begin(SD_SCLK, SD_MISO, SD_MOSI, SD_CS);
#elif DISPLAY_BACKEND_IS_WS_RGB_800_480 && !WS8048_USE_SD_MMC
  sdSPI.setHwCs(false);
  sdSPI.begin(SD_SCLK, SD_MISO, SD_MOSI, WS8048_SD_SPI_CS);
#endif

  setDefaultTheme();

#if DISPLAY_BACKEND_IS_DESKTOP
  desktopTrace("[DESKTOP] setup: calling tft.init()/SDL_Init.\n");
#endif
  tft.init();
#if DISPLAY_BACKEND_IS_DESKTOP
  desktopTrace("[DESKTOP] setup: tft.init()/SDL_Init complete.\n");
#endif
  tft.setRotation(DISPLAY_ROTATION_NORMAL);

#if DISPLAY_BACKEND == DISPLAY_BACKEND_2432S028R
  Serial.printf("CYD TFT controller: %s\n", DISPLAY_CONTROLLER_NAME);
  #if MMDVM_CYD_NO_TOUCH
    Serial.println("CYD touch disabled.");
  #else
    Serial.printf("CYD touch transform: swap_xy=%d flip_x=%d flip_y=%d raw_x=%d..%d raw_y=%d..%d\n",
                  TOUCH_SWAP_XY, TOUCH_FLIP_X, TOUCH_FLIP_Y,
                  touchMinX, touchMaxX, touchMinY, touchMaxY);
  #endif
  #if MMDVM_CYD_BUTTON_NAV
    Serial.println("CYD BOOT page navigation enabled.");
  #endif
  #if MMDVM_CYD_DEEP_SLEEP
    Serial.println("CYD BOOT 3-second deep sleep/wake enabled.");
  #endif
  Serial.printf("TFT_eSPI runtime size after rotation: %d x %d, expected: %d x %d\n",
                tft.width(), tft.height(), SCREEN_W, SCREEN_H);
  if (tft.width() != SCREEN_W || tft.height() != SCREEN_H) {
    Serial.println("WARNING: TFT_eSPI User_Setup.h controller/geometry does not match this sketch. Select ILI9341 or ST7789 in the companion User_Setup.h and keep TFT_WIDTH/TFT_HEIGHT at 240x320 for this CYD layout.");
  }
#endif

#if DISPLAY_BACKEND_IS_WS_RGB_800_480 || DISPLAY_BACKEND_IS_WS_TOUCH_LCD_2_8
  Serial.printf("%s controller: %s, runtime size: %d x %d\n", USER_SETUP_INFO, DISPLAY_CONTROLLER_NAME, tft.width(), tft.height());
#endif

#if DISPLAY_BACKEND_IS_DESKTOP
  Serial.printf("Desktop controller: %s, runtime size: %d x %d\n", DISPLAY_CONTROLLER_NAME, tft.width(), tft.height());
#endif

#if DISPLAY_BACKEND == DISPLAY_BACKEND_JC3248W535C
  jc3248InitLvglBridge();
#elif DISPLAY_BACKEND_IS_WS_RGB_800_480
  ws8048InitLvglBridge();
#elif DISPLAY_BACKEND_IS_WS_TOUCH_LCD_2_8
  ws28InitLvglBridge();
#endif
  animateBootProgress("POWERING DISPLAY", 0, 14, 24);

#if DISPLAY_BACKEND == DISPLAY_BACKEND_2432S028R || DISPLAY_BACKEND_IS_WS_TOUCH_LCD_2_8
  deselectSpiDevices();
#endif
#if DISPLAY_BACKEND_IS_WS_RGB_800_480
  #if WS8048_USE_SD_MMC
    ws8048SdCardEnable(false);
  #else
    ws8048SdCardEnable(true);
  #endif
#endif
#if DISPLAY_BACKEND_IS_DESKTOP
  bool sdMounted = SD.begin();
#elif DISPLAY_BACKEND_IS_WS_RGB_800_480 && WS8048_USE_SD_MMC
  bool sdMounted = SD_MMC.setPins(SD_SCLK, SD_MOSI, SD_MISO) && SD_MMC.begin("/sdcard", true, false);
#elif DISPLAY_BACKEND_IS_WS_TOUCH_LCD_2_8 && WS28_USE_SD_MMC
  delay(50);
  Serial.printf("[INFO][SD] SDIO pins CLK=%d CMD=%d D0=%d D1=%d D2=%d D3=%d.\n",
                WS28_SD_CLK, WS28_SD_CMD, WS28_SD_D0, WS28_SD_D1, WS28_SD_D2, WS28_SD_D3);
  bool sdMounted = false;
  #if defined(WS28_SD_D1) && defined(WS28_SD_D2) && defined(WS28_SD_D3)
    Serial.println("[INFO][SD] Trying SD_MMC 4-bit mode.");
    sdMounted = SD_MMC.setPins(WS28_SD_CLK, WS28_SD_CMD, WS28_SD_D0, WS28_SD_D1, WS28_SD_D2, WS28_SD_D3) &&
                SD_MMC.begin("/sdcard", false, false);
    if (!sdMounted) {
      Serial.println("[WARN][SD] SD_MMC 4-bit mount failed; retrying 1-bit mode on CLK/CMD/D0.");
      SD_MMC.end();
      delay(100);
      sdMounted = SD_MMC.setPins(WS28_SD_CLK, WS28_SD_CMD, WS28_SD_D0, -1, -1, -1) &&
                  SD_MMC.begin("/sdcard", true, false);
    }
  #else
    Serial.println("[INFO][SD] Trying SD_MMC 1-bit mode.");
    sdMounted = SD_MMC.setPins(WS28_SD_CLK, WS28_SD_CMD, WS28_SD_D0, -1, -1, -1) && SD_MMC.begin("/sdcard", true, false);
  #endif
#elif DISPLAY_BACKEND_IS_WS_RGB_800_480
  bool sdMounted = SD.begin(WS8048_SD_SPI_CS, sdSPI, 8000000);
#else
  bool sdMounted = SD.begin(SD_CS, sdSPI, 10000000);
#endif
#if DISPLAY_BACKEND == DISPLAY_BACKEND_2432S028R
  Serial.printf("[SD][CYD][ISO] SD mount: %s\n", sdMounted ? "OK" : "FAILED");
#endif
  if (!sdMounted) {
#if DISPLAY_BACKEND_IS_WS_RGB_800_480
    const esp_partition_t* part = esp_partition_find_first(ESP_PARTITION_TYPE_DATA, ESP_PARTITION_SUBTYPE_DATA_SPIFFS, "spiffs");
    rgbFlashMounted = part && part->address == 0x790000 && part->size == 0x860000 && LittleFS.begin(false);
    activeStorageLabel = rgbFlashMounted ? "FLASH" : "NONE";
    animateBootProgress(rgbFlashMounted ? "LittleFS ready" : "No SD or LittleFS", 14, 38, 18);
#else
    activeStorageLabel = "FLASH";
    animateBootProgress("SD mount failed / using FLASH", 14, 38, 18);
#endif
  } else {
    activeStorageLabel = "SD";
    animateBootProgress("SD CARD READY", 14, 38, 18);
  }

  PiStarAdmin::load();
  if (PiStarAdmin::importBlocked) {
    animateBootProgress("WebUI off: remove pistar-admin.txt", 14, 38, 18);
  }
  bool configOk = loadConfig();
  configOkState = configOk;
#if MMDVM_ENABLE_AUTOBAHN_TRAFFIC
  resetTrafficState();
#endif
  setupRequired = !configOk;
  if (!configOk) {
    animateBootProgress("Config missing / invalid", 38, 62, 18);
  } else {
    animateBootProgress("CONFIG LOADED", 38, 62, 18);
  }

  tft.fillRoundRect(UX(92), UY(142), UW(136), UH(28), UR(8), theme.panel);
  tft.drawRoundRect(UX(92), UY(142), UW(136), UH(28), UR(8), theme.accent);
  tft.setTextFont(2);
  tft.setTextColor(theme.accent, theme.panel);
  tft.setTextDatum(MC_DATUM);
  tft.drawString(getDeviceCallsign(), SCREEN_W / 2, UY(156));
  tft.setTextDatum(TL_DATUM);

  lastLiveActiveState = isLiveActive();
  lastInteractionMillis = millis();

#if DISPLAY_BACKEND == DISPLAY_BACKEND_2432S028R
  #if MMDVM_CYD_NO_TOUCH
    animateBootProgress("BOOT BUTTON READY", 62, 78, 18);
  #else
    touchSPI.begin(TOUCH_CLK, TOUCH_MISO, TOUCH_MOSI, TOUCH_CS);
    ts.begin(touchSPI);
    ts.setRotation(DISPLAY_ROTATION_NORMAL);
    #if MMDVM_CYD_BUTTON_NAV
      animateBootProgress("TOUCH + BOOT BUTTON READY", 62, 78, 18);
    #else
      animateBootProgress("TOUCH ONLINE", 62, 78, 18);
    #endif
  #endif
#elif DISPLAY_BACKEND == DISPLAY_BACKEND_JC3248W535C
  ts.begin(touchSPI);
  ts.setRotation(DISPLAY_ROTATION_NORMAL);
  animateBootProgress("TOUCH ONLINE", 62, 78, 18);
#elif DISPLAY_BACKEND_IS_WS_RGB_800_480
  ts.begin(touchSPI);
  ts.setRotation(DISPLAY_ROTATION_NORMAL);
  animateBootProgress("TOUCH ONLINE", 62, 78, 18);
#elif DISPLAY_BACKEND_IS_WS_TOUCH_LCD_2_8
  ts.begin(touchSPI);
  ts.setRotation(DISPLAY_ROTATION_NORMAL);
  #if WS28_ENABLE_TOUCH
    animateBootProgress("TOUCH ONLINE", 62, 78, 18);
  #else
    animateBootProgress("TOUCH DISABLED", 62, 78, 18);
  #endif
#elif DISPLAY_BACKEND_IS_DESKTOP
  ts.begin(touchSPI);
  ts.setRotation(DISPLAY_ROTATION_NORMAL);
  animateBootProgress("MOUSE TOUCH ONLINE", 62, 78, 18);
#endif

  #if DISPLAY_BACKEND_IS_WS_TOUCH_LCD_2_8
    pinMode(TFT_BL, OUTPUT);
    digitalWrite(TFT_BL, TFT_BACKLIGHT_ON);
  #endif

  animateBootProgress("LINKING WIFI", 78, 88, 18);
  if (configOk && configLooksValid()) {
    connectWiFi(WIFI_CONNECT_TIMEOUT_MS);
  } else {
    wifiOk = false;
  }

  if (!configOk) {
    setupRequired = true;
    animateBootProgress("STARTING SETUP AP", 88, 94, 18);
    startSetupAccessPoint();
    currentPage = PAGE_AP;
    previousPage = PAGE_AP;
  } else if (!wifiOk) {
#if START_SETUP_AP_ON_WIFI_LOSS
    setupRequired = true;
    animateBootProgress("STARTING SETUP AP", 88, 94, 18);
    startSetupAccessPoint();
    currentPage = PAGE_AP;
    previousPage = PAGE_AP;
#else
    setupRequired = false;
    animateBootProgress("WIFI OFFLINE / RETRYING", 88, 94, 18);
    lastWifiRetryMillis = millis() - WIFI_RETRY_INTERVAL_MS;
#endif
  } else {
    setupRequired = false;
  }
  setupWebServer();
  screenMirrorBeginIfNeeded();

  animateBootProgress(wifiOk ? "BOOT COMPLETE" : (apModeActive ? "SETUP AP READY" : "BOOT COMPLETE / OFFLINE"), 94, 100, 18);

#if DISPLAY_BACKEND_IS_DESKTOP
  Serial.println("[DESKTOP] post-boot: footer");
  setFooterText(String("Desktop Web UI: ") + server.localUrl());

  Serial.println("[DESKTOP] post-boot: display settings");
  if (!setupRequired) applyStartPageAfterBoot();
  applyDisplaySettings();

  if (setupRequired || apModeActive) {
    Serial.println("[DESKTOP] post-boot: safe setup/AP page");
    drawDesktopBootReadyPage();
    lastRenderedPage = PAGE_AP;
  } else {
    Serial.println("[DESKTOP] post-boot: normal first page");
    tft.fillScreen(theme.bg);
    requestRedraw();
    redrawCurrentPage(true);
  }

  lastHeaderClock = getHeaderTimeText();
  uiDirty = false;
  footerDirty = false;
  headerClockDirty = false;
  scrollingTextDirty = false;
  Serial.println("[DESKTOP] post-boot: complete");
#else
  delay(350);

  setFooterText(wifiOk ? ("Web UI: http://" + WiFi.localIP().toString() + "/") : (apModeActive ? ("Setup required: " + apSsid + " / http://" + WiFi.softAPIP().toString() + "/") : "Wi-Fi failed, retrying..."));

  if (!setupRequired) applyStartPageAfterBoot();

  applyDisplaySettings();
  tft.fillScreen(theme.bg);

  requestRedraw();
  redrawCurrentPage(true);
  lastHeaderClock = getHeaderTimeText();
  uiDirty = false;
#endif
}

void loop() {
#if MMDVM_CYD_BUTTON_NAV || MMDVM_CYD_DEEP_SLEEP
  serviceCydRgbLed();
#endif
#if DISPLAY_BACKEND_IS_DESKTOP
  static unsigned long lastDesktopSafeDraw = 0;
  static unsigned long lastDesktopSafeLog = 0;
  desktopPollEventsOnly();
  if (setupRequired || apModeActive) {
    if (millis() - lastDesktopSafeDraw >= 250UL || uiDirty || footerDirty || headerClockDirty || scrollingTextDirty) {
      lastDesktopSafeDraw = millis();
      drawDesktopBootReadyPage();
      uiDirty = false;
      footerDirty = false;
      headerClockDirty = false;
      scrollingTextDirty = false;
    }
    if (millis() - lastDesktopSafeLog >= 5000UL) {
      lastDesktopSafeLog = millis();
      if (desktopVerboseTraceEnabled()) Serial.println("[DESKTOP] safe setup/AP loop active");
    }
    handleWebClientSafely();
    screenMirrorService();
    return;
  }
#endif

#if DISPLAY_BACKEND_IS_DESKTOP
  static bool desktopLoopModeLogged = false;
  const char* desktopNetworkEnv = std::getenv("MMDVM_DESKTOP_NETWORK");
  const bool desktopNetworkEnabled = !(desktopNetworkEnv && std::strcmp(desktopNetworkEnv, "0") == 0);
  if (!desktopLoopModeLogged) {
    desktopLoopModeLogged = true;
    if (desktopNetworkEnabled) Serial.println("[DESKTOP] firmware network polling enabled; set MMDVM_DESKTOP_NETWORK=0 for UI-only mode");
    else Serial.println("[DESKTOP] interactive UI loop active; network/WebServer/SSH polling is skipped");
  }
  if (!desktopNetworkEnabled) {
    static bool desktopUiHandleTouchTraced = false;
    if (!desktopUiHandleTouchTraced) desktopTrace("[DESKTOP] UI loop: before handleTouch.\n");
    #if MMDVM_CYD_BUTTON_NAV || MMDVM_CYD_DEEP_SLEEP
      handleCydBootButton();
    #endif
    #if !MMDVM_CYD_NO_TOUCH
    handleTouch();
    #endif
    if (!desktopUiHandleTouchTraced) {
      desktopTrace("[DESKTOP] UI loop: handleTouch returned.\n");
      desktopUiHandleTouchTraced = true;
    }

    if (cfg.screensaverEnabled && !screensaverActive && millis() - lastInteractionMillis >= cfg.screensaverTimeoutMs) {
      setScreensaverActive(true);
    }

    if (screensaverActive && millis() - lastScreensaverFrameMillis >= 60000) {
      lastScreensaverFrameMillis = millis();
      requestRedraw();
    }

    bool liveActiveNow = isLiveActive();
    if (liveActiveNow != lastLiveActiveState) {
      lastLiveActiveState = liveActiveNow;
      if (currentPage == PAGE_LIVE) requestRedraw();
    }

    if (!screensaverActive && millis() - lastClockCheck >= 5000) {
      lastClockCheck = millis();
      String nowClock = getHeaderTimeText();
      if (nowClock != lastHeaderClock) {
        lastHeaderClock = nowClock;
        headerClockDirty = true;
      }
    }

#if MMDVM_ENABLE_AUTOBAHN_TRAFFIC
    if (!screensaverActive && cfg.trafficEnabled && millis() - lastTrafficFooterFrameMs >= SCROLL_TEXT_STEP_MS) {
      lastTrafficFooterFrameMs = millis();
      footerDirty = true;
    }
#endif

    if (!screensaverActive && scrollingTextActiveFrame &&
        !detailPopupOpen && !modeConfirmPopupOpen && !quickActionPopupOpen && !watchSourcePopupOpen && !aprsCommentPopupOpen && !alertToastVisible() &&
        (currentPage == PAGE_LIVE || currentPage == PAGE_LAST) &&
        millis() - lastScrollingTextFrameMs >= SCROLL_TEXT_STEP_MS) {
      lastScrollingTextFrameMs = millis();
      scrollingTextDirty = true;
    }

    if (!uiDirty && !screensaverActive && (headerClockDirty || footerDirty || scrollingTextDirty)) {
      bool partialDone = false;

      if (headerClockDirty) {
        drawHeaderClockBox();
        headerClockDirty = false;
        partialDone = true;
      }

      if (footerDirty) {
        drawFooter();
        footerDirty = false;
        partialDone = true;
      }

      if (scrollingTextDirty) {
        scrollingTextActiveFrame = false;
        if (redrawScrollingTextAreasForCurrentPage()) {
          scrollingTextDirty = false;
          partialDone = true;
        } else {
          requestRedraw();
        }
      }

      if (partialDone) tft.flush();
    }

    if (uiDirty || footerDirty || headerClockDirty || scrollingTextDirty) {
      redrawCurrentPage(uiDirty);
      footerDirty = false;
      headerClockDirty = false;
      scrollingTextDirty = false;
      uiDirty = false;
    }
    return;
  }
#endif

  #if MMDVM_CYD_BUTTON_NAV || MMDVM_CYD_DEEP_SLEEP
    handleCydBootButton();
  #endif
  #if !MMDVM_CYD_NO_TOUCH
  handleTouch();
  #endif
#if DISPLAY_BACKEND == DISPLAY_BACKEND_JC3248W535C
  jc3248HandleLvgl();
#elif DISPLAY_BACKEND_IS_WS_RGB_800_480
  ws8048HandleLvgl();
#elif DISPLAY_BACKEND_IS_WS_TOUCH_LCD_2_8
  ws28HandleLvgl();
#endif
  handleWebClientSafely();
  screenMirrorService();

  if (otaUpdateSuccessful && otaRestartAt && millis() >= otaRestartAt) {
    delay(150);
#ifndef USE_DESKTOP
    ESP.restart();
#else
    gDesktopRunning = false;
#endif
  }

  if (pendingConfigApply && millis() >= pendingConfigApplyAt) {
    pendingConfigApply = false;

    if (configOkState && configLooksValid()) {
      setupRequired = false;
      beginWiFiConnectAttempt(true);
    } else {
      wifiConnectInProgress = false;
      wifiOk = false;
      setupRequired = true;
      currentPage = PAGE_AP;
      startSetupAccessPoint();
      setFooterText(apModeActive ? ("Setup required: " + apSsid + " / http://" + WiFi.softAPIP().toString() + "/") : "Config saved from web");
      requestRedraw();
    }
  }

  if (millis() - lastWifiStateCheck >= 250) {
    lastWifiStateCheck = millis();

    bool configValidNow = configLooksValid();
    bool stationConnected = (WiFi.status() == WL_CONNECTED);

    if (!configValidNow) {
      wifiConnectInProgress = false;
      wifiOk = false;
      setupRequired = true;
      currentPage = PAGE_AP;
      if (!apModeActive) startSetupAccessPoint();
    } else {
      if (wifiConnectInProgress) {
        handleWiFiConnectProgress();
        stationConnected = (WiFi.status() == WL_CONNECTED);
      }

      if (stationConnected) {
        wifiOk = true;
        setupRequired = false;
        syncTimeIfNeeded();
        if (apModeActive) stopSetupAccessPoint();
      } else {
        wifiOk = false;
        if (setupRequired) {
          if (!apModeActive) startSetupAccessPoint();
        } else if (!wifiConnectInProgress && millis() - lastWifiRetryMillis >= WIFI_RETRY_INTERVAL_MS) {
          beginWiFiConnectAttempt(false);
        }
      }
    }
  }

  bool pageNeedsNetworkPolling = (currentPage == PAGE_LIVE || currentPage == PAGE_LAST);
  bool touchGraceActive = (millis() - lastInteractionMillis) < TOUCH_POLL_GRACE_MS;
  bool canPollNetwork = !setupRequired && wifiOk && !apModeActive && !wifiConnectInProgress;
  unsigned long normalPollInterval = isCurrentWatchAdsb() ? max((unsigned long)ADSB_REFRESH_SECONDS_MIN * 1000UL, (unsigned long)cfg.adsbRefreshSeconds * 1000UL) : (isCurrentWatchSvxlink() ? max(3000UL, (unsigned long)cfg.refreshMs) : (unsigned long)cfg.refreshMs);
  unsigned long screensaverPollInterval = isCurrentWatchAdsb() ? max(10000UL, (unsigned long)cfg.adsbRefreshSeconds * 1000UL) : (isCurrentWatchSvxlink() ? max(10000UL, (unsigned long)cfg.refreshMs) : (unsigned long)cfg.refreshMs);
  bool normalUiPoll = !screensaverActive && canPollNetwork && pageNeedsNetworkPolling && !touchGraceActive && millis() - lastPoll >= normalPollInterval;
  bool screensaverWakePoll = screensaverActive && canPollNetwork && millis() - lastPoll >= screensaverPollInterval;

  if (normalUiPoll) {
    lastPoll = millis();
    fetchAllData();
  } else if (screensaverWakePoll) {
    lastPoll = millis();
    if (isCurrentWatchWeather()) fetchWeatherData();
    else if (isCurrentWatchHamqsl()) fetchHamqslData();
    else if (isCurrentWatchAdsb()) fetchAdsbData(false);
    else if (isCurrentWatchSvxlink()) fetchSvxlinkData();
    else if (isCurrentWatchFrn()) frnService();
    else fetchLastHeard();
  }

  if (wifiOk && !setupRequired && !apModeActive) frnService();
  else if (frnState.connected) frnResetConnection(false);

  processRadioIdLookups();
  processTargetNameLookups();
  pollAlertDataIfDue();
#if MMDVM_ENABLE_AUTOBAHN_TRAFFIC
  pollTrafficDataIfDue();
#endif

  if (millis() - lastWeatherPollCheck >= 1000UL) {
    lastWeatherPollCheck = millis();
    if (wifiOk && !setupRequired && !apModeActive && weatherConfigured()) {
      unsigned long weatherRefreshMs = max(60000UL, (unsigned long)cfg.weatherRefreshMinutes * 60000UL);
      if (!weatherState.lastAttemptMillis || millis() - weatherState.lastAttemptMillis >= weatherRefreshMs) {
        fetchWeatherData();
      }
    }
  }

  if (millis() - lastHamqslPollCheck >= 1000UL) {
    lastHamqslPollCheck = millis();
    if (wifiOk && !setupRequired && !apModeActive && hamqslConfigured()) {
      unsigned long hamqslRefreshMs = max((unsigned long)HAMQSL_REFRESH_MINUTES_MIN * 60000UL, (unsigned long)cfg.hamqslRefreshMinutes * 60000UL);
      if (!hamqslState.lastAttemptMillis || millis() - hamqslState.lastAttemptMillis >= hamqslRefreshMs) {
        fetchHamqslData();
      }
    }
  }

  if (cfg.screensaverEnabled && !screensaverActive && millis() - lastInteractionMillis >= cfg.screensaverTimeoutMs) {
    setScreensaverActive(true);
  }

  if (screensaverActive && millis() - lastScreensaverFrameMillis >= 60000) {
    lastScreensaverFrameMillis = millis();
	requestRedraw();
  }

  bool liveActiveNow = isLiveActive();
  if (liveActiveNow != lastLiveActiveState) {
    lastLiveActiveState = liveActiveNow;
    if (currentPage == PAGE_LIVE) requestRedraw();
  }

  processModeToggleTaskResult();
  processQuickActionTaskResult();

  if (!screensaverActive && millis() - lastClockCheck >= 5000) {
    lastClockCheck = millis();
    String nowClock = getHeaderTimeText();
    if (nowClock != lastHeaderClock) {
      lastHeaderClock = nowClock;
      headerClockDirty = true;
    }
  }

#if MMDVM_ENABLE_AUTOBAHN_TRAFFIC
  if (!screensaverActive && cfg.trafficEnabled && millis() - lastTrafficFooterFrameMs >= SCROLL_TEXT_STEP_MS) {
    lastTrafficFooterFrameMs = millis();
    footerDirty = true;
  }
#endif

  if (!screensaverActive && scrollingTextActiveFrame &&
      !detailPopupOpen && !modeConfirmPopupOpen && !quickActionPopupOpen && !watchSourcePopupOpen && !aprsCommentPopupOpen && !alertToastVisible() &&
      (currentPage == PAGE_LIVE || currentPage == PAGE_LAST) &&
      millis() - lastScrollingTextFrameMs >= SCROLL_TEXT_STEP_MS) {
    lastScrollingTextFrameMs = millis();
    scrollingTextDirty = true;
  }

  if (!uiDirty && !screensaverActive && (headerClockDirty || footerDirty || scrollingTextDirty)) {
    bool partialDone = false;

    if (headerClockDirty) {
      drawHeaderClockBox();
      headerClockDirty = false;
      partialDone = true;
    }

    if (footerDirty) {
      drawFooter();
      footerDirty = false;
      partialDone = true;
    }

    if (scrollingTextDirty) {
      scrollingTextActiveFrame = false;
      if (redrawScrollingTextAreasForCurrentPage()) {
        scrollingTextDirty = false;
        partialDone = true;
      } else {
        requestRedraw();
      }
    }

#if DISPLAY_BACKEND_IS_GFX_COMPAT
    if (partialDone) tft.flush();
#endif
  }

  if (uiDirty || footerDirty || headerClockDirty || scrollingTextDirty) {
    redrawCurrentPage(uiDirty);
    footerDirty = false;
    headerClockDirty = false;
    scrollingTextDirty = false;
    uiDirty = false;
  }
}
