# Morse Key BLE Protocol

Single source of truth for the GATT layer. Both [firmware/src/BleService.cpp](../firmware/src/BleService.cpp) and [web/js/ble.js](../web/js/ble.js) reference these UUIDs and payload formats.

## Identity

- **Advertised name:** `MorseKey-XXXX` where `XXXX` = last 2 bytes of MAC, hex.
- **Advertised service:** the custom service UUID below (so `requestDevice` can filter on it).

## Service

| Name | UUID |
|---|---|
| Morse Key Service | `2c43000a-7c33-4f1a-9b5e-d0a52a6a5a01` |

## Characteristics

All custom characteristics are little-endian. Multi-byte timestamps use `uint32_t` (4 bytes LE).

| # | Name | UUID | Properties | Payload |
|---|---|---|---|---|
| 1 | Key Event | `2c43000a-7c33-4f1a-9b5e-d0a52a6a5a02` | notify | `[type:u8][millis:u32]` (5 bytes) |
| 2 | Decoded Symbol | `2c43000a-7c33-4f1a-9b5e-d0a52a6a5a03` | notify | `[symbol:u8]` (1 byte) |
| 3 | Decoded Character | `2c43000a-7c33-4f1a-9b5e-d0a52a6a5a04` | notify | UTF-8 string fragment (1+ bytes, no terminator) |
| 4 | Config | `2c43000a-7c33-4f1a-9b5e-d0a52a6a5a05` | read, write | `[debounce_ms:u8][key_type:u8][normalize:u8][target_wpm:u8][auto_wpm:u8]` (5 bytes) |
| 5 | Status | `2c43000a-7c33-4f1a-9b5e-d0a52a6a5a06` | read, notify | `[key_state:u8][current_wpm:u8][uptime_s:u32]` (6 bytes) |

### Key Event types

| Value | Meaning |
|---|---|
| `0x00` | Released (key up) |
| `0x01` | Pressed (key down) |

`millis` is the firmware uptime in milliseconds when the debounced transition was confirmed. Wraps every ~49 days; the web client should compute deltas, not absolute times.

### Decoded Symbol values

| Value | Meaning |
|---|---|
| `0x00` | Dit (`.`) |
| `0x01` | Dah (`-`) |
| `0x02` | Intra-character gap |
| `0x03` | Inter-character gap (letter boundary) |
| `0x04` | Word gap |

### Config fields

| Field | Range | Default | Notes |
|---|---|---|---|
| `debounce_ms` | 0–50 | 5 | Stable-window debounce in milliseconds |
| `key_type` | 0–1 | 0 | 0 = straight, 1 = paddle (reserved, not implemented) |
| `normalize` | 0–1 | 0 | If 1, decoder snaps dit/dah lengths to ideal ratios |
| `target_wpm` | 5–40 | 15 | Used as the unit basis when `auto_wpm = 0` |
| `auto_wpm` | 0–1 | 1 | If 1, `unit` ms is rolling avg of recent dit lengths |

A write with any field out of range is rejected (no partial application). Valid writes are persisted to NVS immediately.

### Status

| Field | Notes |
|---|---|
| `key_state` | Live debounced state: 0 = released, 1 = pressed |
| `current_wpm` | Decoder's current WPM estimate (matches `target_wpm` when `auto_wpm = 0`) |
| `uptime_s` | Seconds since boot |

Notified once per second while at least one client is subscribed.

## Standard services

- **Device Information Service** (`0x180A`) — Manufacturer Name, Model Number, Firmware Revision strings.

## Connection lifecycle

1. ESP32 advertises with the service UUID in its advertisement payload.
2. Web client calls `navigator.bluetooth.requestDevice({ filters: [{ services: [SERVICE_UUID] }], optionalServices: [...] })`.
3. After GATT connect, client discovers the Morse Key Service and characteristics.
4. Client subscribes to whichever notify characteristics it cares about (typically Key Event + Decoded Character for the receiver page).
5. Client may read/write Config at any time; writes apply live and persist.

## MTU

Default ATT MTU (23 bytes, 20-byte payload) is sufficient — every notify payload above is ≤ 6 bytes. No MTU negotiation required.
