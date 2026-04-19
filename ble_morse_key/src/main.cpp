#include <Arduino.h>

#include "Config.h"
#include "KeyInput.h"
#include "MorseDecoder.h"
#include "BleService.h"
#include "SerialConsole.h"
#include "Playback.h"

void setup() {
    Serial.begin(115200);
    delay(100);
    Serial.println("\n[MorseKey] booting");

    gConfig.begin();
    gDecoder.begin();
    gKeyInput.begin(KEY_PIN);
    gBle.begin();
    gConsole.begin();

    gKeyInput.setListener([](const KeyEvent& ev) {
        gBle.notifyKeyEvent(ev);
        gDecoder.onKeyEvent(ev);
    });
    gDecoder.setSymbolListener([](MorseSymbol s) {
        gBle.notifySymbol(s);
    });
    gDecoder.setCharListener([](char c) {
        gBle.notifyChar(c);
        Serial.print(c);
    });

    Serial.println("[MorseKey] ready");
}

void loop() {
    uint32_t now = millis();
    gKeyInput.poll();
    gPlayback.poll(now);
    gDecoder.poll(now);
    gBle.poll(now);
    gConsole.poll();
    delayMicroseconds(500);
}
