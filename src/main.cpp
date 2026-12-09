#include <Arduino.h>
#include "BleManager.h"
#include "DisplayUI.h"

void setup() {
  Serial.begin(115200); //is it used fo the baud rate, this thing about communication?
  uiInit();
  bleInit();
}

void loop() {
  bleUpdate();

  if (isBleSyncing() && isBleConnected()) {
    uiShowSyncScreen();
    performBleSync();
  } else {
    uiUpdate();
  }
}