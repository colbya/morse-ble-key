import { ENCODE } from './morse.js';

export class MorseAudio {
    constructor({ pitch = 650, volume = 0.15 } = {}) {
        this.ctx = null;
        this.osc = null;
        this.gain = null;
        this.pitch = pitch;
        this.volume = volume;
        this._stopRequested = false;
        this._timer = null;
        this._resolve = null;
    }

    ensure() {
        if (this.ctx) return;
        this.ctx = new (window.AudioContext || window.webkitAudioContext)();
        this.osc = this.ctx.createOscillator();
        this.gain = this.ctx.createGain();
        this.sidetoneGain = this.ctx.createGain();
        this.gain.gain.value = 0;
        this.sidetoneGain.gain.value = 0;
        this.osc.frequency.value = this.pitch;
        this.osc.connect(this.gain).connect(this.ctx.destination);
        this.osc.connect(this.sidetoneGain).connect(this.ctx.destination);
        this.osc.start();
    }

    setPitch(p) {
        this.pitch = p;
        if (this.osc) this.osc.frequency.value = p;
    }

    setVolume(v) { this.volume = v; }

    sidetone(on) {
        if (!this.sidetoneGain) return;
        const target = on ? this.volume : 0;
        this.sidetoneGain.gain.setTargetAtTime(target, this.ctx.currentTime, 0.005);
    }

    play(text, wpm) {
        this.ensure();
        this.stop();
        this._stopRequested = false;
        const ctx = this.ctx;
        const unit = 1.2 / wpm;
        let t = ctx.currentTime + 0.05;
        let firstLetter = true;

        for (const rawCh of text.toUpperCase()) {
            if (this._stopRequested) break;
            if (rawCh === ' ') {
                t += 4 * unit;
                firstLetter = true;
                continue;
            }
            const code = ENCODE[rawCh];
            if (!code) continue;
            if (!firstLetter) t += 2 * unit;
            firstLetter = false;
            for (let i = 0; i < code.length; i++) {
                const dur = (code[i] === '-' ? 3 : 1) * unit;
                this.gain.gain.setValueAtTime(this.volume, t);
                this.gain.gain.setValueAtTime(0, t + dur);
                t += dur + unit;
            }
        }

        const totalMs = (t - ctx.currentTime) * 1000;
        return new Promise((resolve) => {
            this._resolve = resolve;
            this._timer = setTimeout(() => {
                this._timer = null;
                this._resolve = null;
                resolve();
            }, totalMs);
        });
    }

    stop() {
        this._stopRequested = true;
        if (this.gain && this.ctx) {
            this.gain.gain.cancelScheduledValues(this.ctx.currentTime);
            this.gain.gain.setValueAtTime(0, this.ctx.currentTime);
        }
        if (this._timer) {
            clearTimeout(this._timer);
            this._timer = null;
        }
        if (this._resolve) {
            this._resolve();
            this._resolve = null;
        }
    }
}
