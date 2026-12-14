#pragma once
#include <Arduino.h>

void bleInit();
void bleStartAdvertising();
void bleStartAdvertisingWindow();
void bleStopAdvertising();
bool isBleConnected();
bool isBleAdvertising();
bool isBleSyncing();
void performBleSync();
void bleUpdate();