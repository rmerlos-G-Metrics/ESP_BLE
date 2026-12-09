#pragma once //avoids copy pasting the same headers when importing
#include <Arduino.h>

// Hardware pins of the joystick, constexpr keeps SRAM free (bakes it into Flash memory)
constexpr int PIN_SW = 32;
constexpr int PIN_VRX = 34;
constexpr int PIN_VRY = 35;
constexpr int PIN_BUZZER = 25;

#define DEVICE_NAME         "CORA-READER-DEV"
#define SERVICE_UUID        "4fafc201-1fb5-459e-8fcc-c5c9c331914b" //
#define IDENTITY_CHAR_UUID  "beb5483e-36e1-4688-b7f5-ea07361b26a8" //device info, phone reads it once after connecting to check details e.g. HW ID, FW Ver
#define COMMAND_CHAR_UUID   "beb5483e-36e1-4688-b7f5-ea07361b26a9" //phone sends commands to the esp e.g. changing a setting
#define DATA_TX_CHAR_UUID   "beb5483e-36e1-4688-b7f5-ea07361b26aa" //outgoing data

constexpr int MAX_QUEUE_SIZE = 50;
constexpr uint64_t BASE_TIMESTAMP_MS = 1795478400000ULL;

// --- UI & Input Timing / Deadzones ---
constexpr int TOTAL_MENU_OPTIONS = 6;
constexpr unsigned long SCROLL_DELAY_MS    = 220;
constexpr unsigned long BUTTON_DEBOUNCE_MS = 50;
constexpr unsigned long JOY_HOLD_MS        = 35;  // Ignores click-induced VRX=0 drops

// Calibrated for VRX resting ~2864 (Up = 4095, Down = 0)
constexpr int JOY_LOW_THRESHOLD  = 500;
constexpr int JOY_HIGH_THRESHOLD = 3500;