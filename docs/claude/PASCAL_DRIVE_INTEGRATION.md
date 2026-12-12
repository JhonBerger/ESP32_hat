# Drive integration for Pascal

The hat firmware talks to the drive only through `lib/drive/drive_api.h`. By default `lib/drive/drive_stub.cpp` simulates a drive (ramp at 4 rad/s^2, no motor needed).

## What to implement

Create `lib/drive/drive_foc.cpp` with these five functions:

    void drive_begin();                 // init driver, encoder (I2C), SimpleFOC
    void drive_update(uint32_t now_ms); // call motor.loopFOC(); motor.move(target);
    void drive_enable(bool on);         // driver enable pin
    void drive_set_speed(float rad_s);  // sign = direction
    DriveStatus drive_get_status();     // en, set, act (rad/s), vbat (NAN if unknown)

## Rules

- Build with `build_flags = -DDRIVE_FOC` in an extra environment (the stub is then not compiled).
- `drive_update()` runs on every `loop()` pass on core 1. It must never block (no `delay()`, no long waits).
- The target speed is already clamped to +-`DRIVE_MAX_RAD_S` (`include/config.h`).
- The firmware calls `drive_enable(false)` and speed 0 when the phone connection is lost for `WATCHDOG_MS` (2 s). Disabling must stop the motor.
- Pins: use the ones in the wiring diagram (`docs/wiring/`). Do not use the LED data pin (`LED_PIN`).
- No `Arduino.h` in the pure libraries under `lib/hat_core`; the drive may use it.
