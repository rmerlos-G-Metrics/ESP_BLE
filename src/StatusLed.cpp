#include "StatusLed.h"
#include "Config.h"
#include <Adafruit_NeoPixel.h>

// Drive both GPIO 48 (v1.0) and GPIO 38 (v1.1) so the big RGB works on any S3 DevKitC-1
static Adafruit_NeoPixel rgb48(1, RGB_PIN_V10, NEO_GRB + NEO_KHZ800);
static Adafruit_NeoPixel rgb38(1, RGB_PIN_V11, NEO_GRB + NEO_KHZ800);

static LedState currentState = LED_BOOT;

static void setRawColor(uint8_t r, uint8_t g, uint8_t b) {
  rgb48.setPixelColor(0, rgb48.Color(r, g, b));
  rgb48.show();
  rgb38.setPixelColor(0, rgb38.Color(r, g, b));
  rgb38.show();
}

void ledInit() {
  rgb48.begin();
  rgb38.begin();
  rgb48.setBrightness(60); // Bright enough to see clearly without blinding
  rgb38.setBrightness(60);
  ledFlashColor(255, 0, 255, 400); // Magenta startup confirmation
}

void ledSetState(LedState state) {
  currentState = state;
}

void ledFlashColor(uint8_t r, uint8_t g, uint8_t b, uint16_t durationMs) {
  setRawColor(r, g, b);
  delay(durationMs);
}

void ledUpdate() {
  uint32_t now = millis();

  switch (currentState) {
    case LED_BOOT:
      setRawColor(255, 0, 255); // Magenta
      break;

    case LED_MEASURING: {
      // Rapid Yellow/Orange strobe (every 80ms)
      bool on = ((now / 80) % 2) == 0;
      setRawColor(on ? 255 : 40, on ? 160 : 10, 0);
      break;
    }

    case LED_ADVERTISING: {
      // Smooth Blue breathing wave (~1.5s cycle)
      float phase = (now % 1500) / 1500.0f;
      float wave = (sin(phase * 2.0f * PI - PI / 2.0f) + 1.0f) * 0.5f;
      uint8_t blue = (uint8_t)(20 + wave * 235);
      setRawColor(0, (uint8_t)(wave * 40), blue);
      break;
    }

    case LED_CONNECTED:
      // Solid bright Green
      setRawColor(0, 255, 0);
      break;

    case LED_SYNCING:
      // Bright White
      setRawColor(255, 255, 255);
      break;

    case LED_IDLE: {
      // Gentle Purple heartbeat pulse every 3 seconds so you know the board is alive
      uint32_t cycle = now % 3000;
      if (cycle < 250) {
        setRawColor(140, 0, 220);
      } else {
        setRawColor(8, 0, 15);
      }
      break;
    }
  }
}