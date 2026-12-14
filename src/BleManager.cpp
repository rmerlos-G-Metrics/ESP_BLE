#include "BleManager.h"
#include "Config.h"
#include "Telemetry.h"
#include "StatusLed.h"
#include <BLEDevice.h>
#include <BLEServer.h>
#include <BLEUtils.h>

static BLEServer *pServer = nullptr;
static BLECharacteristic *pIdentityChar = nullptr;
static BLECharacteristic *pCommandChar = nullptr;
static BLECharacteristic *pDataTxChar = nullptr;

static bool deviceConnected = false;
static bool advertisingActive = false;
static volatile bool syncRequested = false;

class ServerCallbacks : public BLEServerCallbacks {
  void onConnect(BLEServer *server) override {
    deviceConnected = true;
    advertisingActive = false;
    ledSetState(LED_CONNECTED);
    Serial.println("[BLE] Client CONNECTED!");
  }

  void onDisconnect(BLEServer *server) override {
    deviceConnected = false;
    Serial.println("[BLE] Client DISCONNECTED.");
    bleStartAdvertising();
  }
};

class CommandCallbacks : public BLECharacteristicCallbacks {
  void onWrite(BLECharacteristic *characteristic) override {
    String rxValue = characteristic->getValue().c_str();
    rxValue.trim();
    Serial.printf("[BLE] Command received: '%s'\n", rxValue.c_str());
    if (rxValue == "SYNC") {
      syncRequested = true;
    }
  }
};

void bleInit() {
  BLEDevice::init(DEVICE_NAME);
  BLEDevice::setPower(ESP_PWR_LVL_P9); // Max TX power 

  pServer = BLEDevice::createServer();
  pServer->setCallbacks(new ServerCallbacks());

  BLEService *pService = pServer->createService(SERVICE_UUID);

  // 1. Identity Characteristic ("IMP-001|CORA-READER-DEV")
  pIdentityChar = pService->createCharacteristic(
    IDENTITY_CHAR_UUID,
    BLECharacteristic::PROPERTY_READ
  );
  String identityPayload = String(IMPLANT_ID) + "|" + String(DEVICE_NAME);
  pIdentityChar->setValue(identityPayload.c_str());

  // 2. Command Characteristic (Write "SYNC")
  pCommandChar = pService->createCharacteristic(
    COMMAND_CHAR_UUID,
    BLECharacteristic::PROPERTY_WRITE
  );
  pCommandChar->setCallbacks(new CommandCallbacks());

  // 3. Data TX Characteristic
  pDataTxChar = pService->createCharacteristic(
    DATA_TX_CHAR_UUID,
    BLECharacteristic::PROPERTY_NOTIFY
  );

  pService->start();

  BLEAdvertising *pAdvertising = BLEDevice::getAdvertising();
  pAdvertising->addServiceUUID(SERVICE_UUID);
  pAdvertising->setScanResponse(true);
  pAdvertising->setMinPreferred(0x06);
  pAdvertising->setMaxPreferred(0x12);
}

void bleStartAdvertising() {
  if (deviceConnected) return;
  BLEDevice::startAdvertising();
  advertisingActive = true;
  ledSetState(LED_ADVERTISING);
  Serial.printf("[BLE] Advertising '%s' started (%ds window)...\n", DEVICE_NAME, BLE_ADV_WINDOW_MS / 1000);
}

void bleStartAdvertisingWindow() {
  bleStartAdvertising();
}

void bleStopAdvertising() {
  if (!advertisingActive) return;
  BLEDevice::getAdvertising()->stop();
  advertisingActive = false;
  if (!deviceConnected) {
    ledSetState(LED_IDLE);
  }
  Serial.println("[BLE] Advertising stopped (Entering IDLE). Press BOOT button to wake.");
}

bool isBleConnected() {
  return deviceConnected;
}

bool isBleAdvertising() {
  return advertisingActive;
}

bool isBleSyncing() {
  return syncRequested;
}

void performBleSync() {
  if (!syncRequested || !deviceConnected) return;
  syncRequested = false;

  int total = getQueueCount();
  Serial.printf("[BLE] Starting SYNC of %d telemetry packets...\n", total);

  for (int i = 0; i < total; i++) {
    ledFlashColor(255, 255, 255, 40); // White packet flash
    String pkt = getReading(i);
    pDataTxChar->setValue(pkt.c_str());
    pDataTxChar->notify();
    Serial.printf("[BLE TX %02d/%02d] %s\n", i + 1, total, pkt.c_str());
    delay(30);
  }

  ledFlashColor(0, 255, 255, 80); // Cyan completion flash
  pDataTxChar->setValue("END_OF_SYNC");
  pDataTxChar->notify();
  Serial.println("[BLE TX] Sent END_OF_SYNC.");

  ledSetState(LED_CONNECTED);
}

void bleUpdate() {
  if (isBleSyncing() && isBleConnected()) {
    performBleSync();
  }
}