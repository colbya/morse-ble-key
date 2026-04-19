#pragma once

#include <Arduino.h>

class Playback {
public:
    void poll(uint32_t now_ms);
    bool send(const char* text);
    void stop();
    bool active() const { return !done_; }

private:
    static constexpr size_t kMaxSteps = 1024;
    struct Step { bool press; uint16_t duration_ms; };

    Step steps_[kMaxSteps];
    size_t step_count_ = 0;
    size_t step_idx_ = 0;
    bool step_armed_ = false;
    uint32_t step_started_ms_ = 0;
    bool key_down_ = false;
    bool done_ = true;

    bool addStep(bool press, uint16_t dur);
    static const char* encode(char c);
};

extern Playback gPlayback;
