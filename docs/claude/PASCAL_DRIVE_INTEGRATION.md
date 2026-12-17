# Drive integration for Pascal

The drive runs on its own board, ESP-motor (PlatformIO env `motor`, `src/motor/main.cpp`). It reaches the drive only through `lib/drive/drive_api.h`. By default `lib/drive/drive_stub.cpp` simulates a drive (ramp at 4 rad/s^2, no motor needed). The phone page and the LED ring are on the other board, ESP-LEDs, which sends the commands by ESP-NOW.

## What to implement

Create `lib/drive/drive_foc.cpp` with these five functions (unchanged):

    void drive_begin();                 // init driver, encoder (I2C), SimpleFOC
    void drive_update(uint32_t now_ms); // call motor.loopFOC(); motor.move(target);
    void drive_enable(bool on);         // driver enable pin
    void drive_set_speed(float rad_s);  // sign = direction
    DriveStatus drive_get_status();     // en, set, act (rad/s), vbat (NAN if unknown)

## Build

In `platformio.ini`, env `motor`: add `-DDRIVE_FOC` to `build_flags` (the stub is then not compiled) and SimpleFOC to `lib_deps`. Build and flash with `pio run -e motor -t upload --upload-port COMy`.

## Rules

- `drive_update()` runs on every `loop()` pass in `src/motor/main.cpp`. It must never block (no `delay()`, no long waits).
- The target speed is already clamped to +-`DRIVE_MAX_RAD_S` (`include/config.h`).
- `loop()` also handles the link timeout. If no command arrives from ESP-LEDs for `LINK_TIMEOUT_MS` (500 ms), it calls `drive_enable(false)` and sets speed 0. Disabling must stop the motor. The phone watchdog (`WATCHDOG_MS`, 2 s) stays on ESP-LEDs.
- Pins: use the ones in the wiring diagram (`docs/wiring/`) and the ESP-motor table in `README.md`. The LED ring data pin is on the other board and does not conflict.
- GPIO21 (on-board user LED) is used for the link indicator. Do not use it.
- No `Arduino.h` in the pure libraries under `lib/hat_core`; the drive may use it.
