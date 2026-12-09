#pragma once 
#include <Arduino.h>

void generateReadings(int amount, int daysSpan, int mode);
void clearQueue();
int getQueueCount();
String getReading(int index);