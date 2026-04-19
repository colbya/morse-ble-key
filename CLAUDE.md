# Project context for Claude

This file is for future Claude sessions resuming work on this project. Read this first, then [docs/ble_protocol.md](docs/ble_protocol.md), then [ble_morse_key/src/main.cpp](ble_morse_key/src/main.cpp) — together they give the full picture in under 200 lines.

## What this is

ESP32 Morse key (straight key on GPIO 4) that publishes key events and decoded Morse over BLE to a Web Bluetooth client. Two halves: firmware in [ble_morse_key/](ble_morse_key/), web app in [web/](web/).

## Status

v1 implementation complete and verified on real hardware. The user wired a straight key to GPIO 4 (DOIT DevKit V1), flashed, and we confirmed end-to-end: physical keying produces clean BLE notifies that the web Receiver decodes correctly. The synthetic `send` playback (see "Dev helpers" below) further verified the decoder against `CQ`, `HELLO WORLD`, and `SOS`.

Build footprint with the Playback module: 12.2% RAM, 46.4% flash on `esp32doit-devkit-v1`.

## How to verify a change still works

- **Firmware build:** `cd ble_morse_key && /c/Users/colby/.platformio/penv/Scripts/pio.exe run` — full path because `pio` isn't on PATH on this machine.
- **Web syntax sanity:** the JS is vanilla ES modules; no test runner. To smoke-test, `cd web && python -m http.server 8000` and open `http://localhost:8000` in Chrome — the user runs this themselves; you cannot reach a browser from the harness.

## Decisions locked in (don't relitigate without asking)

- **Board:** Classic ESP32 (WROOM, BLE 4.2). User has the generic ESP-WROOM-32 / ESP-32S dev board sold as Amazon ASIN B08D5ZD528 (3-pack). Pin layout matches the `esp32doit-devkit-v1` PlatformIO profile already in `platformio.ini` — don't change it without checking.
- **Pin:** Straight key on GPIO 4 to GND, internal pull-up. Reasoning in README under "Hardware setup".
- **Debounce:** software only, on the ESP32 (not in the browser). Default 5 ms stable window, configurable 0–50.
- **No WiFi.** BLE-only firmware to save RAM and avoid radio contention.
- **BLE payload:** publish *both* raw key events *and* decoded symbols/chars. Preserves operator "fist" while keeping simple clients simple.
- **Normalization off by default.** Toggle exposed but currently a no-op in the decoder (see "Known gaps").
- **Web stack:** vanilla JS, ES modules, no build step, no framework. Keep it that way.
- **Library:** NimBLE-Arduino (smaller than the default ESP32 BLE lib).
- **Out of scope for v1:** paddle/iambic, battery, OTA, security beyond Just Works pairing.

## Repo conventions

- Each firmware module exposes a single global instance (`gConfig`, `gKeyInput`, `gDecoder`, `gBle`, `gConsole`, `gPlayback`). Wiring lives in `main.cpp`. Don't introduce DI frameworks.
- Both halves reference [docs/ble_protocol.md](docs/ble_protocol.md) UUIDs verbatim. **If you change a UUID or payload format, update three places: the protocol doc, [ble_morse_key/src/BleService.cpp](ble_morse_key/src/BleService.cpp), and [web/js/ble.js](web/js/ble.js).** Treat the doc as the source of truth — change it first.
- Firmware comments: only when the *why* is non-obvious. Don't narrate what the code does.
- Web pages share [web/css/style.css](web/css/style.css) and [web/js/ble.js](web/js/ble.js). New pages should reuse both.
- The `Config` characteristic is a packed 5-byte struct. Order matters — keep firmware `ConfigData` and web `parseConfig`/`packConfig` in lockstep.

## Known gaps / candidates for next work

- **`normalize` config field is a no-op.** It's wired through Config + Serial + Web UI, but [MorseDecoder.cpp](ble_morse_key/src/MorseDecoder.cpp) never reads `gConfig.data().normalize`. Either implement it (snap captured dit/dah lengths to ideal ratios before emitting symbols) or remove the field. Clarify with the user which they want.
- **Paddle / iambic support.** `KeyInput` is intentionally a class with one global `gKeyInput`; refactoring to an abstract base + `StraightKeyInput` / `PaddleInput` subclasses is the natural next step. The `key_type` config field is reserved for this.
- **Battery service.** Not added because v1 is USB-only. If the user adds a LiPo, add the standard Battery Service (`0x180F`).
- **OTA updates.** Not implemented.
- **Bonding/pairing.** Default Just Works only — fine for hobby use, not fine for shared workshops.
- **Hardware bring-up sketch.** README's verification step 1 mentions a 10-line GPIO test sketch that doesn't exist as a file. If the user struggles with hardware, write one in `ble_morse_key/test/` or as a separate PlatformIO env.

## Dev helpers

- **Synthetic Morse playback.** [Playback.{h,cpp}](ble_morse_key/src/Playback.h) holds a step state machine driven by a serial `send <text>` command. It encodes text to Morse at the configured `target_wpm` and feeds press/release events through `KeyInput::injectEvent` (which bypasses GPIO polling — see `beginExternalDriving`/`endExternalDriving`). Useful for verifying the decoder without a clean fist. Type `stop` to abort.
- **Driving serial without resetting the ESP32.** The DOIT DevKit V1's USB-serial bridge toggles DTR/RTS on port open by default, which resets the chip and drops any active BLE connection. When scripting with pyserial, set `dtr = False` and `rts = False` *before* `open()`. Concrete one-shot snippet is in [README.md](README.md) under "Testing the decoder without keying".
- **PlatformIO bundles its own Python.** `~/.platformio/penv/Scripts/python.exe` already has pyserial installed. The system Python on this machine (msys2's `/usr/bin/python`) does not.

## How to resume

1. Read this file.
2. Read [docs/ble_protocol.md](docs/ble_protocol.md) — load-bearing contract between the two halves.
3. Skim [ble_morse_key/src/main.cpp](ble_morse_key/src/main.cpp) to see how modules wire together (~40 lines).
4. `git log --oneline` for recent context.
5. Original design conversation (ChatGPT voice transcript, questions + answers) is in [ble_morse_key_chat.pdf](ble_morse_key_chat.pdf) if you need broader rationale on a design choice.

## User profile (relevant for tone, not technical depth)

The user is comfortable with software but treats this as an exploratory hobby project (Morse code trainer + amateur radio adjacent). They appreciate concise direct answers, ask good follow-up questions, and will course-correct if you over-engineer. Don't add abstractions they didn't ask for.
