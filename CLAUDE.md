# CLAUDE.md: Niklas PhD hat (ESP32_hat)

Read this first. It tells Claude (and people) how the hat is built, where the facts are and how to build and flash without breaking things. State of 2026-12-18.

## What it is

A PhD hat with an LED ring and a magnet toy car. Two Seeed XIAO ESP32S3 boards:

| Board | PlatformIO env | Does |
|---|---|---|
| ESP-LEDs | `leds` (`src/leds/`) | WiFi access point `ESP-NM` (password in `include/config.h`), phone page at http://192.168.4.1, LED ring (38 WS2812B on D1), sends drive commands by ESP-NOW |
| ESP-motor | `motor` (`src/motor/`, `lib/drive/drive_motor.cpp`) | Receives the commands, drives either the brushed DC motor (PWM on D0) or the brushless gimbal motor DYS BGM2208-70 through a SimpleFOC Mini v2.3 (open loop, no encoder). The phone selects which one; one motor at a time |

## Where to look

| Topic | File |
|---|---|
| Wiring of ESP-motor, SimpleFOC Mini, jumper colours, bench log | `docs/claude/2026-12-18_bldc_simplefoc_wiring.md` |
| How the boards talk (phone, ESP-NOW, PWM to the Mini) | `docs/claude/2026-12-18_how_the_boards_talk.md` |
| Part facts with sources (V = verified, ? = unknown, ! = risk) | `docs/claude/2026-12-12_hardware_facts.md` |
| Protocol tables, pins, build commands | `README.md` |
| Drive interface for other drive code | `docs/claude/PASCAL_DRIVE_INTEGRATION.md`, `lib/drive/drive_api.h` |
| All constants (pins, speeds, voltage limit, battery cutoff) | `include/config.h` |
| Photos of both prototypes | `docs/report/img/2026-12-18_proto_*.jpg` (described in the wiring doc) |
| Full report with schematic and parts list | `docs/report/2026-12-18_Project_Report.pdf` (source `.html`; schematic script `docs/wiring/tools/schem.py`) |

## Pins of ESP-motor (do not change one without changing config.h, README, the wiring doc, schem.py and the report)

| XIAO | GPIO | Goes to |
|---|---|---|
| D0 | 1 | DC motor: 330 Ohm to the NPN base (low side, 10 kOhm C-E, flyback diode to the 5 V rail) |
| D1 | 2 | Mini VCC/11 (battery / 11, ADC) |
| D4, D5 | 5, 6 | Mini CS1, CS2 (planned, not wired) |
| D7 | 44 | Mini IN1 |
| D8 | 7 | Mini IN2 |
| D9 | 8 | Mini IN3 |
| D10 | 9 | Mini EN, 10 kOhm to GND |
| GND | - | Mini GND, battery minus (one common ground) |

Mini M1, M2, M3 go to the three motor wires (swap two to reverse). Mini 3.3V pin stays open (it is an output). D2 is a strapping pin, keep it free.

## Build, test, flash

Run PlatformIO as `python -m platformio` (or `pio`). Set `PYTHONIOENCODING=utf-8` and `PYTHONUTF8=1` first, or the upload hangs on Windows when output is redirected.

    python -m platformio test -e native                          # host tests (73 on 2026-12-18), needs gcc
    python -m platformio run -e motor -t upload --upload-port COMy   # ESP-motor firmware
    python -m platformio run -e leds  -t upload --upload-port COMx   # ESP-LEDs firmware
    python -m platformio run -e leds  -t uploadfs --upload-port COMx # phone page (data/), ESP-LEDs only

Find the ports by MAC with `python -m platformio device list`: ESP-motor SER=90:70:69:11:91:B4, ESP-LEDs SER=68:EE:8F:46:5E:74 (COM numbers differ per PC; on the Lab PC COM8 and COM10). After a page upload, reload the page on the phone (it caches the old one).

## Pitfalls already paid for

- SimpleFOC 2.4: in open loop `move()` only computes the set point; `loopFOC()` writes the phase voltages. Call both every pass (and `initFOC()` once). With `move()` alone EN is high and the motor has no torque. The library is pinned to `~2.4.0`.
- Never call `Serial.setTxTimeoutMs(0)`: the loop hangs when the USB port is closed.
- Opening a COM port with pyserial can reset or disturb the XIAO (native USB). Open with `dtr=False, rts=False` to read the log, and do not read the ports while someone tests from the phone.
- If the board is unplugged during an upload the app is half written: reflash; if the port does not appear, hold BOOT while plugging in.
- `uploadfs` can fail with "The chip stopped responding" on some PCs: see README for the esptool fallback.
- The images `SimpleFOC.png` and `SimpleFOC_connections.png` in the shared folder show the Mini v1.1 (DRV8313), not the v2.3 used here.

## Current values (include/config.h)

BLDC: 7 pole pairs, voltage limit 3 V, 100 % = 80 rad/s (about 760 rpm, reached without load), ramp 0 to 100 % in 1 s, PWM 20 kHz. Battery 2S LiPo 7.4 V: both motors stop below 6.4 V for 2 s, resume above 6.8 V. Links: phone watchdog 2 s, ESP-NOW timeout 500 ms.

## Working rules

- The git repository (GitLab, ESP32_hat) is the master. The OneDrive folder "Pascal Seitter's files - Doktorhut/Jhonattan-reports" holds a copy for reading; changes made there are not synced back.
- Documentation and code in English.
- Say what was tested on hardware and what was only compiled.
