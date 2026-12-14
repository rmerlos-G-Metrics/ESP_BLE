#include "Telemetry.h"
#include "Config.h"

static String dataQueue[MAX_QUEUE_SIZE];
static int queueCount = 0;
static uint64_t simulatedTimestamp = BASE_TIMESTAMP_MS;

void telemetryInit() {
  queueCount = 0;
  simulatedTimestamp = BASE_TIMESTAMP_MS;
}

int getQueueCount() {
  return queueCount;
}

void clearQueue() {
  queueCount = 0;
}

String getReading(int index) {
  if (index >= 0 && index < queueCount) {
    return dataQueue[index];
  }
  return "";
}

float generateSingleReading(int sampleIndex) {
  // Generate realistic synthetic sensor telemetry
  float value = 36.50f + ((sampleIndex % 10) * 0.12f) + (random(0, 25) / 100.0f);
  simulatedTimestamp += 1000;

  String reading = String((unsigned long)(simulatedTimestamp / 1000)) + "|" +
                   String(sampleIndex) + "|" +
                   String(value, 2);

  if (queueCount >= MAX_QUEUE_SIZE) {
    for (int i = 1; i < MAX_QUEUE_SIZE; i++) {
      dataQueue[i - 1] = dataQueue[i];
    }
    queueCount = MAX_QUEUE_SIZE - 1;
  }

  dataQueue[queueCount] = reading;
  queueCount++;

  Serial.printf("[TELEMETRY] Stored packet #%d -> %s\n", queueCount, reading.c_str());
  return value;
}