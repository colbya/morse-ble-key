import { ENCODE } from './morse.js';

const DECODE_MAP = new Map(Object.entries(ENCODE).map(([ch, code]) => [code, ch]));

/**
 * JS port of the firmware MorseDecoder. Used in keyboard mode where there is
 * no device to decode for us. Same timing rules as ble_morse_key/src/MorseDecoder.cpp.
 */
export class Decoder {
    constructor({ wpm = 15 } = {}) {
        this.wpm = wpm;
        this.buf = '';
        this.keyDown = false;
        this.lastPressMs = 0;
        this.lastReleaseMs = 0;
        this.letterPending = false;
        this.wordPending = false;
        this.symbolListeners = [];
        this.charListeners = [];
        this._timer = null;
    }

    setWpm(w) { this.wpm = Math.max(5, w); }

    onSymbol(fn) { this.symbolListeners.push(fn); }
    onChar(fn) { this.charListeners.push(fn); }

    start() {
        if (this._timer) return;
        this._timer = setInterval(() => this._poll(), 20);
    }

    stop() {
        if (this._timer) { clearInterval(this._timer); this._timer = null; }
        this.buf = '';
        this.keyDown = false;
        this.letterPending = false;
        this.wordPending = false;
    }

    onKeyEvent(ev) {
        const u = this._unitMs();
        if (ev.type === 1) {
            if (this.keyDown) return;
            this.keyDown = true;
            if (this.buf.length > 0) this._emitSymbol(2);
            this.lastPressMs = ev.timestamp_ms;
            this.letterPending = this.buf.length > 0;
            this.wordPending = false;
        } else {
            if (!this.keyDown) return;
            this.keyDown = false;
            const dur = ev.timestamp_ms - this.lastPressMs;
            const isDit = dur < (2 * u);
            if (isDit) { this.buf += '.'; this._emitSymbol(0); }
            else       { this.buf += '-'; this._emitSymbol(1); }
            this.lastReleaseMs = ev.timestamp_ms;
            this.letterPending = true;
            this.wordPending = true;
        }
    }

    _poll() {
        if (this.keyDown) return;
        const now = performance.now();
        const since = now - this.lastReleaseMs;
        const u = this._unitMs();
        if (this.letterPending && since >= 3 * u) {
            this._flushLetter();
            this._emitSymbol(3);
            this.letterPending = false;
        }
        if (this.wordPending && since >= 7 * u) {
            this._emitSymbol(4);
            for (const fn of this.charListeners) fn(' ');
            this.wordPending = false;
        }
    }

    _flushLetter() {
        if (!this.buf) return;
        const ch = DECODE_MAP.get(this.buf) ?? '?';
        for (const fn of this.charListeners) fn(ch);
        this.buf = '';
    }

    _unitMs() { return 1200 / this.wpm; }
    _emitSymbol(s) { for (const fn of this.symbolListeners) fn(s); }
}
