#include "Telemetry.h"
#include "Config.h"

static String dataQueue[MAX_QUEUE_SIZE];
static int queueCount = 0;

void clearQueue() {
  queueCount = 0;
}

int getQueueCount() {
  return queueCount;
}

String getReading(int index) {
  if (index >= 0 && index < queueCount) {
    return dataQueue[index];
  }
  return "";
}

void generateReadings(int amount, int daysSpan, int mode) {
  uint64_t timeStep = ((uint64_t)daysSpan * 24 * 60 * 60 * 1000) / amount;
  uint64_t currentTimestamp = BASE_TIMESTAMP_MS;

  for (int i = 0; i < amount; i++) {
    if (queueCount >= MAX_QUEUE_SIZE) break;

    float rawIop = 0.0;
    if (mode == 0) rawIop = random(220, 300) / 10.0; // 22.0 to 29.9
    if (mode == 1) rawIop = random(150, 211) / 10.0; // 15.0 to 21.0
    if (mode == 2) rawIop = random(100, 150) / 10.0; // 10.0 to 14.9

    String iopStr = String(rawIop, 1);
    iopStr.replace(".", ",");

    char tsBuffer[32];
    snprintf(tsBuffer, sizeof(tsBuffer), "%llu", currentTimestamp);

    String reading = "1718|10|9965,8_9963,8|9965,8|18|18625,3_18625,8|18625,3|" + 
                     iopStr + "|1035,5|38|1012,4|29|0|6100|6070|1490|" + 
                     String(tsBuffer);

    dataQueue[queueCount] = reading;
    queueCount++;
    currentTimestamp -= timeStep;
  }
}