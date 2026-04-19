# Morse Key over BLE — ESP32 + Web Bluetooth

A physical Morse code key (straight key) that talks to a web-based trainer over Bluetooth Low Energy. The ESP32 reads the key on a GPIO pin, debounces in firmware, decodes the Morse timing, and exposes both **raw key events** and **decoded characters** over a custom GATT service. A vanilla-JS web app subscribes from any Chromium browser.

Two halves:
- [ble_morse_key/](ble_morse_key/) — ESP32 firmware (PlatformIO + Arduino + NimBLE)
- [web/](web/) — Static HTML/JS pages (Web Bluetooth API)

The wire format that ties them together is documented in [docs/ble_protocol.md](docs/ble_protocol.md) — that file is the single source of truth and both halves reference it verbatim.

## Browser support

Web Bluetooth is **Chromium-only**: Chrome, Edge, Opera, Brave on Windows / macOS / Linux / Android. Safari and Firefox do not support it. Pages must be served from `localhost` or `https://` — opening the HTML files directly with `file://` will not work.

---

## Hardware setup

### Bill of materials (v1, straight key only)

| Item | Notes |
|---|---|
| ESP32 dev board (DOIT DevKit V1 or any WROOM-32) | USB-powered for v1. 30- or 38-pin layout both fine. See "Tested board" below for the exact unit used in this build. |
| Straight key | Any SPST momentary contact. Bencher, Vibroplex straight, or a $5 telegraph practice key. |
| 2 jumper wires | Female-to-bare or solder direct to the key's binding posts. |
| (Optional) 0.1 µF ceramic cap | Hardware debounce assist across key terminals. Not required — software debounce is sufficient. |
| USB cable | Match your dev board (micro-USB on most WROOM boards). |

### Tested board

This project was developed and verified against the generic **ESP-WROOM-32 / ESP-32S dev board**, sold on Amazon as a 3-pack ([ASIN B08D5ZD528](https://www.amazon.com/ESP-WROOM-32-Development-Microcontroller-Integrated-Compatible/dp/B08D5ZD528)). Any board built around the ESP-WROOM-32 module will work the same — they all expose the same pinout to GPIO 4, share the BLE 4.2 radio, and accept the `esp32doit-devkit-v1` PlatformIO board profile already in [platformio.ini](ble_morse_key/platformio.ini).

Notes specific to this board family:

- **USB connector is micro-USB** (some newer ESP32 boards use USB-C; check before buying a cable).
- **USB-to-serial bridge** is typically a CP2102 or CH340. Both work out of the box on Windows 11. If `pio device monitor` can't find the port on Linux, you may need the `cp210x` or `ch341` kernel module.
- **Reset on serial open:** the bridge toggles DTR/RTS when a serial port is opened, which resets the chip. Harmless when you're just reading logs, but if you're scripting commands over serial while a BLE client is connected, set `dtr = False` and `rts = False` *before* opening the port (see "Testing the decoder without keying" below).
- **Flash mode usually auto-engages** — you shouldn't need to hold the BOOT button. If `pio run -t upload` ever stalls at "Connecting...", hold BOOT, tap EN, release BOOT.

### Wiring

```
Straight key terminal A ──────► ESP32 GPIO 4
Straight key terminal B ──────► ESP32 GND
```

That's it — two wires. The key is a simple SPST switch: when pressed, it shorts GPIO 4 to GND. No external pull-up resistor needed: the firmware enables the ESP32's internal pull-up on GPIO 4 (`pinMode(4, INPUT_PULLUP)`), so the pin idles HIGH and reads LOW when the key is down.

**Why GPIO 4?** Not a strapping pin (avoid GPIO 0, 2, 5, 12, 15 — they affect boot), not used by the USB-serial bridge (avoid GPIO 1, 3), not an input-only pin (GPIO 34–39 lack internal pull-ups). If GPIO 4 is taken on your board, GPIO 13, 14, 16, 17, 18, 19, 21, 22, 23, 25, 26, 27, 32, or 33 are equally good — change `KEY_PIN` in [ble_morse_key/src/KeyInput.h](ble_morse_key/src/KeyInput.h).

**Optional hardware debounce cap:** solder a 0.1 µF ceramic across the key's two terminals. Smooths contact bounce in hardware. Strictly optional — the 5 ms software debounce window handles typical telegraph keys cleanly on its own.

**Power:** USB from your laptop is enough (~80 mA peak with BLE active). No external supply needed.

---

## Build & flash the firmware

The firmware is a PlatformIO project at [ble_morse_key/](ble_morse_key/).

### One-time setup

1. Install [VS Code](https://code.visualstudio.com/).
2. Install the **PlatformIO IDE** extension from the marketplace.

### Build, flash, monitor

From a terminal in [ble_morse_key/](ble_morse_key/):

```bash
pio run                 # compile only
pio run -t upload       # compile + flash via USB
pio device monitor      # serial monitor (115200 baud)
```

Or use the PlatformIO sidebar buttons in VS Code (build, upload, monitor).

After flashing you should see in the serial monitor:

```
[MorseKey] booting
commands: get | set <key> <value> | save | reset | help
keys: debounce_ms (0-50), key_type (0-1), normalize (0-1), target_wpm (5-40), auto_wpm (0-1)
[MorseKey] ready
```

When you press the key, the decoded character also prints to serial.

---

## Run the web app

The web app is a static site — no build step, no dependencies. But you **must serve it over HTTP from `localhost`**; opening the HTML files directly with a `file://` URL will not work, because:

1. **Web Bluetooth requires a secure context.** `localhost` and `https://` qualify. `file://` does not, so `navigator.bluetooth` is `undefined` and Connect will throw.
2. **ES module imports are blocked under `file://`** in Chrome and Edge by CORS rules on local files. Every `import` in the page would error.

### Easiest: built-in Python server

Python 3 ships with a one-line static server. From the repo root:

```bash
cd web
python -m http.server 8000
```

Leave that terminal open. Then in Chrome / Edge / Brave:

| Page | URL |
|---|---|
| Landing / index | `http://localhost:8000/` |
| Receiver | `http://localhost:8000/receiver.html` |
| Config | `http://localhost:8000/config.html` |
| BLE Scanner | `http://localhost:8000/scanner.html` |

Stop the server with `Ctrl+C` in its terminal when you're done.

If port 8000 is taken: `python -m http.server 8080` (or any other free port). On macOS, `python` is sometimes `python3`.

### Alternatives (any of these works)

- **Node:** `npx http-server web -p 8000` (one-time download, no install)
- **PHP:** `cd web && php -S localhost:8000`
- **VS Code:** install the **Live Server** extension, right-click any HTML file → "Open with Live Server"
- **PlatformIO already in VS Code?** Add a tasks.json entry for `python -m http.server` if you want a single button to start it.

### Pages

- **[Receiver](web/receiver.html)** — connects to the key, draws a live waveform of key state, shows decoded characters in a transcript pane, optional Web Audio sidetone gated by key state. Also supports keyboard mode (see below).
- **[Trainer](web/trainer.html)** — drill mode for learning letters. The page picks a random target from a configurable set (dits-and-dahs only → all letters + numbers), plays the audio at the chosen WPM, then waits for you to key it. Green = correct, red = wrong with a "you sent: X" hint. Score, accuracy %, and streak are tracked. Works with or without a device.
- **[Config](web/config.html)** — read/write the device's settings (debounce, WPM, normalization, auto-WPM). Changes apply live and persist to NVS flash.
- **[Scanner](web/scanner.html)** — generic Web Bluetooth explorer. Connects to any BLE device, walks its services and characteristics, lets you read or subscribe per-characteristic. Useful for debugging.

### Keyboard mode (no device required)

The Trainer and Receiver each have a **"Use Space (no device)"** button. Click it instead of *Connect device* and the page treats your spacebar as a Morse straight key — hold to make a dit/dah, release for the gap. Decoding runs locally in JavaScript using the same timing rules as the firmware ([web/js/decoder.js](web/js/decoder.js) is a port of [ble_morse_key/src/MorseDecoder.cpp](ble_morse_key/src/MorseDecoder.cpp)). This is the easiest way to try the tools end-to-end before (or instead of) building any hardware.

---

## How it works

### Firmware modules

Each module exposes a single global instance and is wired together in [main.cpp](ble_morse_key/src/main.cpp).

| Module | File | Responsibility |
|---|---|---|
| `Config` | [Config.{h,cpp}](ble_morse_key/src/Config.h) | NVS-backed settings, validation, defaults |
| `KeyInput` | [KeyInput.{h,cpp}](ble_morse_key/src/KeyInput.h) | Polls GPIO, applies stable-window debounce, emits `KeyEvent`s |
| `MorseDecoder` | [MorseDecoder.{h,cpp}](ble_morse_key/src/MorseDecoder.h) | Timing state machine, dit/dah classification, Morse table lookup, optional auto-WPM (rolling avg of recent dit lengths) |
| `BleService` | [BleService.{h,cpp}](ble_morse_key/src/BleService.h) | NimBLE GATT server, 5 custom characteristics + Device Information Service |
| `SerialConsole` | [SerialConsole.{h,cpp}](ble_morse_key/src/SerialConsole.h) | USB fallback config — `get / set / save / reset / help` |

The main loop polls each module at ~2 kHz and lets callbacks plumb events between them:

```
KeyInput → (gBle.notifyKeyEvent + gDecoder.onKeyEvent)
MorseDecoder → (gBle.notifySymbol, gBle.notifyChar + Serial.print)
```

### BLE GATT layout

See [docs/ble_protocol.md](docs/ble_protocol.md) for the authoritative spec. Quick summary:

| Characteristic | Direction | Use |
|---|---|---|
| Key Event | notify | Raw debounced press/release with `millis()` timestamp — 5 bytes per event |
| Decoded Symbol | notify | Single byte: dit / dah / intra-char gap / char gap / word gap |
| Decoded Character | notify | UTF-8 character(s) as the decoder commits a letter or word boundary |
| Config | read/write | 5-byte packed struct: debounce, key_type, normalize, target_wpm, auto_wpm |
| Status | read/notify | 1 Hz: key state, current WPM, uptime |

Plus standard **Device Information Service** (`0x180A`) for manufacturer / model / firmware strings.

The device advertises with a friendly name `MorseKey-XXXX` (last two MAC bytes) and the custom service UUID, so `requestDevice` can filter on it.

### Web app

No frameworks, no bundler. ES modules only.

| File | Responsibility |
|---|---|
| [js/ble.js](web/js/ble.js) | Shared connect/discover helpers, characteristic UUIDs, payload pack/parse |
| [js/waveform.js](web/js/waveform.js) | Scrolling canvas timeline of key state |
| [js/morse.js](web/js/morse.js) | Symbol-name helpers |
| [css/style.css](web/css/style.css) | Dark theme, shared across pages |

---

## Configuration

| Field | Range | Default | Notes |
|---|---|---|---|
| `debounce_ms` | 0–50 | 5 | Stable-window debounce in ms |
| `key_type` | 0–1 | 0 | 0 = straight key, 1 = paddle (reserved, not implemented) |
| `normalize` | 0–1 | 0 | If 1, decoder snaps timings to ideal ratios. **Reserved — not yet implemented in v1** |
| `target_wpm` | 5–40 | 15 | Used as the unit basis when `auto_wpm = 0` |
| `auto_wpm` | 0–1 | 1 | If 1, `unit` ms is rolling avg of recent dit lengths |

Configurable three ways — all three update the same NVS-backed store:

1. **Web config page** — connect, edit form, click Apply.
2. **Serial console** — `set <key> <value>`.
3. **Programmatically** — write to the Config characteristic via any BLE client.

### Serial console commands

| Command | Effect |
|---|---|
| `get` | print all current settings |
| `set <key> <value>` | update one field; rejected if out of range |
| `save` | persist current values to NVS (writes happen automatically on `set`, this is for completeness) |
| `reset` | restore defaults |
| `send <text>` | synthesize Morse for `<text>` at the current `target_wpm` — feeds clean events through the same pipeline (decoder + BLE notify) as if you'd keyed perfectly. Useful for testing without a key. |
| `stop` | abort an in-progress `send` |
| `help` / `?` | print command list |

### Testing the decoder without keying

If your fist isn't steady enough yet — or you don't have a key wired up at all — the firmware can synthesize its own input. Open the serial monitor and type:

```
send CQ DE TEST
send HELLO WORLD
send SOS
```

The firmware encodes the text to Morse at the current `target_wpm`, then drives synthetic press/release events through `KeyInput::injectEvent`. Everything downstream — debounce-stage skip, decoder, BLE notifies, web Receiver waveform + transcript — behaves exactly as if you'd keyed it cleanly. Type `stop` to interrupt.

This is also handy for driving the test programmatically. Example one-shot from a separate terminal (uses PlatformIO's bundled Python so pyserial is already installed):

```bash
"$HOME/.platformio/penv/Scripts/python.exe" - <<'PY'
import serial, time
s = serial.Serial()
s.port = 'COM3'; s.baudrate = 115200; s.timeout = 0.3
s.dtr = False; s.rts = False   # IMPORTANT: prevents the ESP32 reset on port open
s.open()
time.sleep(0.2); s.reset_input_buffer()
s.write(b'send HELLO WORLD\n')
time.sleep(8)
s.close()
PY
```

The `dtr = False` / `rts = False` lines are **load-bearing** — without them, opening COM3 toggles the reset line and your BLE-connected web client will drop. Set them before `open()`.

---

## Verification — end-to-end smoke test

The intended bring-up sequence after wiring:

1. **Hardware bring-up:** before relying on real firmware, flash a 10-line GPIO sketch that prints `pressed`/`released` to serial. Confirms wiring works.
2. **Build & flash** the real firmware: `cd ble_morse_key && pio run -t upload && pio device monitor`.
3. **Serial sanity:** in the monitor, type `get` → defaults print. Press the key — decoded characters print as you key.
4. **Pre-web BLE check:** open nRF Connect on a phone, find `MorseKey-XXXX`, subscribe to the Key Event characteristic, key the device — confirm notify packets arrive.
5. **Web Bluetooth:** `cd web && python -m http.server 8000`, open `http://localhost:8000` in Chrome.
6. **Scanner page:** click Scan → pick the device → verify all 5 custom characteristics + DIS show up. Subscribe to Key Event from the scanner; key the device; see hex bytes flow in real time.
7. **Receiver page:** connect; key `CQ CQ`; verify the canvas shows expected dit/dah pattern and the transcript reads `CQ CQ`. Toggle sidetone; confirm audio gates on/off with key state.
8. **Config page:** connect; lower debounce to 0 ms; key fast — see chatter (multiple bogus events per press); raise back to 5 ms — clean. Change WPM; confirm decoder adapts.
9. **Persistence:** unplug ESP32, replug, reconnect; confirm config survived a reboot.

---

## Troubleshooting

| Symptom | Likely cause |
|---|---|
| Web page can't see the device | Wrong browser (must be Chromium); page served from `file://` (must be `localhost` / `https`); ESP32 isn't advertising — check serial for `[MorseKey] ready`. |
| `requestDevice` shows other devices but not yours | Service UUID filter — ESP32 must be advertising the custom service UUID; it does so automatically on boot. |
| Multiple key-down events per press | Debounce too low. Open Config page, raise `debounce_ms` to 5–10 ms. |
| Decoder reads `?` for letters | WPM mismatch — try toggling `auto_wpm` on, or set `target_wpm` close to your actual sending speed. |
| Build error on `NimBLE-Arduino` | Run `pio pkg update` from `ble_morse_key/`. The library is pinned to `^1.4.1` in `platformio.ini`. |
| ESP32 won't enter flash mode | Hold BOOT, tap EN, release BOOT — then upload. Some boards need this manually. |

---

## Out of scope for v1

These are deliberate omissions, listed so you know what's missing:

- Paddle / iambic keyer support (the `KeyInput` interface is structured to allow a `PaddleInput` drop-in later)
- Battery / power management (USB-only)
- OTA firmware updates
- WiFi (kept off — saves RAM, no radio contention with BLE)
- Hardware buttons (BLE config + serial console cover the use cases)
- BLE bonding / pairing security beyond default Just Works
- The `normalize` config flag is exposed but not yet wired into the decoder

---

## License

MIT — see [LICENSE](LICENSE).
