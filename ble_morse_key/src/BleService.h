#pragma once

#include <Arduino.h>

#include "KeyInput.h"
#include "MorseDecoder.h"

class BleService {
public:
    void begin();
    void poll(uint32_t now_ms);

    void notifyKeyEvent(const KeyEvent& ev);
    void notifySymbol(MorseSymbol s);
    void notifyChar(char c);

    bool isConnected() const;

private:
    uint32_t last_status_ms_ = 0;
};

extern BleService gBle;
