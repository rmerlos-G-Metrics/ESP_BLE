#include "BleManager.h"
#include "Config.h"
#include "Telemetry.h"
#include "Sound.h"

#include <BLEDevice.h>
#include <BLEUtils.h>
#include <BLEServer.h>
#include <BLE2902.h>

static BLEServer *pServer = nullptr;
static BLECharacteristic *pIdentityChar = nullptr;
static BLECharacteristic *pDataTxCharacteristic = nullptr;

static bool deviceConnected = false;
static bool isAdvertising = false;
static bool isSyncing = false;

static int implantNum = 4;
static int readerNum = 4;

class MyServerCallbacks : public BLEServerCallbacks {
  void onConnect(BLEServer* pSrv) override {
    deviceConnected = true;
    isAdvertising = false;
    Serial.println("BLE Client Connected");
  }
  void onDisconnect(BLEServer* pSrv) override {
    deviceConnected = false;
    Serial.println("BLE Client Disconnected");
  }
};

class MyCommandCallbacks : public BLECharacteristicCallbacks {
  void onWrite(BLECharacteristic *pCharacteristic) override {
    String rxValue = pCharacteristic->getValue();
    if (rxValue.length() > 0) {
      rxValue.trim();
      Serial.println("Received Command: " + rxValue);
      if (rxValue == "SYNC") {
        isSyncing = true;
      }
    }
  }
};

void updateIdentityCharacteristic() {
  char impBuf[16];
  char readBuf[16];
  sprintf(impBuf, "CORA-%03d", implantNum);
  sprintf(readBuf, "READ-%03d", readerNum);

  String identityString = String(impBuf) + "|" + String(readBuf);
  if (pIdentityChar != nullptr) {
    pIdentityChar->setValue(identityString.c_str());
  }
}

void bleInit() {
  BLEDevice::init(DEVICE_NAME);
  pServer = BLEDevice::createServer();
  pServer->setCallbacks(new MyServerCallbacks());
  BLEService *pService = pServer->createService(SERVICE_UUID);

  pIdentityChar = pService->createCharacteristic(
    IDENTITY_CHAR_UUID,
    BLECharacteristic::PROPERTY_READ
  );
  updateIdentityCharacteristic();

  BLECharacteristic *pCommandChar = pService->createCharacteristic(
    COMMAND_CHAR_UUID,
    BLECharacteristic::PROPERTY_WRITE
  );
  pCommandChar->setCallbacks(new MyCommandCallbacks());

  pDataTxCharacteristic = pService->createCharacteristic(
    DATA_TX_CHAR_UUID,
    BLECharacteristic::PROPERTY_NOTIFY
  );
  pDataTxCharacteristic->addDescriptor(new BLE2902());

  pService->start();

  BLEAdvertising *pAdvertising = BLEDevice::getAdvertising();
  pAdvertising->addServiceUUID(SERVICE_UUID);
  pAdvertising->setScanResponse(true);
  pAdvertising->setMinPreferred(0x06);
  // Note: Advertising stays OFF at boot until the 10s post-measurement window
}

void bleStartAdvertisingWindow() {
  if (!deviceConnected && !isAdvertising) {
    BLEDevice::startAdvertising();
    isAdvertising = true;
    Serial.println("BLE Advertising started (10s window)...");
  }
}

void bleStopAdvertising() {
  if (isAdvertising) {
    BLEDevice::stopAdvertising();
    isAdvertising = false;
    Serial.println("BLE Advertising stopped.");
  }
  if (deviceConnected && pServer != nullptr) {
    pServer->disconnect(pServer->getConnId());
    deviceConnected = false;
  }
  isSyncing = false;
}

void bleUpdate() {
  // Handled explicitly via bleStartAdvertisingWindow() / bleStopAdvertising()
}

bool isBleAdvertising() {
  return isAdvertising;
}

bool isBleConnected() {
  return deviceConnected;
}

bool isBleSyncing() {
  return isSyncing;
}

void performBleSync() {
  int total = getQueueCount();
  for (int i = 0; i < total; i++) {
    String payload = getReading(i);
    pDataTxCharacteristic->setValue(payload.c_str());
    pDataTxCharacteristic->notify();

    playSyncTick();
    delay(45);
  }

  String eofMarker = "END_OF_SYNC";
  pDataTxCharacteristic->setValue(eofMarker.c_str());
  pDataTxCharacteristic->notify();

  playSyncDone();
  clearQueue();
  isSyncing = false;
  delay(500);
}