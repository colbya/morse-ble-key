#pragma once

#include <Arduino.h>

class SerialConsole {
public:
    void begin();
    void poll();

private:
    static constexpr size_t kLineMax = 64;
    char line_[kLineMax + 1];
    size_t line_len_ = 0;

    void handleLine(char* line);
    void cmdGet();
    void cmdSet(char* args);
    void cmdSave();
    void cmdReset();
    void cmdSend(char* args);
    void cmdStop();
    void cmdHelp();
};

extern SerialConsole gConsole;
