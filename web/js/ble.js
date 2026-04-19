export const SERVICE_UUID   = '2c43000a-7c33-4f1a-9b5e-d0a52a6a5a01';
export const CHAR_KEY_EVENT = '2c43000a-7c33-4f1a-9b5e-d0a52a6a5a02';
export const CHAR_SYMBOL    = '2c43000a-7c33-4f1a-9b5e-d0a52a6a5a03';
export const CHAR_CHAR      = '2c43000a-7c33-4f1a-9b5e-d0a52a6a5a04';
export const CHAR_CONFIG    = '2c43000a-7c33-4f1a-9b5e-d0a52a6a5a05';
export const CHAR_STATUS    = '2c43000a-7c33-4f1a-9b5e-d0a52a6a5a06';

export const DIS_UUID = 0x180A;

export const ALL_MORSE_CHARS = [
    CHAR_KEY_EVENT, CHAR_SYMBOL, CHAR_CHAR, CHAR_CONFIG, CHAR_STATUS,
];

export function supported() {
    return typeof navigator !== 'undefined' && !!navigator.bluetooth;
}

export async function connectMorseKey({ onDisconnect } = {}) {
    if (!supported()) throw new Error('Web Bluetooth is not available in this browser. Use Chrome, Edge, or Opera.');
    const device = await navigator.bluetooth.requestDevice({
        filters: [{ services: [SERVICE_UUID] }],
        optionalServices: [DIS_UUID],
    });
    if (onDisconnect) device.addEventListener('gattserverdisconnected', onDisconnect);
    const server = await device.gatt.connect();
    const service = await server.getPrimaryService(SERVICE_UUID);
    const characteristics = {};
    for (const uuid of ALL_MORSE_CHARS) {
        try { characteristics[uuid] = await service.getCharacteristic(uuid); }
        catch (e) { console.warn('missing characteristic', uuid, e); }
    }
    return { device, server, service, characteristics };
}

export async function scanAny({ onDisconnect } = {}) {
    if (!supported()) throw new Error('Web Bluetooth is not available in this browser.');
    const device = await navigator.bluetooth.requestDevice({
        acceptAllDevices: true,
        optionalServices: [SERVICE_UUID, DIS_UUID, 0x180F, 0x1800, 0x1801],
    });
    if (onDisconnect) device.addEventListener('gattserverdisconnected', onDisconnect);
    const server = await device.gatt.connect();
    return { device, server };
}

export async function subscribe(characteristic, handler) {
    await characteristic.startNotifications();
    characteristic.addEventListener('characteristicvaluechanged', (ev) => {
        handler(ev.target.value);
    });
    return characteristic;
}

export function parseKeyEvent(dv) {
    return {
        type: dv.getUint8(0),
        timestamp_ms: dv.getUint32(1, true),
    };
}

export function parseConfig(dv) {
    return {
        debounce_ms: dv.getUint8(0),
        key_type:    dv.getUint8(1),
        normalize:   dv.getUint8(2),
        target_wpm:  dv.getUint8(3),
        auto_wpm:    dv.getUint8(4),
    };
}

export function packConfig(cfg) {
    const buf = new Uint8Array(5);
    buf[0] = cfg.debounce_ms & 0xff;
    buf[1] = cfg.key_type & 0xff;
    buf[2] = cfg.normalize & 0xff;
    buf[3] = cfg.target_wpm & 0xff;
    buf[4] = cfg.auto_wpm & 0xff;
    return buf;
}

export function parseStatus(dv) {
    return {
        key_state:   dv.getUint8(0),
        current_wpm: dv.getUint8(1),
        uptime_s:    dv.getUint32(2, true),
    };
}

export function bytesToHex(dv) {
    const out = [];
    for (let i = 0; i < dv.byteLength; i++) {
        out.push(dv.getUint8(i).toString(16).padStart(2, '0'));
    }
    return out.join(' ');
}

export function bytesToAscii(dv) {
    let out = '';
    for (let i = 0; i < dv.byteLength; i++) {
        const b = dv.getUint8(i);
        out += (b >= 0x20 && b < 0x7f) ? String.fromCharCode(b) : '.';
    }
    return out;
}
