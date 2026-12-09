#pragma once
#include <Arduino.h>

void bleInit();
void bleUpdate();

bool isBleConnected();
bool isBleSyncing();
void performBleSync();

int getImplantNum();
void setImplantNum(int num);
int getReaderNum();
void setReaderNum(int num);
void updateIdentityCharacteristic();