#include "Playback.h"
#include "Config.h"
#include "KeyInput.h"

#include <ctype.h>

Playback gPlayback;

namespace {
struct Entry { char ch; const char* code; };
const Entry kEncode[] = {
    {'A', ".-"},     {'B', "-..."},   {'C', "-.-."},   {'D', "-.."},
    {'E', "."},      {'F', "..-."},   {'G', "--."},    {'H', "...."},
    {'I', ".."},     {'J', ".---"},   {'K', "-.-"},    {'L', ".-.."},
    {'M', "--"},     {'N', "-."},     {'O', "---"},    {'P', ".--."},
    {'Q', "--.-"},   {'R', ".-."},    {'S', "..."},    {'T', "-"},
    {'U', "..-"},    {'V', "...-"},   {'W', ".--"},    {'X', "-..-"},
    {'Y', "-.--"},   {'Z', "--.."},
    {'0', "-----"},  {'1', ".----"},  {'2', "..---"},  {'3', "...--"},
    {'4', "....-"},  {'5', "....."},  {'6', "-...."},  {'7', "--..."},
    {'8', "---.."},  {'9', "----."},
};
constexpr size_t kEncodeLen = sizeof(kEncode) / sizeof(kEncode[0]);
}

const char* Playback::encode(char c) {
    if (c >= 'a' && c <= 'z') c = static_cast<char>(c - 32);
    for (size_t i = 0; i < kEncodeLen; ++i) {
        if (kEncode[i].ch == c) return kEncode[i].code;
    }
    return nullptr;
}

bool Playback::addStep(bool press, uint16_t dur) {
    if (step_count_ >= kMaxSteps) return false;
    steps_[step_count_++] = {press, dur};
    return true;
}

bool Playback::send(const char* text) {
    step_count_ = 0;
    step_idx_ = 0;
    step_armed_ = false;
    key_down_ = false;

    uint8_t wpm = gConfig.data().target_wpm;
    if (wpm < 5) wpm = 5;
    uint16_t unit_ms = static_cast<uint16_t>(1200u / wpm);

    bool first_letter = true;
    for (const char* p = text; *p; ++p) {
        char c = *p;
        if (c == ' ' || c == '\t') {
            if (step_count_ > 0 && !steps_[step_count_-1].press) {
                steps_[step_count_-1].duration_ms = static_cast<uint16_t>(7 * unit_ms);
            } else {
                addStep(false, static_cast<uint16_t>(7 * unit_ms));
            }
            first_letter = true;
            continue;
        }
        const char* code = encode(c);
        if (!code) continue;

        if (!first_letter && step_count_ > 0 && !steps_[step_count_-1].press) {
            steps_[step_count_-1].duration_ms = static_cast<uint16_t>(3 * unit_ms);
        }
        first_letter = false;

        for (const char* s = code; *s; ++s) {
            uint16_t press_dur = (*s == '-') ? static_cast<uint16_t>(3 * unit_ms) : unit_ms;
            if (!addStep(true, press_dur)) return false;
            if (!addStep(false, unit_ms)) return false;
        }
    }

    if (step_count_ == 0) return false;
    done_ = false;
    gKeyInput.beginExternalDriving();
    Serial.printf("[playback] %u steps at %u WPM (unit=%ums)\n",
                  static_cast<unsigned>(step_count_), wpm, unit_ms);
    return true;
}

void Playback::stop() {
    if (done_) return;
    if (key_down_) {
        gKeyInput.injectEvent(KeyEventType::Released);
        key_down_ = false;
    }
    done_ = true;
    gKeyInput.endExternalDriving();
    Serial.println("[playback] stopped");
}

void Playback::poll(uint32_t now_ms) {
    if (done_) return;

    if (step_idx_ >= step_count_) {
        if (key_down_) {
            gKeyInput.injectEvent(KeyEventType::Released);
            key_down_ = false;
        }
        done_ = true;
        gKeyInput.endExternalDriving();
        Serial.println("[playback] done");
        return;
    }

    if (!step_armed_) {
        const Step& s = steps_[step_idx_];
        if (s.press != key_down_) {
            gKeyInput.injectEvent(s.press ? KeyEventType::Pressed : KeyEventType::Released);
            key_down_ = s.press;
        }
        step_started_ms_ = now_ms;
        step_armed_ = true;
        return;
    }

    if ((now_ms - step_started_ms_) >= steps_[step_idx_].duration_ms) {
        step_idx_++;
        step_armed_ = false;
    }
}
