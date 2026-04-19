#pragma once

#include <Arduino.h>

struct ConfigData {
    uint8_t debounce_ms;
    uint8_t key_type;
    uint8_t normalize;
    uint8_t target_wpm;
    uint8_t auto_wpm;
} __attribute__((packed));

static_assert(sizeof(ConfigData) == 5, "ConfigData must be 5 bytes for the BLE wire format");

class Config {
public:
    void begin();
    const ConfigData& data() const { return data_; }
    bool apply(const ConfigData& incoming);
    void save();
    void resetDefaults();

private:
    ConfigData data_;
    static bool validate(const ConfigData& c);
};

extern Config gConfig;
