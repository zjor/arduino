# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## Overview

A collection of independent Arduino/ESP32 hobby projects. There is no root build: each project is built from its own directory, and projects do not share code (see "Copied modules"). `README.md` catalogs only some of them.

Two kinds of firmware project:

- **PlatformIO**: has a `platformio.ini`; code is in `src/main.cpp`. The target board is set per project (Uno, Nano, ESP32 variants, STM32 Black Pill).
- **Arduino IDE sketches**: a `.ino` in a directory of the same name, with no manifest. Board and library versions are not recorded; infer them from the `#include`s and header comments.

Some projects also have a host-side companion: a Svelte or Node UI, Processing/Java (Maven), or an Android app (Gradle).

`inventory/` holds one Markdown file per physical board or part (specs, ASCII top view, pinout). Check it before choosing pins.

## Commands

PlatformIO, from the repo root (or `cd` into the project and drop `-d`):

```bash
pio run -d <project>              # build
pio run -d <project> -t upload    # flash the connected board
pio device monitor -d <project>   # serial monitor
pio run -d meteo-station -e nano  # pick one env; meteo-station defines both uno and nano
```

There are no firmware tests and no linter. The `test/` directories hold only the PlatformIO placeholder README, and the Java/Android tests are generated stubs. A successful `pio run` is the available check.

Frontend for `ble-provisioning/esp32-thing-plus-c-rgb` (in `frontend/`):

```bash
npm run dev                             # calls the device at VITE_BASE_URL from .env (a hardcoded LAN IP)
npm run build && npm run awot-static    # regenerate ../src/StaticFiles.h from dist/
```

`rotary_encoder/js-ui`: `npm start` serves on port 3000. The serial port path is hardcoded in `index.js`, which also emits generated test data alongside the real readings.

## Generated files

Web pages are compiled into the firmware as byte arrays. Edit the source, regenerate, then reflash:

- `ble-provisioning/esp32-thing-plus-c-rgb/src/StaticFiles.h` comes from the Svelte build (above).
- `esp32-thing/*/static_index.h` comes from `index.html`. `convert_to_hex.py` prints the array to stdout; run it from the sketch directory.

## BLE provisioning (ESP32)

`BLEProvisioning` is used by `ble-provisioning/esp32-thing-plus-c-rgb` and `iot-toggle`:

1. It exposes a BLE service with writable SSID and password characteristics, plus status and IP characteristics that notify.
2. Once both credentials are written, it calls the callback set with `set_on_credentials_ready_callback`.
3. The application connects to WiFi and reports back through `set_wifi_status` and `set_ip_address`.

The UUIDs and status strings in `BLEProvisioning.h` are the contract with the BLE client, which is not in this repo.

What each project does with the credentials:

- **esp32-thing-plus-c-rgb** connects in a FreeRTOS task, then serves the Svelte UI and `GET/POST /api/rgb` using aWOT. Credentials are not persisted.
- **iot-toggle** stores credentials in EEPROM (`lib/credentials`, 64 bytes in total) and runs a state machine in `src/main.cpp`. The `handlers[]` array is indexed by `device_status_t`, so keep the two in the same order. `set_status()` runs the entry action (`on_*`); `loop()` runs the current state's `handle_*`. Entering `BLE_PROVISIONING` erases the stored credentials. State changes are sent over HTTP to an MQTT-to-Telegram service.

`iot-toggle` does not build until you copy `src/credentials.h.template` to `src/credentials.h` (gitignored) and fill in the bot login.

## Copied modules

Shared code is copied between projects, so a fix in one copy does not reach the others:

- `BLEProvisioning`: `ble-provisioning/esp32-thing-plus-c-rgb/src/provisioning` and `iot-toggle/lib/provisioning` have the same code. The copy in `esp32-rgb-led-indicator` is an empty stub.
- `PID` and `TimedTask`: `dc_servo` and `dc_torque_control/dc-motor-control` have versions that differ.

The exception is `ccu2020_v1.0`: the transmitter and receiver both use `libraries/JoystickShieldRF`, through `lib_extra_dirs`. It defines the `Packet` bitfield sent over nRF24, so reflash both boards after changing it.

## Motor control

`dc_torque_control/dc-motor-control` runs cascaded PID loops (position → velocity → current) every 1 ms. Each loop's output is the next loop's target. It sets Timer1 to about 31 kHz PWM on pin 9, so other uses of Timer1 will conflict.
