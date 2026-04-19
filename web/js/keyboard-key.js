/**
 * Treats a keyboard key (default: Space) as a Morse straight key.
 * Emits the same { type: 0|1, timestamp_ms } shape as the BLE Key Event
 * characteristic, so downstream consumers don't care which source they came from.
 */
export class KeyboardKey {
    constructor({ key = ' ' } = {}) {
        this.key = key;
        this.listeners = [];
        this.pressed = false;
        this._down = null;
        this._up = null;
    }

    onKey(fn) { this.listeners.push(fn); }

    isPressed() { return this.pressed; }

    enable() {
        if (this._down) return;
        this._down = (e) => {
            if (e.key !== this.key) return;
            if (e.repeat) { e.preventDefault(); return; }
            e.preventDefault();
            if (this.pressed) return;
            this.pressed = true;
            this._emit({ type: 1, timestamp_ms: performance.now() });
        };
        this._up = (e) => {
            if (e.key !== this.key) return;
            e.preventDefault();
            if (!this.pressed) return;
            this.pressed = false;
            this._emit({ type: 0, timestamp_ms: performance.now() });
        };
        document.addEventListener('keydown', this._down);
        document.addEventListener('keyup', this._up);
    }

    disable() {
        if (this._down) document.removeEventListener('keydown', this._down);
        if (this._up) document.removeEventListener('keyup', this._up);
        this._down = null;
        this._up = null;
        if (this.pressed) {
            this.pressed = false;
            this._emit({ type: 0, timestamp_ms: performance.now() });
        }
    }

    _emit(ev) { for (const fn of this.listeners) fn(ev); }
}
