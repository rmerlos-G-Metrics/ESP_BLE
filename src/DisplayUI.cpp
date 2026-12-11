#include "DisplayUI.h"
#include "Config.h"
#include "Logos.h"
#include "Sound.h"
#include "Telemetry.h"
#include "BleManager.h"

#include <Wire.h>
#include <U8g2lib.h>

static U8G2_SH1106_128X64_NONAME_F_HW_I2C u8g2(U8G2_R0, /* reset=*/ U8X8_PIN_NONE);

enum ReaderState {
  STATE_IDLE,
  STATE_SELF_TEST,
  STATE_WAIT_MEASURE,
  STATE_MEASURING,
  STATE_SHOW_RESULT,
  STATE_SHOW_ERROR,
  STATE_BLE_SYNC
};

enum NetworkIconState {
  NET_OFF,
  NET_ADVERTISING,
  NET_CONNECTED
};

static ReaderState currentState = STATE_IDLE;
static unsigned long stateStartTime = 0;

// Button tracking
static int lastRawButton = HIGH;
static int debouncedButton = HIGH;
static unsigned long lastDebounceTime = 0;
static unsigned long pressStartTime = 0;
static bool longPressTriggered = false;

// Measurement & animation timers
static float lastMeasuredIop = 0.0f;
static unsigned long lastTickTime = 0;
static bool blinkToggle = false;

// --- 7-Segment Drawing Helpers ---
// Bitmask order: 0b0gfedcba
static uint8_t getSegmentMask(char ch) {
  switch (ch) {
    case '0': return 0b00111111;
    case '1': return 0b00000110;
    case '2': return 0b01011011;
    case '3': return 0b01001111;
    case '4': return 0b01100110;
    case '5': return 0b01101101;
    case '6': return 0b01111101;
    case '7': return 0b00000111;
    case '8': return 0b01111111;
    case '9': return 0b01101111;
    case 'E': return 0b01111001;
    default:  return 0b00000000; // Blank
  }
}

static void drawSevenSegDigit(int x, int y, char ch, bool showDot) {
  const int w = 25; // Digit width
  const int h = 42; // Digit height
  const int t = 4;  // Segment thickness
  uint8_t mask = getSegmentMask(ch);

  if (mask & (1 << 0)) u8g2.drawBox(x + 3, y, w - 6, t);                   // a (top)
  if (mask & (1 << 1)) u8g2.drawBox(x + w - t, y + 3, t, h / 2 - 4);       // b (top-right)
  if (mask & (1 << 2)) u8g2.drawBox(x + w - t, y + h / 2 + 1, t, h / 2 - 4); // c (bottom-right)
  if (mask & (1 << 3)) u8g2.drawBox(x + 3, y + h - t, w - 6, t);           // d (bottom)
  if (mask & (1 << 4)) u8g2.drawBox(x, y + h / 2 + 1, t, h / 2 - 4);       // e (bottom-left)
  if (mask & (1 << 5)) u8g2.drawBox(x, y + 3, t, h / 2 - 4);               // f (top-left)
  if (mask & (1 << 6)) u8g2.drawBox(x + 3, y + h / 2 - t / 2, w - 6, t);   // g (middle)

  if (showDot) {
    u8g2.drawBox(x + w + 2, y + h - t, t, t); // Decimal point to bottom-right of digit
  }
}

static void drawThreeDigitDisplay(char d1, bool dp1, char d2, bool dp2, char d3, bool dp3) {
  drawSevenSegDigit(14, 19, d1, dp1);
  drawSevenSegDigit(50, 19, d2, dp2);
  drawSevenSegDigit(86, 19, d3, dp3);
}

// --- Top-Right Status Icons ---
static void drawStatusBar(NetworkIconState netState) {
  // 1. Battery Icon (Top-Right: x=108..126, y=2..11)
  u8g2.drawFrame(108, 2, 16, 9);
  u8g2.drawBox(124, 4, 2, 5);   // Battery positive terminal
  u8g2.drawBox(110, 4, 10, 5);  // ~80% charge fill

  // 2. Network / Signal Icon (Left of Battery: x=90..103, y=2..11)
  bool drawBars = true;
  if (netState == NET_ADVERTISING) {
    drawBars = ((millis() / 300) % 2 == 0); // Blink while advertising
  }

  if (drawBars) {
    // 3 ascending signal bars
    u8g2.drawBox(91, 8, 2, 3);
    u8g2.drawBox(95, 5, 2, 6);
    u8g2.drawBox(99, 2, 2, 9);
  }

  if (netState == NET_OFF) {
    // Diagonal slash indicating network is OFF
    u8g2.drawLine(90, 11, 102, 2);
  }
}

static void enterState(ReaderState nextState) {
  currentState = nextState;
  stateStartTime = millis();
  lastTickTime = 0;
  blinkToggle = true;

  if (nextState == STATE_IDLE) {
    bleStopAdvertising();
  } else if (nextState == STATE_SELF_TEST) {
    playOkSound();
  } else if (nextState == STATE_SHOW_RESULT) {
    lastMeasuredIop = generateSingleReading(1);
    playResultSound();
  } else if (nextState == STATE_SHOW_ERROR) {
    playErrorSound();
  } else if (nextState == STATE_BLE_SYNC) {
    bleStartAdvertisingWindow();
  }
}

void uiInit() {
  u8g2.begin();
  pinMode(PIN_VRX, INPUT);
  pinMode(PIN_VRY, INPUT);
  pinMode(PIN_SW, INPUT_PULLUP);

  soundInit();
  playStartupPip();

  // Boot splash logos
  u8g2.clearBuffer();
  u8g2.drawXBMP(0, 0, 128, 64, g_metrics_logo);
  u8g2.sendBuffer();
  delay(1500);

  u8g2.clearBuffer();
  u8g2.drawXBMP(0, 0, 128, 64, epd_bitmap_logo);
  u8g2.sendBuffer();
  delay(1500);

  enterState(STATE_IDLE);
}

void uiUpdate() {
  unsigned long now = millis();
  int rawSw = digitalRead(PIN_SW);

  // --- 1. Button Debounce & Edge Detection ---
  if (rawSw != lastRawButton) {
    lastDebounceTime = now;
  }
  lastRawButton = rawSw;

  bool newPressEvent = false;
  if ((now - lastDebounceTime) > BUTTON_DEBOUNCE_MS) {
    if (rawSw != debouncedButton) {
      debouncedButton = rawSw;
      if (debouncedButton == LOW) {
        newPressEvent = true;
        pressStartTime = now;
        longPressTriggered = false;
      }
    }
  }

  // Track whether button has been held > 5 seconds since initial press
  if (debouncedButton == LOW && !longPressTriggered) {
    if ((now - pressStartTime) >= LONG_PRESS_ERROR_MS) {
      longPressTriggered = true;
    }
  }

  // --- 2. State Machine Transitions ---
  unsigned long elapsed = now - stateStartTime;

  switch (currentState) {
    case STATE_IDLE:
      if (newPressEvent) {
        enterState(STATE_SELF_TEST);
      }
      break;

    case STATE_SELF_TEST:
      if (elapsed >= SELF_TEST_MS) {
        enterState(STATE_WAIT_MEASURE);
      }
      break;

    case STATE_WAIT_MEASURE:
      if (elapsed >= WAIT_MEASURE_MS) {
        enterState(STATE_MEASURING);
      }
      break;

    case STATE_MEASURING:
      // Blink last dot and play tik-tik-tik every 220ms
      if (now - lastTickTime >= 220) {
        lastTickTime = now;
        blinkToggle = !blinkToggle;
        if (blinkToggle) {
          playSyncTick();
        }
      }

      if (elapsed >= MEASURE_TICK_MS) {
        if (longPressTriggered) {
          enterState(STATE_SHOW_ERROR);
        } else {
          enterState(STATE_SHOW_RESULT);
        }
      }
      break;

    case STATE_SHOW_RESULT:
      // Show for 30s OR skip ahead to BLE advertise on next button press
      if (newPressEvent || elapsed >= RESULT_DISPLAY_MS) {
        enterState(STATE_BLE_SYNC);
      }
      break;

    case STATE_SHOW_ERROR:
      // Show E01 for 30s OR dismiss on next button press
      if (newPressEvent || elapsed >= RESULT_DISPLAY_MS) {
        enterState(STATE_IDLE);
      }
      break;

    case STATE_BLE_SYNC:
      // Can be interrupted any time by pressing the button (reading stays saved in queue)
      if (newPressEvent) {
        enterState(STATE_IDLE);
        break;
      }

      // If a client connected and sent "SYNC", transmit queued data now
      if (isBleSyncing() && isBleConnected()) {
        performBleSync();
        enterState(STATE_IDLE);
        break;
      }

      // End advertising window after 10s if not connected
      if (!isBleConnected() && elapsed >= BLE_ADV_WINDOW_MS) {
        enterState(STATE_IDLE);
      }
      break;
  }

  // --- 3. Render OLED ---
  u8g2.clearBuffer();

  if (currentState == STATE_IDLE) {
    // Screen stays blank in IDLE until button press
  } 
  else if (currentState == STATE_SELF_TEST) {
    drawStatusBar(NET_OFF);
    drawThreeDigitDisplay('8', true, '8', true, '8', true);
  } 
  else if (currentState == STATE_WAIT_MEASURE) {
    drawStatusBar(NET_OFF);
    drawThreeDigitDisplay(' ', false, ' ', false, ' ', false);
  } 
  else if (currentState == STATE_MEASURING) {
    drawStatusBar(NET_OFF);
    // Only the last decimal point blinks during tik-tik-tik
    drawThreeDigitDisplay(' ', false, ' ', false, ' ', blinkToggle);
  } 
  else if (currentState == STATE_SHOW_RESULT || currentState == STATE_BLE_SYNC) {
    NetworkIconState netState = NET_OFF;
    if (currentState == STATE_BLE_SYNC) {
      netState = isBleConnected() ? NET_CONNECTED : NET_ADVERTISING;
    }
    drawStatusBar(netState);

    // Format IOP float (e.g., 24.6 -> '2', '4.', '6')
    int tenths = (int)(lastMeasuredIop * 10.0f + 0.5f);
    char d1 = (tenths >= 100) ? ('0' + (tenths / 100)) : ' ';
    char d2 = '0' + ((tenths / 10) % 10);
    char d3 = '0' + (tenths % 10);
    drawThreeDigitDisplay(d1, false, d2, true, d3, false);
  } 
  else if (currentState == STATE_SHOW_ERROR) {
    drawStatusBar(NET_OFF);
    drawThreeDigitDisplay('E', false, '0', false, '1', false);
  }

  u8g2.sendBuffer();
}