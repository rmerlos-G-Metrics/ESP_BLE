#pragma once
#include <Arduino.h>

void bleInit();
void bleUpdate();

void bleStartAdvertisingWindow();
void bleStopAdvertising();
bool isBleAdvertising();
bool isBleConnected();
bool isBleSyncing();
void performBleSync();

void updateIdentityCharacteristic();