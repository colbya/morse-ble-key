#include "BleService.h"
#include "Config.h"

#include <NimBLEDevice.h>

namespace {
constexpr const char* SERVICE_UUID   = "2c43000a-7c33-4f1a-9b5e-d0a52a6a5a01";
constexpr const char* CHAR_KEY_EVENT = "2c43000a-7c33-4f1a-9b5e-d0a52a6a5a02";
constexpr const char* CHAR_SYMBOL    = "2c43000a-7c33-4f1a-9b5e-d0a52a6a5a03";
constexpr const char* CHAR_CHAR      = "2c43000a-7c33-4f1a-9b5e-d0a52a6a5a04";
constexpr const char* CHAR_CONFIG    = "2c43000a-7c33-4f1a-9b5e-d0a52a6a5a05";
constexpr const char* CHAR_STATUS    = "2c43000a-7c33-4f1a-9b5e-d0a52a6a5a06";

constexpr const char* DIS_UUID       = "180A";
constexpr const char* DIS_MFR        = "2A29";
constexpr const char* DIS_MODEL      = "2A24";
constexpr const char* DIS_FW         = "2A26";

NimBLEServer* server = nullptr;
NimBLECharacteristic* chKeyEvent = nullptr;
NimBLECharacteristic* chSymbol = nullptr;
NimBLECharacteristic* chChar = nullptr;
NimBLECharacteristic* chConfig = nullptr;
NimBLECharacteristic* chStatus = nullptr;

bool clientConnected = false;

class ServerCb : public NimBLEServerCallbacks {
    void onConnect(NimBLEServer*) override { clientConnected = true; }
    void onDisconnect(NimBLEServer* s) override {
        clientConnected = false;
        NimBLEDevice::startAdvertising();
    }
};

class ConfigCb : public NimBLECharacteristicCallbacks {
    void onWrite(NimBLECharacteristic* c) override {
        std::string v = c->getValue();
        if (v.size() != sizeof(ConfigData)) return;
        ConfigData d;
        memcpy(&d, v.data(), sizeof(d));
        if (gConfig.apply(d)) {
            c->setValue(reinterpret_cast<const uint8_t*>(&gConfig.data()), sizeof(ConfigData));
        } else {
            c->setValue(reinterpret_cast<const uint8_t*>(&gConfig.data()), sizeof(ConfigData));
        }
    }
};

String deviceName() {
    uint8_t mac[6];
    esp_read_mac(mac, ESP_MAC_BT);
    char buf[16];
    snprintf(buf, sizeof(buf), "MorseKey-%02X%02X", mac[4], mac[5]);
    return String(buf);
}
}

BleService gBle;

void BleService::begin() {
    NimBLEDevice::init(deviceName().c_str());
    NimBLEDevice::setPower(ESP_PWR_LVL_P3);

    server = NimBLEDevice::createServer();
    server->setCallbacks(new ServerCb());

    NimBLEService* svc = server->createService(SERVICE_UUID);

    chKeyEvent = svc->createCharacteristic(CHAR_KEY_EVENT, NIMBLE_PROPERTY::NOTIFY);
    chSymbol   = svc->createCharacteristic(CHAR_SYMBOL,    NIMBLE_PROPERTY::NOTIFY);
    chChar     = svc->createCharacteristic(CHAR_CHAR,      NIMBLE_PROPERTY::NOTIFY);

    chConfig = svc->createCharacteristic(
        CHAR_CONFIG,
        NIMBLE_PROPERTY::READ | NIMBLE_PROPERTY::WRITE);
    chConfig->setCallbacks(new ConfigCb());
    chConfig->setValue(reinterpret_cast<const uint8_t*>(&gConfig.data()), sizeof(ConfigData));

    chStatus = svc->createCharacteristic(
        CHAR_STATUS,
        NIMBLE_PROPERTY::READ | NIMBLE_PROPERTY::NOTIFY);

    svc->start();

    NimBLEService* dis = server->createService(DIS_UUID);
    dis->createCharacteristic(DIS_MFR,   NIMBLE_PROPERTY::READ)->setValue("Marmoset");
    dis->createCharacteristic(DIS_MODEL, NIMBLE_PROPERTY::READ)->setValue("MorseKey v1");
    dis->createCharacteristic(DIS_FW,    NIMBLE_PROPERTY::READ)->setValue("0.1.0");
    dis->start();

    NimBLEAdvertising* adv = NimBLEDevice::getAdvertising();
    adv->addServiceUUID(SERVICE_UUID);
    adv->setScanResponse(true);
    adv->start();
}

void BleService::notifyKeyEvent(const KeyEvent& ev) {
    if (!chKeyEvent) return;
    uint8_t buf[5];
    buf[0] = static_cast<uint8_t>(ev.type);
    memcpy(buf + 1, &ev.timestamp_ms, sizeof(uint32_t));
    chKeyEvent->setValue(buf, sizeof(buf));
    chKeyEvent->notify();
}

void BleService::notifySymbol(MorseSymbol s) {
    if (!chSymbol) return;
    uint8_t v = static_cast<uint8_t>(s);
    chSymbol->setValue(&v, 1);
    chSymbol->notify();
}

void BleService::notifyChar(char c) {
    if (!chChar) return;
    chChar->setValue(reinterpret_cast<const uint8_t*>(&c), 1);
    chChar->notify();
}

void BleService::poll(uint32_t now_ms) {
    if (!chStatus) return;
    if ((now_ms - last_status_ms_) < 1000) return;
    last_status_ms_ = now_ms;

    uint8_t buf[6];
    buf[0] = gKeyInput.currentlyPressed() ? 1 : 0;
    buf[1] = gDecoder.currentWpm();
    uint32_t uptime = now_ms / 1000;
    memcpy(buf + 2, &uptime, sizeof(uptime));
    chStatus->setValue(buf, sizeof(buf));
    if (clientConnected) chStatus->notify();
}

bool BleService::isConnected() const {
    return clientConnected;
}
