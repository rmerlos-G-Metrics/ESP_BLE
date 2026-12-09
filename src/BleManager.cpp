#include "BleManager.h"
#include "Config.h"
#include "Telemetry.h"

#include <BLEDevice.h>
#include <BLEUtils.h>
#include <BLEServer.h>
#include <BLE2902.h>

static BLECharacteristic *pIdentityChar = nullptr;
static BLECharacteristic *pDataTxCharacteristic = nullptr;

static bool deviceConnected = false;
static bool oldDeviceConnected = false;
static bool isSyncing = false;

static int implantNum = 4;
static int readerNum = 4;

class MyServerCallbacks : public BLEServerCallbacks {
  void onConnect(BLEServer* pServer, esp_ble_gatts_cb_param_t *param) override {
    deviceConnected = true;
    pServer->updateConnParams(param->connect.remote_bda, 186, 192, 0, 200);
  }
  void onDisconnect(BLEServer* pServer) override {
    deviceConnected = false;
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
  Serial.println("Updated BLE Identity: " + identityString);
}

void bleInit() {
  BLEDevice::init(DEVICE_NAME);
  BLEServer *pServer = BLEDevice::createServer();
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
  BLEDevice::startAdvertising();
}

void bleUpdate() {
  if (!deviceConnected && oldDeviceConnected) {
    delay(500);
    BLEDevice::startAdvertising();
    oldDeviceConnected = deviceConnected;
  }
  if (deviceConnected && !oldDeviceConnected) {
    oldDeviceConnected = deviceConnected;
  }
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
    delay(30);
  }

  String eofMarker = "END_OF_SYNC";
  pDataTxCharacteristic->setValue(eofMarker.c_str());
  pDataTxCharacteristic->notify();

  clearQueue();
  isSyncing = false;
  delay(1000);
}

int getImplantNum() {
  return implantNum;
}

void setImplantNum(int num) {
  implantNum = num;
}

int getReaderNum() {
  return readerNum;
}

void setReaderNum(int num) {
  readerNum = num;
}