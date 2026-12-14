#pragma once
#include <Arduino.h>

void telemetryInit();
float generateSingleReading(int sampleIndex);
String getReading(int index);
int getQueueCount();
void clearQueue();