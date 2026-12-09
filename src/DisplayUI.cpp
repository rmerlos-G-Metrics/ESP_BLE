#include "DisplayUI.h"
#include "Config.h"
#include "Logos.h"
#include "Telemetry.h"
#include "BleManager.h"

#include <Wire.h>
#include <U8g2lib.h>

static U8G2_SH1106_128X64_NONAME_F_HW_I2C u8g2(U8G2_R0, /* reset=*/ U8X8_PIN_NONE);

// Menu State Machine
static int currentSelection = 0;
static int uiState = 0; // 0 = Main Menu, 1 = Edit Implant, 2 = Edit Reader

// Scrolling & Hold State
static unsigned long lastScrollTime = 0;
static unsigned long axisHoldStart = 0;

// Button Debounce State
static int lastButtonState = HIGH;
static int currentButtonState = HIGH;
static unsigned long lastButtonDebounceTime = 0;

static void playStartupPip() {
  tone(PIN_BUZZER, 2200, 50);
  delay(60);
  noTone(PIN_BUZZER);
}

void uiInit() {
  u8g2.begin();
  pinMode(PIN_VRX, INPUT);
  pinMode(PIN_VRY, INPUT);
  pinMode(PIN_SW, INPUT_PULLUP);
  pinMode(PIN_BUZZER, OUTPUT);

  playStartupPip();

  // 1. Show G-Metrics Logo
  u8g2.clearBuffer();
  u8g2.drawXBMP(0, 0, 128, 64, g_metrics_logo);
  u8g2.sendBuffer();
  delay(2000);

  // 2. Show Second Logo
  u8g2.clearBuffer();
  u8g2.drawXBMP(0, 0, 128, 64, epd_bitmap_logo);
  u8g2.sendBuffer();
  delay(2000);

  // 3. Clear Screen before entering Menu
  u8g2.clearBuffer();
  u8g2.sendBuffer();
}

void uiShowSyncScreen() {
  u8g2.clearBuffer();
  u8g2.setFont(u8g2_font_6x10_tf);
  u8g2.drawStr(10, 30, "SYNCING DATA...");
  u8g2.sendBuffer();
}

void uiUpdate() {
  int axis_val = analogRead(PIN_VRX);
  int raw_sw_val = digitalRead(PIN_SW);

  // 1. Joystick Vertical Scrolling (Blocked while button is pressed)
  bool inDeadzone = (axis_val >= JOY_LOW_THRESHOLD && axis_val <= JOY_HIGH_THRESHOLD);

  if (raw_sw_val == LOW || inDeadzone) {
    // Button is pressed (which pulls VRX to 0) OR stick is resting in center:
    // Reset timers so clicking never causes a phantom scroll.
    axisHoldStart = 0;
    if (inDeadzone && raw_sw_val == HIGH) {
      lastScrollTime = 0;
    }
  } else {
    if (axisHoldStart == 0) {
      axisHoldStart = millis();
    }

    // Only scroll after stick stays tilted for JOY_HOLD_MS (35ms)
    if ((millis() - axisHoldStart >= JOY_HOLD_MS) &&
        (millis() - lastScrollTime > SCROLL_DELAY_MS)) {
      
      if (axis_val > JOY_HIGH_THRESHOLD) {
        // Move UP (4095)
        if (uiState == 0) {
          currentSelection--;
          if (currentSelection < 0) currentSelection = TOTAL_MENU_OPTIONS - 1;
        } else if (uiState == 1) {
          int val = getImplantNum() + 1;
          setImplantNum(val > 999 ? 0 : val);
        } else if (uiState == 2) {
          int val = getReaderNum() + 1;
          setReaderNum(val > 999 ? 0 : val);
        }
        lastScrollTime = millis();
      } else if (axis_val < JOY_LOW_THRESHOLD) {
        // Move DOWN (0)
        if (uiState == 0) {
          currentSelection++;
          if (currentSelection >= TOTAL_MENU_OPTIONS) currentSelection = 0;
        } else if (uiState == 1) {
          int val = getImplantNum() - 1;
          setImplantNum(val < 0 ? 999 : val);
        } else if (uiState == 2) {
          int val = getReaderNum() - 1;
          setReaderNum(val < 0 ? 999 : val);
        }
        lastScrollTime = millis();
      }
    }
  }

  // 2. Joystick Button Click (State-Change Debounced)
  if (raw_sw_val != lastButtonState) {
    lastButtonDebounceTime = millis();
  }

  if ((millis() - lastButtonDebounceTime) > BUTTON_DEBOUNCE_MS) {
    if (raw_sw_val != currentButtonState) {
      currentButtonState = raw_sw_val;

      if (currentButtonState == LOW) {
        if (uiState == 0) {
          if (currentSelection == 0) generateReadings(14, 7, 0);
          if (currentSelection == 1) generateReadings(14, 7, 1);
          if (currentSelection == 2) generateReadings(14, 7, 2);
          if (currentSelection == 3) clearQueue();
          if (currentSelection == 4) uiState = 1;
          if (currentSelection == 5) uiState = 2;
        } else if (uiState == 1 || uiState == 2) {
          updateIdentityCharacteristic();
          uiState = 0;
        }
      }
    }
  }

  lastButtonState = raw_sw_val;

  // 3. Draw OLED Screens
  u8g2.clearBuffer();

  if (uiState == 0) {
    u8g2.setFont(u8g2_font_5x7_tf);
    u8g2.drawStr(0, 7, isBleConnected() ? "[BLE: CONNECTED]" : "[BLE: ADVERTISING]");

    char qText[32];
    sprintf(qText, "Queue: %d / %d", getQueueCount(), MAX_QUEUE_SIZE);
    u8g2.drawStr(0, 16, qText);
    u8g2.drawLine(0, 19, 128, 19);

    const char* menuItems[] = {
      "Gen High IOP (14d)",
      "Gen Med IOP (14d)",
      "Gen Low IOP (14d)",
      "Clear Queue",
      "Set Implant ID",
      "Set Reader ID"
    };

    int startDraw = (currentSelection >= 4) ? 2 : 0;

    for (int i = startDraw; i < startDraw + 4 && i < TOTAL_MENU_OPTIONS; i++) {
      int yPos = 30 + ((i - startDraw) * 10);

      if (i == currentSelection) {
        u8g2.drawBox(0, yPos - 7, 128, 9);
        u8g2.setDrawColor(0);
        u8g2.drawStr(5, yPos, menuItems[i]);
        u8g2.setDrawColor(1);
      } else {
        u8g2.drawStr(5, yPos, menuItems[i]);
      }
    }
  } else if (uiState == 1) {
    u8g2.setFont(u8g2_font_6x10_tf);
    u8g2.drawStr(5, 15, "-- SET IMPLANT ID --");

    char buf[32];
    sprintf(buf, "> CORA-%03d <", getImplantNum());
    u8g2.drawStr(25, 40, buf);

    u8g2.setFont(u8g2_font_5x7_tf);
    u8g2.drawStr(15, 60, "[Y: Change | SW: Save]");
  } else if (uiState == 2) {
    u8g2.setFont(u8g2_font_6x10_tf);
    u8g2.drawStr(5, 15, "-- SET READER ID --");

    char buf[32];
    sprintf(buf, "> READ-%03d <", getReaderNum());
    u8g2.drawStr(25, 40, buf);

    u8g2.setFont(u8g2_font_5x7_tf);
    u8g2.drawStr(15, 60, "[Y: Change | SW: Save]");
  }

  u8g2.sendBuffer();
}