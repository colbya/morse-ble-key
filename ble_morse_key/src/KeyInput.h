#pragma once

#include <Arduino.h>
#include <functional>

constexpr uint8_t KEY_PIN = 4;

enum class KeyEventType : uint8_t {
    Released = 0,
    Pressed = 1,
};

struct KeyEvent {
    KeyEventType type;
    uint32_t timestamp_ms;
};

class KeyInput {
public:
    using Listener = std::function<void(const KeyEvent&)>;

    void begin(uint8_t pin);
    void poll();
    void setListener(Listener l) { listener_ = std::move(l); }
    bool currentlyPressed() const { return debounced_pressed_; }

    // Used by Playback: suspends GPIO polling and feeds synthetic events through
    // the same listener path so debouncing/decoding/BLE notify all behave normally.
    void beginExternalDriving();
    void endExternalDriving();
    void injectEvent(KeyEventType t);

private:
    uint8_t pin_ = KEY_PIN;
    bool debounced_pressed_ = false;
    bool candidate_pressed_ = false;
    uint32_t candidate_since_ms_ = 0;
    bool external_ = false;
    Listener listener_;
};

extern KeyInput gKeyInput;
