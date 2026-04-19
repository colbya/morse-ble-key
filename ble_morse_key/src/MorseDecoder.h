#pragma once

#include <Arduino.h>
#include <functional>

#include "KeyInput.h"

enum class MorseSymbol : uint8_t {
    Dit = 0,
    Dah = 1,
    IntraCharGap = 2,
    CharGap = 3,
    WordGap = 4,
};

class MorseDecoder {
public:
    using SymbolListener = std::function<void(MorseSymbol)>;
    using CharListener = std::function<void(char)>;

    void begin();
    void onKeyEvent(const KeyEvent& ev);
    void poll(uint32_t now_ms);

    void setSymbolListener(SymbolListener l) { symbol_listener_ = std::move(l); }
    void setCharListener(CharListener l) { char_listener_ = std::move(l); }

    uint8_t currentWpm() const;

private:
    static constexpr size_t kBufLen = 8;
    static constexpr size_t kDitWindow = 8;

    char buf_[kBufLen + 1];
    size_t buf_len_ = 0;

    bool key_down_ = false;
    uint32_t last_press_ms_ = 0;
    uint32_t last_release_ms_ = 0;
    bool letter_pending_ = false;
    bool word_pending_ = false;

    uint32_t recent_dits_ms_[kDitWindow] = {0};
    size_t recent_dit_idx_ = 0;
    size_t recent_dit_count_ = 0;

    SymbolListener symbol_listener_;
    CharListener char_listener_;

    uint32_t unitMs() const;
    void recordDit(uint32_t ms);
    void emitSymbol(MorseSymbol s);
    void flushLetter();
    static char lookup(const char* dotsdashes, size_t n);
};

extern MorseDecoder gDecoder;
