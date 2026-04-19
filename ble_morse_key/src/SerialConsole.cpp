#include "SerialConsole.h"
#include "Config.h"
#include "Playback.h"

#include <string.h>
#include <stdlib.h>

SerialConsole gConsole;

void SerialConsole::begin() {
    line_len_ = 0;
    cmdHelp();
}

void SerialConsole::poll() {
    while (Serial.available() > 0) {
        int b = Serial.read();
        if (b < 0) break;
        char ch = static_cast<char>(b);
        if (ch == '\r') continue;
        if (ch == '\n') {
            line_[line_len_] = '\0';
            handleLine(line_);
            line_len_ = 0;
            continue;
        }
        if (line_len_ < kLineMax) {
            line_[line_len_++] = ch;
        }
    }
}

void SerialConsole::handleLine(char* line) {
    while (*line == ' ') line++;
    if (*line == '\0') return;

    char* sp = strchr(line, ' ');
    if (sp) { *sp = '\0'; sp++; while (*sp == ' ') sp++; }

    if (strcasecmp(line, "get") == 0) {
        cmdGet();
    } else if (strcasecmp(line, "set") == 0) {
        cmdSet(sp ? sp : (char*)"");
    } else if (strcasecmp(line, "save") == 0) {
        cmdSave();
    } else if (strcasecmp(line, "reset") == 0) {
        cmdReset();
    } else if (strcasecmp(line, "send") == 0) {
        cmdSend(sp ? sp : (char*)"");
    } else if (strcasecmp(line, "stop") == 0) {
        cmdStop();
    } else if (strcasecmp(line, "help") == 0 || strcmp(line, "?") == 0) {
        cmdHelp();
    } else {
        Serial.printf("unknown command: %s (try 'help')\n", line);
    }
}

void SerialConsole::cmdGet() {
    const ConfigData& d = gConfig.data();
    Serial.printf("debounce_ms=%u\nkey_type=%u\nnormalize=%u\ntarget_wpm=%u\nauto_wpm=%u\n",
                  d.debounce_ms, d.key_type, d.normalize, d.target_wpm, d.auto_wpm);
}

void SerialConsole::cmdSet(char* args) {
    char* sp = strchr(args, ' ');
    if (!sp) { Serial.println("usage: set <key> <value>"); return; }
    *sp = '\0';
    char* val = sp + 1;
    while (*val == ' ') val++;
    long n = strtol(val, nullptr, 10);

    ConfigData d = gConfig.data();
    if      (strcasecmp(args, "debounce_ms") == 0) d.debounce_ms = (uint8_t)n;
    else if (strcasecmp(args, "key_type")    == 0) d.key_type    = (uint8_t)n;
    else if (strcasecmp(args, "normalize")   == 0) d.normalize   = (uint8_t)n;
    else if (strcasecmp(args, "target_wpm")  == 0) d.target_wpm  = (uint8_t)n;
    else if (strcasecmp(args, "auto_wpm")    == 0) d.auto_wpm    = (uint8_t)n;
    else { Serial.printf("unknown key: %s\n", args); return; }

    if (gConfig.apply(d)) {
        Serial.println("ok");
    } else {
        Serial.println("rejected: out of range");
    }
}

void SerialConsole::cmdSave() {
    gConfig.save();
    Serial.println("saved");
}

void SerialConsole::cmdReset() {
    gConfig.resetDefaults();
    Serial.println("defaults restored");
}

void SerialConsole::cmdSend(char* args) {
    if (*args == '\0') { Serial.println("usage: send <text>"); return; }
    if (!gPlayback.send(args)) {
        Serial.println("playback failed (empty after filtering, or buffer full)");
    }
}

void SerialConsole::cmdStop() {
    gPlayback.stop();
}

void SerialConsole::cmdHelp() {
    Serial.println("commands: get | set <key> <value> | save | reset | send <text> | stop | help");
    Serial.println("keys: debounce_ms (0-50), key_type (0-1), normalize (0-1), target_wpm (5-40), auto_wpm (0-1)");
    Serial.println("send: synthesize Morse for <text> at current target_wpm (e.g. 'send CQ DE TEST')");
}
