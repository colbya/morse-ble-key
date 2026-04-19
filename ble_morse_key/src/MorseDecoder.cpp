#include "MorseDecoder.h"
#include "Config.h"

MorseDecoder gDecoder;

namespace {
struct MorseEntry {
    const char* code;
    char ch;
};

const MorseEntry kTable[] = {
    {".-",      'A'}, {"-...",    'B'}, {"-.-.",    'C'}, {"-..",     'D'},
    {".",       'E'}, {"..-.",    'F'}, {"--.",     'G'}, {"....",    'H'},
    {"..",      'I'}, {".---",    'J'}, {"-.-",     'K'}, {".-..",    'L'},
    {"--",      'M'}, {"-.",      'N'}, {"---",     'O'}, {".--.",    'P'},
    {"--.-",    'Q'}, {".-.",     'R'}, {"...",     'S'}, {"-",       'T'},
    {"..-",     'U'}, {"...-",    'V'}, {".--",     'W'}, {"-..-",    'X'},
    {"-.--",    'Y'}, {"--..",    'Z'},
    {"-----",   '0'}, {".----",   '1'}, {"..---",   '2'}, {"...--",   '3'},
    {"....-",   '4'}, {".....",   '5'}, {"-....",   '6'}, {"--...",   '7'},
    {"---..",   '8'}, {"----.",   '9'},
    {".-.-.-",  '.'}, {"--..--",  ','}, {"..--..",  '?'}, {".----.",  '\''},
    {"-.-.--",  '!'}, {"-..-.",   '/'}, {"-.--.",   '('}, {"-.--.-",  ')'},
    {".-...",   '&'}, {"---...",  ':'}, {"-.-.-.",  ';'}, {"-...-",   '='},
    {".-.-.",   '+'}, {"-....-",  '-'}, {"..--.-",  '_'}, {".-..-.",  '"'},
    {".--.-.",  '@'},
};
constexpr size_t kTableLen = sizeof(kTable) / sizeof(kTable[0]);
}

void MorseDecoder::begin() {
    buf_len_ = 0;
    buf_[0] = '\0';
    last_release_ms_ = millis();
}

uint32_t MorseDecoder::unitMs() const {
    if (gConfig.data().auto_wpm && recent_dit_count_ > 0) {
        uint32_t sum = 0;
        for (size_t i = 0; i < recent_dit_count_; ++i) sum += recent_dits_ms_[i];
        uint32_t avg = sum / recent_dit_count_;
        if (avg < 30) avg = 30;
        if (avg > 400) avg = 400;
        return avg;
    }
    uint8_t wpm = gConfig.data().target_wpm;
    if (wpm < 5) wpm = 5;
    return 1200u / wpm;
}

uint8_t MorseDecoder::currentWpm() const {
    uint32_t u = unitMs();
    if (u == 0) return 0;
    return static_cast<uint8_t>(1200u / u);
}

void MorseDecoder::recordDit(uint32_t ms) {
    recent_dits_ms_[recent_dit_idx_] = ms;
    recent_dit_idx_ = (recent_dit_idx_ + 1) % kDitWindow;
    if (recent_dit_count_ < kDitWindow) recent_dit_count_++;
}

void MorseDecoder::emitSymbol(MorseSymbol s) {
    if (symbol_listener_) symbol_listener_(s);
}

void MorseDecoder::onKeyEvent(const KeyEvent& ev) {
    if (ev.type == KeyEventType::Pressed) {
        if (key_down_) return;
        key_down_ = true;
        if (buf_len_ > 0) emitSymbol(MorseSymbol::IntraCharGap);
        last_press_ms_ = ev.timestamp_ms;
        letter_pending_ = (buf_len_ > 0);
        word_pending_ = false;
    } else {
        if (!key_down_) return;
        key_down_ = false;
        uint32_t dur = ev.timestamp_ms - last_press_ms_;
        uint32_t u = unitMs();
        bool is_dit = dur < (2 * u);
        if (is_dit) {
            recordDit(dur);
            if (buf_len_ < kBufLen) buf_[buf_len_++] = '.';
            emitSymbol(MorseSymbol::Dit);
        } else {
            if (buf_len_ < kBufLen) buf_[buf_len_++] = '-';
            emitSymbol(MorseSymbol::Dah);
        }
        buf_[buf_len_] = '\0';
        last_release_ms_ = ev.timestamp_ms;
        letter_pending_ = true;
        word_pending_ = true;
    }
}

void MorseDecoder::poll(uint32_t now_ms) {
    if (key_down_) return;
    uint32_t since = now_ms - last_release_ms_;
    uint32_t u = unitMs();

    if (letter_pending_ && since >= (3 * u)) {
        flushLetter();
        emitSymbol(MorseSymbol::CharGap);
        letter_pending_ = false;
    }
    if (word_pending_ && since >= (7 * u)) {
        emitSymbol(MorseSymbol::WordGap);
        if (char_listener_) char_listener_(' ');
        word_pending_ = false;
    }
}

void MorseDecoder::flushLetter() {
    if (buf_len_ == 0) return;
    char c = lookup(buf_, buf_len_);
    if (c != 0 && char_listener_) char_listener_(c);
    buf_len_ = 0;
    buf_[0] = '\0';
}

char MorseDecoder::lookup(const char* dotsdashes, size_t n) {
    for (size_t i = 0; i < kTableLen; ++i) {
        const char* code = kTable[i].code;
        size_t j = 0;
        while (j < n && code[j] && code[j] == dotsdashes[j]) ++j;
        if (j == n && code[j] == '\0') return kTable[i].ch;
    }
    return '?';
}
