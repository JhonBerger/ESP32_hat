# Niklas PhD hat

A PhD hat for Niklas Monzen with an LED ring and a small magnet toy car on the hat. Two Seeed XIAO ESP32S3 boards share the work:

- ESP-LEDs (PlatformIO env `leds`, `src/leds/`) opens the WiFi network, serves the phone page, drives the LED ring and forwards the drive commands to ESP-motor by ESP-NOW. It runs from the power bank (VARTA 20000, USB-A), so it never sleeps: the power bank switches off at low load.
- ESP-motor (env `motor`, `src/motor/main.cpp`) receives the commands and runs the motor drives (DC and BLDC both work). It has no access point.

- WiFi: `ESP-NM`, password `NiklasPhD2026`, channel 1
- Phone page: `http://192.168.4.1` (also `http://hat.local`). Most phones open it from the WiFi sign-in popup.

This file is for Pascal Seitter (drive, FOC) and Bernd (LED ring hardware). Design and plan are in `docs/claude/`, the parts list, schematic and block diagram are in `docs/report/2026-12-18_Project_Report.pdf`. The Berndole-LED hardware docs (README in German) are in Pascal's OneDrive folder "Doktorhut/Berndole-LED".

## Status

ESP-LEDs was flashed and checked on 2026-12-17 (Lab PC, COM10): the serial log shows "AP ESP-NM 192.168.4.1 up" and "ESP-NOW link up, channel 1". The phone test of the earlier single-board version passed on 2026-12-12 (Jhonattan). 73 host tests pass (2026-12-18).

Env `motor` (`-DDRIVE_MOTOR`, `lib/drive/drive_motor.cpp`) drives either the brushed DC motor (PWM on D0 / GPIO1, 20 kHz, NPN low side; works, Jhonattan 2026-12-18) or the BLDC DYS BGM2208-70 through the SimpleFOC Mini (open-loop velocity, no encoder, voltage limit `BLDC_VOLTAGE_LIMIT` 3 V, 100 % = `BLDC_MAX_RAD_S` 80 rad/s, about 760 rpm). The phone selects the motor (decision Q145 = A: one slider, one motor at a time). The actual speed ramps at `DRIVE_RAMP_PCT_PER_S` (0 to 100 % in 1 s). Flashed 2026-12-18: boot log shows DC PWM ok, BLDC driver and motor init ok, link up. Bench result 2026-12-18: both motors run from the phone (selector DC/BLDC). The user drove the slider to 100 % (80 rad/s, no load) without the motor losing step; with the arm and car it may slip earlier. 2 V was too weak, so the limit is 3 V. SimpleFOC 2.4.0 needs `loopFOC()` next to `move()` (library pinned to `~2.4.0`). Battery protection: below `VBAT_CUTOFF_V` 6.4 V for 2 s both motors stop, allowed again above 6.8 V, the page shows "Battery x.x V LOW: motors off, charge the battery" (compiled and flashed, not tested with a low battery). Without a drive flag the stub simulates the drive.

Second prototype on the same ESP-motor: the gimbal motor DYS BGM2208-70 on a SimpleFOC Mini v2.3 (confirmed), without encoder. The wiring is in the pin table below and in `docs/claude/2026-12-18_bldc_simplefoc_wiring.md` (with the bench log of 2026-12-18). The battery is the 2S LiPo (7.6 V on the multimeter, 7.41-7.45 V read by ESP-motor through VCC/11, about 2 % low). Not tested yet: the BLDC at 6.4 V and the cutoff, the BLDC with arm and car, motor temperature at 3 V over minutes.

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
| phone to hat | `{"t":"motor","sel":"dc\|bldc"}` | selects the motor; a change stops the drive (`en` false, speed 0, turbo ended). Status: `drive.motor` |
| phone to hat | `{"t":"stop"}` | `en` false, speed 0 |
| phone to hat | `{"t":"turbo"}` | speed x `TURBO_FACTOR` (2, capped at 100 %) for `TURBO_MS` (3 s) with a comet on the ring; ignored while the drive is off, a new press restarts the 3 s, stop, drive off and the watchdog end it |
| phone to hat | `{"t":"config","chase_rev":true\|false}` | Chase runs against the drive direction; saved in NVS on ESP-LEDs (survives power-off), page: section Settings |
| phone to hat | `{"t":"ping"}` | keeps the watchdog alive |
| hat to phone | `{"t":"status","light":{"mode","color","bri","speed"},"pixels":[...],"drive":{"en","set","act","vbat","link"},"turbo":bool,"config":{"chase_rev"},"clients":n}` | every `STATUS_MS` and on connect; `pixels` only on connect and after a pixel change |

In the status, `en` and `set` are what the phone asked for. `act` and `vbat` come from ESP-motor and are 0 and null while the link is down. `link` is true while ESP-motor answers; when it is false the page shows "Motor not connected" instead of the battery text.

If no frame arrives from the phone for `WATCHDOG_MS` (2 s), ESP-LEDs disables the drive. The turbo logic also stays on ESP-LEDs.

### ESP-NOW link (ESP-LEDs and ESP-motor)

ESP-NOW is used instead of Bluetooth because it runs on the same radio and channel as the access point, needs no pairing, has about 1 ms latency and takes little code. BLE next to the AP would share air time and need a pairing step.

Both boards use WiFi channel 1 (`LINK_CHANNEL`). ESP-motor runs in station mode without connecting, with power save off. Frames are broadcast, one fixed-size binary `LinkFrame` (`lib/link/link_msg.h`): magic `0x4D4E5448`, version 4, type, sequence number, `en`, `motor` (0 DC, 1 BLDC), `set_pct`, `act_pct`, `vbat` (speed in percent, `act_pct` is the duty applied by ESP-motor). Frames with a wrong length, magic, version or type are dropped.

| Frame | From | When |
|---|---|---|
| `LINK_CMD` | ESP-LEDs | every `LINK_PERIOD_MS` (100 ms) and on every change, at most every `LINK_MIN_GAP_MS` (20 ms) |
| `LINK_STATUS` | ESP-motor | every `STATUS_MS` (200 ms): `en`, `set`, `act`, `vbat` |

If no command arrives for `LINK_TIMEOUT_MS` (500 ms), ESP-motor stops the drive. The on-board user LED of ESP-motor (GPIO21) is on while the link is alive. ESP-motor logs to serial every 2 s.

### ESP-motor and SimpleFOC Mini

No protocol, only signals. Three PWM signals (20 kHz, 0/3.3 V) on IN1-IN3, EN high = power stage on. Each duty sets the average phase voltage (duty x Vbat). SimpleFOC advances the electrical angle at speed x 7 pole pairs and writes three sines 120 degrees apart, centred at Vbat/2: duty_A = 0.5 + (3 V / 7.45 V) sin(theta), about 50 % +- 40 %. Example: 30 rad/s mechanical is 210 rad/s electrical, about 33 Hz. Back from the Mini, analog: VCC/11 (battery / 11, read every 200 ms for the page, the duty scaling and the cutoff) and CS1/CS2 (150 mV/A, not wired yet). Details with a block diagram: report, section 6, and `docs/claude/2026-12-18_how_the_boards_talk.md`.

## Pins

ESP-LEDs (Seeed XIAO ESP32S3):

| Pin | GPIO | Function |
|---|---|---|
| D1 | 2 | LED ring data, through two inverters of a SN74HCT14N (non-inverting overall) and 330 Ohm to DIN |

The ring has 38 WS2812B (`LED_COUNT`) with a 900 mA limit (`LED_MAX_MA`).

ESP-motor (Seeed XIAO ESP32S3), state of 2026-12-18 (D1 wired; D4, D5 planned, not wired):

| Pin | GPIO | Function |
|---|---|---|
| D0 | 1 | DC motor PWM, 330 Ohm (Rb) to the base of the PN2222A |
| D1 | 2 | supply voltage (pin VCC/11 of the driver, ADC1; 0.67 V at 7.4 V, 0.76 V at 8.4 V), wired 2026-12-18 |
| D7 | 44 | BLDC IN1 (UART0 RX, free because the log runs over USB) |
| D8 | 7 | BLDC IN2 |
| D9 | 8 | BLDC IN3 |
| D10 | 9 | driver enable (EN), with 10 kOhm to GND |
| D4 | 5 | current sense CS1 (ADC1), planned, not wired |
| D5 | 6 | current sense CS2 (ADC1), planned, not wired |
| - | 21 | on-board user LED, link alive |

Free: D2 (GPIO3, strapping pin), D3 (GPIO4), D6 (GPIO43, UART0 TX). D7..D10 sit next to GND and 3V3 on one side of the XIAO, in the same order as the Mini header GND, GND, EN, IN3, IN2, IN1, so the jumpers run side by side (skip the 3V3 pin). The old order came from the encoder plan (I2C on D4/D5).

DC motor circuit (built, works): the final supply is the 2S LiPo BAT2 (7.4 V nominal, 6.0 V empty, 8.4 V full) behind the switch SW1, net VBAT; the 9 V mains adapter used so far is only for the bench. VBAT feeds U5, the ELEGOO breadboard power module (MB102 type, linear 5 V regulator, confirmed by Jhonattan 2026-12-18), to 5 V (linear: about 1.1 V dropout, so 5 V down to about 6.4 V of the battery; option: DC motor directly on VBAT with the duty capped at 5/7.4 = 68 %). The 5 V output is the DC link of the DC motor only. The motor sits between VCC_DC and the collector of the PN2222A, emitter to GND, 10 kOhm across collector and emitter, flyback diode 1N5819 with the cathode at VCC_DC and the anode at the collector (transistor and diode types to confirm). The GND of ESP-motor is on the minus pin of the battery. The SimpleFOC Mini sits on VBAT before the converter (6.0-8.4 V, to verify on the bench), with a 220 uF capacitor across its + and - terminals. ESP-motor itself, final design without USB (proposal): Pololu D24V5F5 (U3) from VBAT, VOUT through the Schottky diode D1 1N5817 to the XIAO 5V pin; on the bench USB-C. Speed and torque of the BLDC from 7.4 V: report, section 11. How the boards talk: report, section 6. The pin drawing of the XIAO (bottom view, with the BAT pads) is `docs/report/img/xiao_esp32s3_pinout_bottom.png`; from the top the two pin rows swap sides.

D2 (GPIO3) is a strapping pin and stays unused; D6 and D7 are free (UART0). CS3 of the driver and its 3.3V pin stay open. Constants are in `include/config.h`, hardware notes in `docs/claude/2026-12-12_hardware_facts.md`.

## Where Pascal plugs in the drive

The ESP-motor firmware reaches the drive only through `lib/drive/drive_api.h`. `lib/drive/drive_motor.cpp` (env `motor`, `-DDRIVE_MOTOR`) holds both drives: the DC drive on D0 (LEDC) and the BLDC with SimpleFOC (`BLDCMotor(7)`, `velocity_openloop`, MCPWM on D7, D8, D9, EN on D10; the driver supply follows the VCC/11 reading). `drive_select()` picks the motor; `lib/drive/drive_stub.cpp` simulates both. A closed-loop or sensorless FOC can replace the BLDC part behind the same functions. The rules (no blocking in `drive_update`, `drive_enable(false)` must stop the motor) are in `docs/claude/PASCAL_DRIVE_INTEGRATION.md`. 

## To confirm

- Supply: SimpleFOC Mini minimum is 5 V on GitHub, Makerfabs and the main docs page but 8 V on the v2.3 connect page. The Mini works at 7.4-7.6 V, so the 8 V is not strict in practice. Behaviour near 6.4 V and the battery cutoff are untested.
- Motor BGM2208-70: 7 pole pairs and 13.5 Ohm between two wires (about 6.7 Ohm per phase, not verified). KV unknown, to measure.
- Arm radius is unknown. 80 rad/s with r = 0.10 m would be 8 m/s, so on the hat the slider will be used in its lower part.
- CS1/CS2 wiring to D4/D5 (the 5-hole row has no pins).
- EN pull resistor on the Mini is not in the docs. The 10 kOhm to GND is added.
- Low-side current sensing with MCPWM on the ESP32-S3 is not verified.
- Motor heat in open loop at 3 V over minutes.
- Converter U5 model and input range.
