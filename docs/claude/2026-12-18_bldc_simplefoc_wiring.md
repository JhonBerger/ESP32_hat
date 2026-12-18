# BLDC drive on ESP-motor: wiring and bench plan (2026-12-18)

Status: V = verified from a source, ? = not found / not verified, ! = conflict or risk.
Firmware for the BLDC drive is planned, not written. The DC drive (PWM on D0) works.

## Purpose

ESP-motor (Seeed XIAO ESP32S3) drives two motors from the same battery (2S LiPo, 6.0-8.4 V, about 7 V):

- Prototype 1, brushed DC motor: PN2222A low-side switch, PWM 20 kHz on D0. Works.
- Prototype 2, gimbal motor DYS BGM2208-70 on a SimpleFOC Mini v2.3 (DRV8316), no encoder. Wiring below, firmware planned.

The AS5600 encoder and the HT2205 motor are dropped (2026-12-18, no time for an encoder).

## Pin table of ESP-motor

| XIAO pin | GPIO | Net | Goes to |
|---|---|---|---|
| D0 | 1 | DC_PWM | 1 kOhm to the PN2222A base (DC motor), unchanged |
| D1 | 2 | IN1 | Mini IN1 |
| D3 | 4 | IN2 | Mini IN2 |
| D8 | 7 | IN3 | Mini IN3 |
| D9 | 8 | EN | Mini EN, plus 10 kOhm from EN to GND so the driver stays off while the ESP boots |
| D4 | 5 | CS1 | Mini CS1 (ADC1) |
| D5 | 6 | CS2 | Mini CS2 (ADC1) |
| D10 | 9 | VBAT_SENSE | Mini VCC/11 (ADC1) |
| D2 | 3 | free | strapping pin, keep free |
| D6, D7 | 43, 44 | free | UART0, no ADC |
| GND | - | GND | Mini GND (both pins), battery minus, DC motor emitter: one common ground at the battery minus |
| - | 21 | user LED | link alive |

CS3 stays open (two phases are enough for low-side sensing in SimpleFOC). The Mini 3.3V pin stays open: it is an output (20 mA max), never connect it to the XIAO.
Power: battery plus to the Mini + terminal and to the DC motor plus. A 220 uF electrolytic capacitor (16 V or more) sits across the Mini + and - terminals, close to the board. M1, M2, M3 go to the three motor wires in any order (swapping two wires reverses the direction, it can also be set in code). The supply of the XIAO stays as in the schematic (regulator and diode), nothing new.

DC branch: motor plus to battery plus, motor minus to the PN2222A collector, emitter to GND, flyback diode 1N5819 across the motor (cathode at motor plus), 1 kOhm from D0 to the base.

## Wiring steps (battery disconnected the whole time)

1. Switch SW1 off and unplug the LiPo.
2. Connect GND first: XIAO GND, Mini GND (both pins), battery minus, DC motor emitter, all at one point.
3. Solder the 10 kOhm from EN to GND at the Mini header, then the wire D9 to EN.
4. Connect D1, D3, D8 to IN1, IN2, IN3.
5. Connect D4, D5 to CS1, CS2 and D10 to VCC/11. Leave CS3 and 3.3V open.
6. Connect the three motor wires to M1, M2, M3.
7. Connect the 220 uF capacitor across the Mini + and - terminals (check the polarity of the stripe).
8. Check battery polarity with a multimeter, then connect battery plus to the Mini + terminal and to the DC motor branch.

## First bench test

1. Motor wires connected, firmware not flashed (or the DC firmware, which leaves EN low). Power the Mini from the LiPo or a bench supply set to 7 V, current limit 0.5 A.
2. EN is low (pull-down). Measure the voltage at the Mini + terminal, at VCC/11 (expect supply / 11, so 0.64 V at 7 V) and at the 3.3V pin (expect 3.3 V). Note the supply current: it should be a few mA.
3. Turn the motor shaft by hand: it should feel the cogging, nothing else.
4. Measure the resistance between two motor wires (expect about 13.5 Ohm, so about 6.7 Ohm per phase).
5. Only then flash the BLDC firmware (open loop, voltage_limit 2 V) and watch the supply current and the motor temperature.

## Facts and sources

Motor DYS BGM2208-70 (http://www.dys.hk/product/BGM2208-70.html, http://www.myrcmart.com/rcx-bgm2208-70t-gimbal-brushless-motor-long-shaft-go-pro-cchd-p-6326.html)
- V 12N14P: 14 magnets = 7 pole pairs, 70 turns of 0.15 mm wire, 28 x 26 mm, shaft 3.17 mm, 40 g, rated 5 V 0.45 A.
- V Ri 13.5 Ohm (resellers give 13.3 or 15 Ohm).
- ? Probably measured between two wires, so about 6.7 Ohm per phase. Measure it.
- ? KV is not given.

SimpleFOC Mini v2.3 (https://docs.simplefoc.com/mini_v23_connect_hardware)
- V Header row 1: GND, GND, EN, IN3, IN2, IN1. Row 2: 3.3V, CS3, CS2, CS1, VCC/11.
- V 3.3V is an output, 20 mA max. VCC/11 is supply / 11 (47k/4.7k).
- V Current sense 150 mV/A, low side. Code: `LowsideCurrentSense(150.0f, CS1, CS2, CS3)`.
- ? EN pull resistor on the board: not stated in the docs.
- ! Supply: connect page says 8-35 V, main page https://docs.simplefoc.com/simplefocmini says 5-35 V. The chip DRV8316 is rated 4.5-35 V and takes 3.3 V logic (https://www.ti.com/product/DRV8316). 7 V should work, check on the bench.

SimpleFOC on ESP32-S3
- V MCPWM is the default driver and supports 3-PWM (https://docs.simplefoc.com/esp_mcu).
- V SimpleFOC 2.3.4 or newer needs arduino-esp32 3.x. Our pioarduino platform is 3.x.
- ? Low-side current sensing is documented for "ESP32 with MCPWM", not for LEDC (https://docs.simplefoc.com/low_side_current_sense). The S3 is not named: not verified.

## Encoderless control: two options

Option 1, open-loop velocity (`MotionControlType::velocity_openloop`).
`BLDCMotor motor(7, R_phase, KV)`, `motor.voltage_limit`, `motor.velocity_limit` (https://docs.simplefoc.com/velocity_openloop, https://docs.simplefoc.com/openloop_efficiency). The docs recommend a voltage limit of 3-10 V for gimbal motors. The ESP turns a voltage vector at the commanded speed and the rotor follows like a stepper motor. There is no position feedback. Current flows all the time, also at standstill, so the motor warms. If the load torque is too high the rotor slips and only vibrates; at a limited current this does no damage.

Option 2, sensorless flux observer MXLEMMING (https://github.com/simplefoc/Arduino-FOC-drivers/tree/master/src/encoders/MXLEMMING_observer).
Needs current sensing and R, L, KV and pole pairs. Its README says it is meant for cases where tracking at low speed and standstill does not matter.

Decision: option 1 first, because the car drives slowly. The current sense is wired anyway, so option 2 or a current read-out can be added later. Start with voltage_limit 2 V (about 0.3 A at 6.7 Ohm per phase), raise to 3-4 V if the torque is too low, and watch the motor temperature.

## Open points

- Mini supply at 7 V (5 V or 8 V minimum): bench test, step 2 above.
- EN pull resistor on the Mini: measure EN to GND with the board unpowered.
- Low-side current sensing on the S3 with MCPWM: not verified.
- Motor KV and the real phase resistance: measure.
- Motor heat in open loop at standstill: measure the temperature after 5 min.
- How the phone selects the motor (one slider plus selector, or two sliders): see section 7 of the report.
