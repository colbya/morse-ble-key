#include "KeyInput.h"
#include "Config.h"

KeyInput gKeyInput;

void KeyInput::begin(uint8_t pin) {
    pin_ = pin;
    pinMode(pin_, INPUT_PULLUP);
    debounced_pressed_ = (digitalRead(pin_) == LOW);
    candidate_pressed_ = debounced_pressed_;
    candidate_since_ms_ = millis();
}

void KeyInput::poll() {
    if (external_) return;

    bool raw_pressed = (digitalRead(pin_) == LOW);
    uint32_t now = millis();

    if (raw_pressed != candidate_pressed_) {
        candidate_pressed_ = raw_pressed;
        candidate_since_ms_ = now;
        return;
    }

    if (candidate_pressed_ == debounced_pressed_) return;

    uint32_t window = gConfig.data().debounce_ms;
    if ((now - candidate_since_ms_) < window) return;

    debounced_pressed_ = candidate_pressed_;
    if (listener_) {
        listener_({debounced_pressed_ ? KeyEventType::Pressed : KeyEventType::Released, now});
    }
}

void KeyInput::beginExternalDriving() {
    external_ = true;
}

void KeyInput::endExternalDriving() {
    external_ = false;
    bool raw = (digitalRead(pin_) == LOW);
    debounced_pressed_ = raw;
    candidate_pressed_ = raw;
    candidate_since_ms_ = millis();
}

void KeyInput::injectEvent(KeyEventType t) {
    debounced_pressed_ = (t == KeyEventType::Pressed);
    if (listener_) listener_({t, millis()});
}
