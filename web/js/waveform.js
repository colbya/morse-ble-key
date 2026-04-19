export class Waveform {
    constructor(canvas, { windowMs = 8000 } = {}) {
        this.canvas = canvas;
        this.ctx = canvas.getContext('2d');
        this.windowMs = windowMs;
        this.events = [];
        this.currentState = 0;
        this.deviceEpoch = null;
        this.lastDrawAt = performance.now();
        this._resize();
        window.addEventListener('resize', () => this._resize());
        requestAnimationFrame(() => this._loop());
    }

    _resize() {
        const dpr = window.devicePixelRatio || 1;
        const rect = this.canvas.getBoundingClientRect();
        this.canvas.width = rect.width * dpr;
        this.canvas.height = rect.height * dpr;
        this.ctx.setTransform(dpr, 0, 0, dpr, 0, 0);
        this.w = rect.width;
        this.h = rect.height;
    }

    pushEvent({ type, timestamp_ms }) {
        const now = performance.now();
        if (this.deviceEpoch === null) {
            this.deviceEpoch = now - timestamp_ms;
        }
        const localT = this.deviceEpoch + timestamp_ms;
        this.events.push({ type, t: localT });
        this.currentState = type;
        const cutoff = now - this.windowMs - 1000;
        while (this.events.length && this.events[0].t < cutoff) this.events.shift();
    }

    _loop() {
        this._draw(performance.now());
        requestAnimationFrame(() => this._loop());
    }

    _draw(now) {
        const ctx = this.ctx;
        const w = this.w, h = this.h;
        ctx.fillStyle = '#0e1116';
        ctx.fillRect(0, 0, w, h);

        ctx.strokeStyle = '#1f2937';
        ctx.lineWidth = 1;
        for (let s = 1; s <= 8; s++) {
            const x = w - (s * 1000 * w / this.windowMs);
            ctx.beginPath();
            ctx.moveTo(x, 0);
            ctx.lineTo(x, h);
            ctx.stroke();
        }

        const baselineY = h * 0.7;
        const upY = h * 0.25;
        ctx.strokeStyle = '#475569';
        ctx.beginPath();
        ctx.moveTo(0, baselineY); ctx.lineTo(w, baselineY);
        ctx.stroke();

        const t0 = now - this.windowMs;
        const tToX = (t) => (t - t0) * w / this.windowMs;

        let state = 0;
        if (this.events.length) {
            for (const e of this.events) {
                if (e.t < t0) state = e.type;
                else break;
            }
        }
        let lastX = 0;
        let lastY = state ? upY : baselineY;
        ctx.strokeStyle = '#22d3ee';
        ctx.lineWidth = 2;
        ctx.beginPath();
        ctx.moveTo(lastX, lastY);

        for (const e of this.events) {
            if (e.t < t0) continue;
            const x = tToX(e.t);
            ctx.lineTo(x, lastY);
            const y = e.type ? upY : baselineY;
            ctx.lineTo(x, y);
            lastY = y;
            lastX = x;
        }
        const liveY = this.currentState ? upY : baselineY;
        const liveX = tToX(now);
        ctx.lineTo(liveX, liveY);
        ctx.stroke();

        ctx.fillStyle = '#9ca3af';
        ctx.font = '11px ui-monospace, monospace';
        ctx.fillText('-8s', 4, h - 4);
        ctx.fillText('now', w - 28, h - 4);
    }

    clear() {
        this.events = [];
        this.deviceEpoch = null;
        this.currentState = 0;
    }
}
