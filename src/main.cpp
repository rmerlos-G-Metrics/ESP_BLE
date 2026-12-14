#include <Arduino.h>
#include "Config.h"
#include "StatusLed.h"
#include "Telemetry.h"
#include "BleManager.h"

static uint32_t advStartTime = 0;
static int measurementBatchCounter = 0;

void runSimulatedMeasurementBatch(int count) {
  Serial.println("\n--- Creating Simulated Measurements ---");
  ledSetState(LED_MEASURING);

  for (int i = 0; i < count; i++) {
    measurementBatchCounter++;
    generateSingleReading(measurementBatchCounter);
    // Animate rapid Yellow/Orange strobe during creation
    for (int t = 0; t < 4; t++) {
      ledUpdate();
      delay(40);
    }
  }

  // Bright Cyan flash to confirm measurements are saved in queue
  ledFlashColor(0, 255, 255, 250);
  Serial.printf("--- Batch complete! Total queued readings: %d ---\n\n", getQueueCount());
}

void setup() {
  Serial.begin(115200);
  delay(500);
  Serial.println("\n=== CORA-READER-DEV (ESP32-S3 Test Mode) ===");

  pinMode(PIN_SW, INPUT_PULLUP);
  ledInit();
  telemetryInit();
  bleInit();

  // Pre-generate 3 initial readings on boot
  runSimulatedMeasurementBatch(3);

  // Start 60-second BLE advertising window
  bleStartAdvertising();
  advStartTime = millis();
}

void loop() {
  ledUpdate();
  bleUpdate();

  // 1. Check BOOT button (GPIO 0) to generate 5 new readings + wake BLE advertising
  if (digitalRead(PIN_SW) == LOW) {
    delay(BUTTON_DEBOUNCE_MS);
    if (digitalRead(PIN_SW) == LOW) {
      runSimulatedMeasurementBatch(5);

      if (!isBleConnected()) {
        bleStartAdvertising();
        advStartTime = millis();
      } else {
        ledSetState(LED_CONNECTED);
      }

      // Wait for button release
      while (digitalRead(PIN_SW) == LOW) {
        delay(10);
      }
    }
  }

  // 2. Stop advertising after BLE_ADV_WINDOW_MS (60s) if no client connected -> go IDLE
  if (isBleAdvertising() && !isBleConnected()) {
    if (millis() - advStartTime >= BLE_ADV_WINDOW_MS) {
      bleStopAdvertising();
    }
  }
}