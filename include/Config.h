#pragma once
#include <Arduino.h>

// --- BLE Identity & UUIDs ---
#define DEVICE_NAME        "CORA-READER-DEV"
#define IMPLANT_ID         "IMP-001"
#define SERVICE_UUID       "4fafc201-1fb5-459e-8fcc-c5c9c331914b"
#define IDENTITY_CHAR_UUID "beb5483e-36e1-4688-b7f5-ea07361b26a8"
#define COMMAND_CHAR_UUID  "beb5483e-36e1-4688-b7f5-ea07361b26a9"
#define DATA_TX_CHAR_UUID  "beb5483e-36e1-4688-b7f5-ea07361b26aa"

// --- Telemetry Queue ---
#define MAX_QUEUE_SIZE     50
#define BASE_TIMESTAMP_MS  1700000000000ULL

// --- Onboard ESP32-S3 Pins ---
#define PIN_SW             0    // Built-in BOOT button (Active LOW)
#define RGB_PIN_V10        48   // DevKitC-1 v1.0 RGB LED
#define RGB_PIN_V11        38   // DevKitC-1 v1.1 / N16R8 RGB LED

// --- Dummy Pins for Unconnected Hardware ---
#define PIN_BUZZER         4
#define PIN_VRX            5
#define PIN_VRY            6

// --- Timings ---
#define BUTTON_DEBOUNCE_MS   50
#define LONG_PRESS_ERROR_MS  2500
#define SELF_TEST_MS         1000
#define WAIT_MEASURE_MS      1000
#define MEASURE_TICK_MS      200
#define RESULT_DISPLAY_MS    2000
#define BLE_ADV_WINDOW_MS    60000 