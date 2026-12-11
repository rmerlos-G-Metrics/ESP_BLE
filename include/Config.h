#pragma once
#include <Arduino.h>

// --- Hardware Pins (30-pin ESP32-WROOM-32D) ---
constexpr int PIN_VRX    = 34;
constexpr int PIN_VRY    = 35;
constexpr int PIN_SW     = 32;
constexpr int PIN_BUZZER = 25;

// --- Device & BLE Configuration ---
#define DEVICE_NAME        "CORA-READER-DEV"
#define SERVICE_UUID       "4fafc201-1fb5-459e-8fcc-c5c9c331914b"
#define IDENTITY_CHAR_UUID "beb5483e-36e1-4688-b7f5-ea07361b26a8"
#define COMMAND_CHAR_UUID  "beb5483e-36e1-4688-b7f5-ea07361b26a9"
#define DATA_TX_CHAR_UUID  "beb5483e-36e1-4688-b7f5-ea07361b26aa"

// --- Telemetry & Simulation Constants ---
constexpr int MAX_QUEUE_SIZE = 50;
constexpr uint64_t BASE_TIMESTAMP_MS = 1782864000000ULL; // July 1, 2026 00:00:00 UTC

// --- Reader Scenario Timings (ms) ---
constexpr unsigned long BUTTON_DEBOUNCE_MS  = 50;
constexpr unsigned long LONG_PRESS_ERROR_MS = 5000;  // Hold > 5s triggers E01
constexpr unsigned long SELF_TEST_MS        = 1500;  // "8.8.8." steady display
constexpr unsigned long WAIT_MEASURE_MS     = 2000;  // Pre-measurement pause
constexpr unsigned long MEASURE_TICK_MS     = 2000;  // Blinking dot + tik-tik-tik
constexpr unsigned long RESULT_DISPLAY_MS   = 30000; // Show reading or E01 for 30s
constexpr unsigned long BLE_ADV_WINDOW_MS   = 10000; // Advertise/sync window for 10s