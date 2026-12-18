# Niklas PhD hat

A PhD hat for Niklas Monzen with an LED ring and a small magnet toy car on the hat. Two Seeed XIAO ESP32S3 boards share the work:

- ESP-LEDs (PlatformIO env `leds`, `src/leds/`) opens the WiFi network, serves the phone page, drives the LED ring and forwards the drive commands to ESP-motor by ESP-NOW. It runs from the power bank (VARTA 20000, USB-A), so it never sleeps: the power bank switches off at low load.
- ESP-motor (env `motor`, `src/motor/main.cpp`) receives the commands and runs the FOC drive. It has no access point.

- WiFi: `ESP-NM`, password `NiklasPhD2026`, channel 1
- Phone page: `http://192.168.4.1` (also `http://hat.local`). Most phones open it from the WiFi sign-in popup.

This file is for Pascal Seitter (drive, FOC) and Bernd (LED ring hardware). Design and plan are in `docs/claude/`, the parts list, schematic and block diagram are in `docs/report/2026-12-12_Project_Report.pdf`. The Berndole-LED hardware docs (README in German) are in Pascal's OneDrive folder "Doktorhut/Berndole-LED".

## Status

ESP-LEDs was flashed and checked on 2026-12-17 (Lab PC, COM10): the serial log shows "AP ESP-NM 192.168.4.1 up" and "ESP-NOW link up, channel 1". The phone test of the earlier single-board version passed on 2026-12-12 (Jhonattan). 48 host tests pass, including the new suite `test/test_link`.

Not tested yet: LED ring output, the ESP-NOW link between two real boards, and the drive with the real motor. Env `motor` drives a brushed DC motor (or an LED) open loop with PWM on D0 / GPIO1 (`-DDRIVE_DC`); the actual speed ramps at `DRIVE_RAMP_PCT_PER_S` (0 to 100 % in 1 s). Pascal's FOC drive would need `-DDRIVE_FOC` instead. Without a drive flag the stub simulates it.

The old board, if it still runs the single-board firmware, also opens the AP `ESP-NM`. Reflash it with env `motor` before both boards run together.

## Build and flash

PlatformIO, Python package `platformio`. If the user path has a space (Windows), set `PLATFORMIO_CORE_DIR` to a path without one, for example `D:\.platformio`.

    pio test -e native                                   # host tests, needs gcc on PATH
    pio run -e leds -t upload --upload-port COMx         # ESP-LEDs firmware
    pio run -e leds -t uploadfs --upload-port COMx       # phone page, only on ESP-LEDs
    pio run -e motor -t upload --upload-port COMy        # ESP-motor firmware
    pio device monitor -p COMx                           # ESP-LEDs log shows "AP ESP-NM 192.168.4.1 up"

The phone page (files in `data/`) goes only to ESP-LEDs. `uploadfs` worked directly on the Lab PC, but on some PCs it fails with "The chip stopped responding". Then build the image and write it with esptool (about 65 s):

    pio run -e leds -t buildfs
    esptool.py --chip esp32s3 -p COMx -b 115200 --no-stub write-flash --no-compress 0x670000 .pio\build\leds\littlefs.bin

## Protocol

Phone to ESP-LEDs: JSON text frames on the WebSocket `/ws`.

| Direction | Message | Meaning |
|---|---|---|
| phone to hat | `{"t":"light","mode":"solid\|chase\|rainbow\|pulse\|custom\|off","color":"#RRGGBB","bri":0..255,"speed":1..10}` | LED effect, every field optional; mode `off` = all dark. Chase direction is fixed by `CHASE_DIR_SIGN` and the setting `chase_rev` (the speed is never negative) |
| phone to hat | `{"t":"pixel","i":0..LED_COUNT-1,"color":"#RRGGBB"}` | one LED, sets mode `custom` |
| phone to hat | `{"t":"drive","en":true\|false,"speed":float}` | speed in percent, 0..100 (`DRIVE_MAX_PCT`), 100 % speed = 100 % duty; open loop and unidirectional, negative values are clamped to 0 |
| phone to hat | `{"t":"stop"}` | `en` false, speed 0 |
| phone to hat | `{"t":"turbo"}` | speed x `TURBO_FACTOR` (2, capped at 100 %) for `TURBO_MS` (3 s) with a comet on the ring; ignored while the drive is off, a new press restarts the 3 s, stop, drive off and the watchdog end it |
| phone to hat | `{"t":"config","chase_rev":true\|false}` | Chase runs against the drive direction; saved in NVS on ESP-LEDs (survives power-off), page: section Settings |
| phone to hat | `{"t":"ping"}` | keeps the watchdog alive |
| hat to phone | `{"t":"status","light":{"mode","color","bri","speed"},"pixels":[...],"drive":{"en","set","act","vbat","link"},"turbo":bool,"config":{"chase_rev"},"clients":n}` | every `STATUS_MS` and on connect; `pixels` only on connect and after a pixel change |

In the status, `en` and `set` are what the phone asked for. `act` and `vbat` come from ESP-motor and are 0 and null while the link is down. `link` is true while ESP-motor answers; when it is false the page shows "Motor not connected" instead of the battery text.

If no frame arrives from the phone for `WATCHDOG_MS` (2 s), ESP-LEDs disables the drive. The turbo logic also stays on ESP-LEDs.

### ESP-NOW link (ESP-LEDs and ESP-motor)

ESP-NOW is used instead of Bluetooth because it runs on the same radio and channel as the access point, needs no pairing, has about 1 ms latency and takes little code. BLE next to the AP would share air time and need a pairing step.

Both boards use WiFi channel 1 (`LINK_CHANNEL`). ESP-motor runs in station mode without connecting, with power save off. Frames are broadcast, one fixed-size binary `LinkFrame` (`lib/link/link_msg.h`): magic `0x4D4E5448`, version 3, type, sequence number, `en`, `set_pct`, `act_pct`, `vbat` (speed in percent, `act_pct` is the duty applied by ESP-motor). Frames with a wrong length, magic, version or type are dropped.

| Frame | From | When |
|---|---|---|
| `LINK_CMD` | ESP-LEDs | every `LINK_PERIOD_MS` (100 ms) and on every change, at most every `LINK_MIN_GAP_MS` (20 ms) |
| `LINK_STATUS` | ESP-motor | every `STATUS_MS` (200 ms): `en`, `set`, `act`, `vbat` |

If no command arrives for `LINK_TIMEOUT_MS` (500 ms), ESP-motor stops the drive. The on-board user LED of ESP-motor (GPIO21) is on while the link is alive. ESP-motor logs to serial every 2 s.

## Pins

ESP-LEDs (Seeed XIAO ESP32S3):

| Pin | GPIO | Function |
|---|---|---|
| D1 | 2 | LED ring data, through two inverters of a SN74HCT14N (non-inverting overall) and 330 Ohm to DIN |

The ring has 38 WS2812B (`LED_COUNT`) with a 900 mA limit (`LED_MAX_MA`).

ESP-motor (Seeed XIAO ESP32S3):

| Pin | GPIO | Function |
|---|---|---|
| D1 | 2 | PWM phase A (IN1) |
| D3 | 4 | PWM phase B (IN2) |
| D8 | 7 | PWM phase C (IN3) |
| D9 | 8 | driver enable (EN) |
| D4 | 5 | I2C SDA (encoder AS5600) |
| D5 | 6 | I2C SCL (encoder AS5600) |
| D10 | 9 | battery voltage (pin VCC/11 of the driver) |
| - | 21 | on-board user LED, link alive |

D2 (GPIO3) is a strapping pin and stays unused. Constants are in `include/config.h`, hardware notes in `docs/claude/2026-12-12_hardware_facts.md`.

## Where Pascal plugs in the drive

The ESP-motor firmware reaches the drive only through `lib/drive/drive_api.h`. `lib/drive/drive_dc.cpp` (env `motor`, `-DDRIVE_DC`) is the open-loop DC drive and `lib/drive/drive_stub.cpp` simulates it. Add `lib/drive/drive_foc.cpp` with the five functions, then replace `-DDRIVE_DC` by `-DDRIVE_FOC` in the `build_flags` and SimpleFOC to the `lib_deps` of env `motor` in `platformio.ini`. The rules (no blocking in `drive_update`, `drive_enable(false)` must stop the motor) are in `docs/claude/PASCAL_DRIVE_INTEGRATION.md`.

## To confirm

- Driver pin names: motor driver SimpleFOC Mini v2.3 header order on the board, and the enable polarity (assumed active high).
- Supply: SimpleFOC Mini minimum is 5 V on GitHub and Makerfabs but 8 V in the v2.3 docs. A LiPo 2S gives 6.0 to 8.4 V.
- Encoder interface: 3 wires analog or I2C. The pins above assume I2C.
- Motor HT2205: pole pairs and phase resistance (7 pole pairs and about 10 Ohm are typical for gimbal motors, not verified for this one).
