#include <Arduino.h>
#include "BleManager.h"
#include "DisplayUI.h"

void setup() {
  Serial.begin(115200);
  bleInit();
  uiInit();
}

void loop() {
  bleUpdate();
  uiUpdate();
}