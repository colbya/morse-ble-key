#include "Config.h"
#include <Preferences.h>

namespace {
constexpr const char* NS = "morsekey";
constexpr const char* KEY = "cfg";

const ConfigData kDefaults = {
    .debounce_ms = 5,
    .key_type = 0,
    .normalize = 0,
    .target_wpm = 15,
    .auto_wpm = 1,
};
}

Config gConfig;

void Config::begin() {
    Preferences p;
    p.begin(NS, true);
    size_t n = p.getBytes(KEY, &data_, sizeof(data_));
    p.end();
    if (n != sizeof(data_) || !validate(data_)) {
        data_ = kDefaults;
        save();
    }
}

bool Config::apply(const ConfigData& incoming) {
    if (!validate(incoming)) return false;
    data_ = incoming;
    save();
    return true;
}

void Config::save() {
    Preferences p;
    p.begin(NS, false);
    p.putBytes(KEY, &data_, sizeof(data_));
    p.end();
}

void Config::resetDefaults() {
    data_ = kDefaults;
    save();
}

bool Config::validate(const ConfigData& c) {
    if (c.debounce_ms > 50) return false;
    if (c.key_type > 1) return false;
    if (c.normalize > 1) return false;
    if (c.target_wpm < 5 || c.target_wpm > 40) return false;
    if (c.auto_wpm > 1) return false;
    return true;
}
