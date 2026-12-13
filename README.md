# Niklas PhD hat

A PhD hat for Niklas Monzen with an LED ring and a small magnet toy car on the hat. A controller Seeed XIAO ESP32S3 opens its own WiFi network and serves a phone page that sets the LED effects and the car speed.

- WiFi: `ESP-NM`, password `NiklasPhD2026`
- Phone page: `http://192.168.4.1` (also `http://hat.local`). Most phones open it from the WiFi sign-in popup.

This file is for Pascal Seitter (drive, FOC) and Bernd (LED ring hardware). Design and plan are in `docs/claude/`, the parts list, schematic and block diagram are in `docs/report/2026-12-12_Project_Report.pdf`.

## Status

Firmware glue and phone page are done. The phone test passed on 2026-12-12 (Jhonattan). Not tested yet: LED ring output, the 900 mA limit, the drive watchdog on hardware, and the drive with the real motor. The drive is a simulated stub until Pascal adds his code.

## Build and flash

PlatformIO, Python package `platformio`. If the user path has a space (Windows), set `PLATFORMIO_CORE_DIR` to a path without one, for example `D:\.platformio`.

    pio test -e native                          # host tests, needs gcc on PATH
    pio run -e xiao                             # build firmware
    pio run -e xiao -t upload --upload-port COM6
    pio device monitor -p COM6                  # log shows "AP ESP-NM 192.168.4.1"

Phone page (files in `data/`). `uploadfs` can fail on some PCs with "The chip stopped responding". Then build the image and write it with esptool (about 65 s):

    pio run -e xiao -t buildfs
    esptool.py --chip esp32s3 -p COM6 -b 115200 --no-stub write-flash --no-compress 0x670000 .pio\build\xiao\littlefs.bin

## Protocol

JSON text frames on the WebSocket `/ws`.

| Direction | Message | Meaning |
|---|---|---|
| phone to hat | `{"t":"light","mode":"solid\|chase\|rainbow\|pulse\|custom","color":"#RRGGBB","bri":0..255,"speed":1..10}` | LED effect, every field optional |
| phone to hat | `{"t":"pixel","i":0..LED_COUNT-1,"color":"#RRGGBB"}` | one LED, sets mode `custom` |
| phone to hat | `{"t":"drive","en":true\|false,"speed":float}` | speed in rad/s, sign is direction, clamped to +-`DRIVE_MAX_RAD_S` |
| phone to hat | `{"t":"stop"}` | `en` false, speed 0 |
| phone to hat | `{"t":"turbo"}` | speed x `TURBO_FACTOR` (2, capped at `DRIVE_MAX_RAD_S`) for `TURBO_MS` (3 s) with a comet on the ring; ignored while the drive is off, a new press restarts the 3 s, stop, drive off and the watchdog end it |
| phone to hat | `{"t":"ping"}` | keeps the watchdog alive |
| hat to phone | `{"t":"status","light":{"mode","color","bri","speed"},"pixels":[...],"drive":{"en","set","act","vbat"},"turbo":bool,"clients":n}` | every `STATUS_MS` and on connect; `pixels` only on connect and after a pixel change |

If no frame arrives for `WATCHDOG_MS` (2 s), the firmware disables the drive.

## Pins (controller Seeed XIAO ESP32S3)

| Pin | GPIO | Function |
|---|---|---|
| D0 | 1 | LED ring data (via level shifter 74AHCT125) |
| D1 | 2 | PWM phase A (IN1) |
| D3 | 4 | PWM phase B (IN2) |
| D8 | 7 | PWM phase C (IN3) |
| D9 | 8 | driver enable (EN) |
| D4 | 5 | I2C SDA (encoder AS5600) |
| D5 | 6 | I2C SCL (encoder AS5600) |
| D10 | 9 | battery voltage (pin VCC/11 of the driver) |

D2 (GPIO3) is a strapping pin and stays unused. Constants are in `include/config.h`, hardware notes in `docs/claude/2026-12-12_hardware_facts.md`.

## Where Pascal plugs in the drive

The firmware reaches the drive only through `lib/drive/drive_api.h`. `lib/drive/drive_stub.cpp` simulates it. Add `lib/drive/drive_foc.cpp` with the five functions and build with `-DDRIVE_FOC`. The rules (no blocking in `drive_update`, `drive_enable(false)` must stop the motor) are in `docs/claude/PASCAL_DRIVE_INTEGRATION.md`.

## To confirm

- LED count: 36 (Bernd) or 38 (render). `LED_COUNT` is 36 for now.
- LED data pin: D0 is not verified against the final wiring.
- Driver pin names: motor driver SimpleFOC Mini v2.3 header order on the board, and the enable polarity (assumed active high).
- Supply: SimpleFOC Mini minimum is 5 V on GitHub and Makerfabs but 8 V in the v2.3 docs. A LiPo 2S gives 6.0 to 8.4 V.
- Encoder interface: 3 wires analog or I2C. The pins above assume I2C.
- Motor HT2205: pole pairs and phase resistance (7 pole pairs and about 10 Ohm are typical for gimbal motors, not verified for this one).
