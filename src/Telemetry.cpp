#include "Telemetry.h"
#include "Config.h"

static String dataQueue[MAX_QUEUE_SIZE];
static int queueCount = 0;
static uint64_t simulatedTimestamp = BASE_TIMESTAMP_MS;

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

float generateSingleReading(int mode) {
  float rawIop = 0.0;
  if (mode == 0) rawIop = random(220, 300) / 10.0;      // High: 22.0 - 29.9
  else if (mode == 1) rawIop = random(120, 286) / 10.0; // Mixed: 12.0 - 28.5
  else rawIop = random(100, 150) / 10.0;                // Low: 10.0 - 14.9

  String iopStr = String(rawIop, 1);
  iopStr.replace(".", ",");

  char tsBuffer[32];
  snprintf(tsBuffer, sizeof(tsBuffer), "%llu", simulatedTimestamp);
  simulatedTimestamp += 60000ULL; // Advance 1 minute per simulated reading

  String reading = "1718|10|9965,8_9963,8|9965,8|18|18625,3_18625,8|18625,3|" +
                   iopStr + "|1035,5|38|1012,4|29|0|6100|6070|1490|" +
                   String(tsBuffer);

  // If queue is full, shift older entries out so the newest reading is always saved
  if (queueCount >= MAX_QUEUE_SIZE) {
    for (int i = 1; i < MAX_QUEUE_SIZE; i++) {
      dataQueue[i - 1] = dataQueue[i];
    }
    queueCount = MAX_QUEUE_SIZE - 1;
  }

  dataQueue[queueCount] = reading;
  queueCount++;

  return rawIop;
}