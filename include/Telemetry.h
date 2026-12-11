#pragma once
#include <Arduino.h>

float generateSingleReading(int mode = 1);
void clearQueue();
int getQueueCount();
String getReading(int index);