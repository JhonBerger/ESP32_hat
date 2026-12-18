# Drive integration (Pascal, 2026-12-18)

The drive runs on its own board, ESP-motor (PlatformIO env `motor`, `src/motor/main.cpp`). It reaches the drive only through `lib/drive/drive_api.h`. The phone page and the LED ring are on the other board, ESP-LEDs, which sends the commands by ESP-NOW (see `docs/claude/2026-12-18_how_the_boards_talk.md`).

## What exists

| File | Used when | What it does |
|---|---|---|
| `lib/drive/drive_motor.cpp` | env `motor` (`-DDRIVE_MOTOR`) | Both real drives. DC: LEDC PWM 20 kHz on D0, duty = speed in % / 100. BLDC: DYS BGM2208-70 on a SimpleFOC Mini (3PWM, MCPWM, `velocity_openloop`, no encoder) |
| `lib/drive/drive_stub.cpp` | default | Simulated drive, no motor needed |
| `src/leds/drive_remote.cpp` | env `leds` (`-DDRIVE_REMOTE`) | Forwards the calls to ESP-motor over ESP-NOW |

## The interface (`drive_api.h`)

    void drive_begin();
    void drive_update(uint32_t now_ms);   // called on every loop() pass, never blocks
    void drive_enable(bool on);           // false must stop the motor
    void drive_set_speed(float pct);      // 0..100 %, negative is clamped to 0
    void drive_select(uint8_t motor);     // MOTOR_DC or MOTOR_BLDC; a change sets the speed to 0
    DriveStatus drive_get_status();       // en, set, act, vbat (NAN if unknown), link, motor

Speed is a percentage and open loop. For the DC motor 100 % is 100 % duty. For the BLDC 100 % is `BLDC_MAX_RAD_S` (80 rad/s, about 760 rpm) at `BLDC_VOLTAGE_LIMIT` 3 V. The actual speed `act` ramps toward the set speed at `DRIVE_RAMP_PCT_PER_S` (0 to 100 % in 1 s); on a motor change it drops to 0 at once.

## drive_select and one motor at a time

The phone sends `{"t":"motor","sel":"dc|bldc"}` (decision Q145 = A). ESP-LEDs carries it in the `motor` field of the link frame. `drive_select()` stops the drive, and only the selected motor runs: the other one is written to 0 (DC duty 0, BLDC outputs off, EN low).

## BLDC details in `drive_motor.cpp`

- Pins: IN1 D7 (GPIO44), IN2 D8 (GPIO7), IN3 D9 (GPIO8), EN D10 (GPIO9, 10 kOhm to GND). VCC/11 of the Mini goes to D1 (GPIO2, ADC) and gives the battery voltage; CS1/CS2 are planned for D4/D5 and not wired.
- `driver.voltage_power_supply` follows the measured battery voltage (read every 200 ms), so the voltage-to-duty scaling stays right as the battery runs down.
- Battery protection: below `VBAT_CUTOFF_V` (6.4 V) for 2 s both motors stop; allowed again above `VBAT_RESUME_V` (6.8 V). Compiled and flashed, not tested with a low battery.
- Lesson of 2026-12-18: SimpleFOC 2.4.0 changed `FOCMotor::move()`. In open loop it only computes the set point, and `loopFOC()` writes the phase voltages. With `move()` alone EN was high and the command arrived, but the motor had no holding torque. The code calls `initFOC()` at start and `loopFOC()` plus `move()` on every pass, as the library example SimpleFOCMini/open_loop does. The library is pinned to `~2.4.0` in `platformio.ini`.

## Rules

- `drive_update()` must never block (no `delay()`, no long waits).
- `loop()` in `src/motor/main.cpp` handles the link timeout: with no command for `LINK_TIMEOUT_MS` (500 ms) it calls `drive_enable(false)` and sets speed 0. The phone watchdog (`WATCHDOG_MS`, 2 s) stays on ESP-LEDs.
- Pins: the ones in `README.md` and `docs/claude/2026-12-18_bldc_simplefoc_wiring.md`. GPIO21 (on-board user LED) is the link indicator, do not use it. D2 (GPIO3) is a strapping pin.
- No `Arduino.h` in the pure libraries under `lib/hat_core`; the drive may use it.

## Replacing the BLDC part

A closed-loop or sensorless FOC (for example the MXLEMMING observer, needs R, L, KV and current sensing) can replace the BLDC branch behind the same functions. Build and flash: `pio run -e motor -t upload --upload-port COMy`.
