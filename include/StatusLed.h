#pragma once
#include <Arduino.h>

enum LedState {
  LED_BOOT,         // Magenta flash on startup
  LED_MEASURING,    // Rapid Yellow/Orange strobing while creating readings
  LED_ADVERTISING,  // Smooth Blue breathing pulse (BLE visible & waiting)
  LED_CONNECTED,    // Solid bright Green (BLE client connected)
  LED_SYNCING,      // Bright White flash while transmitting packets
  LED_IDLE          // Slow Purple heartbeat every 3s (BLE window closed, press BOOT to wake)
};

void ledInit();
void ledSetState(LedState state);
void ledFlashColor(uint8_t r, uint8_t g, uint8_t b, uint16_t durationMs);
void ledUpdate();