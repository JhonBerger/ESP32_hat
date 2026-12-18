# BLDC drive on ESP-motor: wiring and bench plan (2026-12-18)

Status: V = verified from a source, ? = not found / not verified, ! = conflict or risk.
Both drives work from the phone (bench, 2026-12-18): DC on D0, BLDC through the SimpleFOC Mini (firmware `lib/drive/drive_motor.cpp`, open-loop velocity). See the bench log at the end.

## Purpose

ESP-motor (Seeed XIAO ESP32S3) drives two motors from the same 7.4 V battery BAT2 (LiPo 2S Gens ace, 6.0 V empty, 8.4 V full, switch SW1; net VBAT). History: the 9 V mains adapter is only for the bench.

- Prototype 1, brushed DC motor: PN2222A low-side switch, PWM 20 kHz on D0, on a 5 V DC link from U5, the ELEGOO breadboard power module (MB102 type, linear 5 V regulator, confirmed by Jhonattan 2026-12-18). Works (built with the 9 V bench adapter).
- Prototype 2, gimbal motor DYS BGM2208-70 on a SimpleFOC Mini v2.3 (DRV8316), no encoder. Wiring below, firmware written and running (bench log at the end).

The AS5600 encoder and the HT2205 motor are dropped (2026-12-18, no time for an encoder).

## Pin table of ESP-motor

| XIAO pin | GPIO | Net | Goes to |
|---|---|---|---|
| D0 | 1 | DC_PWM | 330 Ohm (Rb) to the PN2222A base (DC motor), unchanged |
| D1 | 2 | VBAT_SENSE | Mini VCC/11 (ADC1), wired 2026-12-18 |
| D7 | 44 | IN1 | Mini IN1 (UART0 RX, free because the log runs over USB) |
| D8 | 7 | IN2 | Mini IN2 |
| D9 | 8 | IN3 | Mini IN3 |
| D10 | 9 | EN | Mini EN, plus 10 kOhm from EN to GND so the driver stays off while the ESP boots |
| D4 | 5 | CS1 | Mini CS1 (ADC1), planned, not wired |
| D5 | 6 | CS2 | Mini CS2 (ADC1), planned, not wired |
| D2 | 3 | free | strapping pin, keep free |
| D3 | 4 | free | |
| D6 | 43 | free | UART0 TX |

D7..D10 sit next to GND and 3V3 on one side of the XIAO, in the same order as the Mini header GND, GND, EN, IN3, IN2, IN1, so the jumpers run side by side (skip the 3V3 pin). The old order came from the encoder plan (I2C on D4/D5).

| GND | - | GND | Mini GND (both pins), minus of BAT2, DC motor emitter: one common ground at the battery minus |
| - | 21 | user LED | link alive |

CS3 stays open (two phases are enough for low-side sensing in SimpleFOC). The Mini 3.3V pin stays open: it is an output (20 mA max), never connect it to the XIAO.
Power (proposal): VBAT (BAT2 plus behind SW1) goes to the Mini + terminal, to the input of the converter U5 (7.4 V to 5 V; the 5 V output VCC_DC feeds the DC motor only) and to the input of U3. A 220 uF electrolytic capacitor (16 V or more) sits across the Mini + and - terminals, close to the board. M1, M2, M3 go to the three motor wires in any order (swapping two wires reverses the direction, it can also be set in code).
ESP-motor supply in the final design (no USB), proposal: Pololu D24V5F5 (U3, already bought) from VBAT, VOUT through the Schottky diode D1 1N5817 (anode at U3) to the XIAO 5V pin. D24V5F5 needs VIN of 5.1 V or more, fine down to 6.0 V. On the bench the board runs from USB-C.
Mini supply: 6.0 to 8.4 V from the battery. The v2.3 page says 8-35 V, the main page 5-35 V, the DRV8316 4.5-35 V. The Mini works at 7.4-7.6 V, so the 8 V is not strict in practice; near 6.4 V it is untested. VCC/11 at 7.4 V = 0.67 V (8.4 V -> 0.76 V).
Converter U5 = ELEGOO breadboard power module (MB102 type, linear 5 V regulator, confirmed by Jhonattan 2026-12-18). Linear regulator (typically AMS1117-5.0, not verified): about 1.1 V dropout, so 5 V down to about 6.4 V of the battery (the cutoff), about 1.2 W of heat at 0.5 A from 7.4 V. Option: DC motor directly on VBAT with the duty capped at 5/7.4 = 68 %, then U5 is not needed.

DC branch (built, works): motor plus to VCC_DC (5 V), motor minus to the PN2222A collector, emitter to GND, 10 kOhm across collector and emitter, flyback diode 1N5819 across the motor (cathode at VCC_DC, anode at the collector), 330 Ohm from D0 to the base (base current (3.3 - 0.7) V / 330 Ohm = 7.9 mA). Types of transistor and diode to confirm.

## Jumper colours on the bench (Jhonattan, 2026-12-18)

| Colour | Mini v2.3 | Other end |
|---|---|---|
| red | M1 | motor wire 1 |
| green | M2 | motor wire 2 |
| blue | M3 | motor wire 3 |
| black | GND | ESP-motor GND |
| white | EN | ESP-motor D10 (10 kOhm to GND) |
| orange | IN3 | ESP-motor D9 |
| yellow | IN2 | ESP-motor D8 |
| purple | IN1 | ESP-motor D7 |

Only the 6-pin row (GND, GND, EN, IN3, IN2, IN1) is soldered. The 5-hole row (3.3V, CS3, CS2, CS1, VCC/11) has no pins. VCC/11 is wired to D1 (colour not recorded). CS1 and CS2 are planned for D4 and D5 and not wired. The board is a SimpleFOC Mini v2.3 (confirmed by the user).

## Wiring steps (battery disconnected the whole time)

1. Disconnect the battery (SW1 open, connector out).
2. Connect GND first: XIAO GND, Mini GND (both pins), converter GND, minus of the battery, DC motor emitter, all at one point.
3. Solder the 10 kOhm from EN to GND at the Mini header, then the wire D10 to EN.
4. Connect D7, D8, D9 to IN1, IN2, IN3 (D7..D10 and the Mini row run side by side).
5. Connect D4, D5 to CS1, CS2 and D1 to VCC/11. Leave CS3 and 3.3V open.
6. Connect the three motor wires to M1, M2, M3.
7. Connect the 220 uF capacitor across the Mini + and - terminals (check the polarity of the stripe).
8. Check the polarity of the battery with a multimeter, then connect its plus (through SW1) to the Mini + terminal, to the converter input and to U3.

## First bench test

1. Motor wires connected, firmware not flashed (or the DC firmware, which leaves EN low). Power the Mini from a bench supply set to 7.4 V (then 6.0 V), current limit 0.5 A.
2. EN is low (pull-down). Measure the voltage at the Mini + terminal, at VCC/11 (expect supply / 11, so 0.67 V at 7.4 V) and at the 3.3V pin (expect 3.3 V). Note the supply current: it should be a few mA.
3. Turn the motor shaft by hand: it should feel the cogging, nothing else.
4. Measure the resistance between two motor wires (expect about 13.5 Ohm, so about 6.7 Ohm per phase).
5. Only then flash the BLDC firmware (open loop, `voltage_limit` now 3 V) and watch the supply current and the motor temperature.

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
- ! Supply: connect page says 8-35 V, main page https://docs.simplefoc.com/simplefocmini says 5-35 V. The chip DRV8316 is rated 4.5-35 V and takes 3.3 V logic (https://www.ti.com/product/DRV8316). The battery gives 6.0-8.4 V: below the 8 V of the v2.3 page at the empty end. Mini on VBAT before the converter is a proposal, check on the bench at 6.0 V.

SimpleFOC on ESP32-S3
- V MCPWM is the default driver and supports 3-PWM (https://docs.simplefoc.com/esp_mcu).
- V SimpleFOC 2.3.4 or newer needs arduino-esp32 3.x. Our pioarduino platform is 3.x.
- ? Low-side current sensing is documented for "ESP32 with MCPWM", not for LEDC (https://docs.simplefoc.com/low_side_current_sense). The S3 is not named: not verified.

## Encoderless control: two options

Option 1, open-loop velocity (`MotionControlType::velocity_openloop`).
`BLDCMotor motor(7, R_phase, KV)`, `motor.voltage_limit`, `motor.velocity_limit` (https://docs.simplefoc.com/velocity_openloop, https://docs.simplefoc.com/openloop_efficiency). The docs recommend a voltage limit of 3-10 V for gimbal motors. The ESP turns a voltage vector at the commanded speed and the rotor follows like a stepper motor. There is no position feedback. Current flows all the time, also at standstill, so the motor warms. If the load torque is too high the rotor slips and only vibrates; at a limited current this does no damage.

Option 2, sensorless flux observer MXLEMMING (https://github.com/simplefoc/Arduino-FOC-drivers/tree/master/src/encoders/MXLEMMING_observer).
Needs current sensing and R, L, KV and pole pairs. Its README says it is meant for cases where tracking at low speed and standstill does not matter.

Decision: option 1 first, because the car drives slowly. The current sense is wired anyway, so option 2 or a current read-out can be added later. The bench started with 2 V (about 0.3 A at 6.7 Ohm per phase), which was too weak. `BLDC_VOLTAGE_LIMIT` is now 3 V. Watch the motor temperature.

## Speed and torque of the BLDC from the 7.4 V battery (estimate, KV not verified)

- Largest phase voltage amplitude with SinePWM: Uq_max = Vbat / 2 = 3.7 V nominal, 3.0 V empty (6.0 V). Firmware `voltage_limit` is 3 V: it works over the whole usable battery range (SinePWM maximum 3.7 V at 7.4 V, 3.2 V at 6.4 V). Above 3 V there is more speed when the battery is full and slip when it is low.
- KV is not given by DYS. Estimate KV = 130 rpm/V by analogy with the T-Motor GB2208 (14.4 Ohm, KV 128; ours 13.5 Ohm). Measure it: spin the motor by hand and read the phase voltage on the scope.
- Back-EMF per mechanical rad/s: line-to-line peak 1 / (KV * 2 pi / 60) = 0.0735 V s/rad; phase peak ke = 0.0735 / sqrt(3) = 0.0424 V s/rad.
- Phase current amplitude i = (Uq - ke * w) / R_ph with R_ph = 6.7 Ohm (inductance neglected, w * L is small at these speeds).
- Torque T = 1.5 * ke * i = 0.064 N m/A * i. At standstill: 2 V -> 0.30 A -> 19 mN m (about 190 g cm); 3.0 V -> 0.45 A -> 28 mN m; 3.7 V -> 0.55 A -> 35 mN m.
- Torque falls linearly: T(w) = T0 * (1 - w / w0), w0 = Uq / ke: 2 V -> 47 rad/s (450 rpm); 3.0 V -> 71 rad/s (firmware value); 3.7 V -> 87 rad/s. Half the standstill torque is left at about 23 rad/s (2 V) and 35 rad/s (3.0 V).
- Measured 2026-12-18: 80 rad/s reached without load at 3 V, above the 71 rad/s of the estimate (the estimated KV is probably too low).
- In open loop the rotor follows only while the load torque stays below T(w); above it the motor slips and vibrates.
- Car speed v = w * r_arm. Arm radius not known. Example r = 0.10 m: 80 rad/s would be 8 m/s, far more than the car can follow. Firmware has 100 % = 80 rad/s (`BLDC_MAX_RAD_S` in `config.h`), so on the hat the slider will be used in its lower part. The arm radius is still unknown.
- Battery current at 3 V (estimate): copper loss 1.5 * i^2 * R_ph = 1.5 * 0.45^2 * 6.7 = 2.0 W, about 0.27 A from 7.4 V. 300 mAh lasts about 1 h for the BLDC alone (without ESP-motor and DC motor).

## Open points

- Arm radius (sets the car speed).
- Measure KV (spin the motor by hand, read the phase voltage on the scope).
- Test at 6.4 V and the battery cutoff (6.4 V for 2 s, resume above 6.8 V): compiled and flashed, not tested with a low battery.
- CS1 and CS2 wiring to D4, D5 (the 5-hole row has no pins). Low-side current sensing on the S3 with MCPWM is not verified.
- Converter U5 model and input range (down to 6.0 V), or DC motor on VBAT with the duty capped at 68 %. Models of the transistor and the diode: to confirm.
- Motor temperature at 3 V over several minutes (open loop, current flows at standstill).
- ESP-motor supply: U3 + D1 from VBAT is a proposal; USB-C on the bench.
- EN pull resistor on the Mini: measure EN to GND with the board unpowered (EN high = on is confirmed).
- Pinout picture of the XIAO: `docs/report/img/xiao_esp32s3_pinout_bottom.png` is the bottom view (BAT pads); from the top the two pin rows swap sides.

Solved on 2026-12-18: Mini basic operation at 7.4-7.6 V, BLDC firmware written, VCC/11 wired.

## Bench log 2026-12-18

1. The user confirms the driver is a SimpleFOC Mini v2.3 (6-pin row GND, GND, EN, IN3, IN2, IN1 soldered; 5-hole row 3.3V, CS3, CS2, CS1, VCC/11 without pins). Jumpers as in the colour table.
2. Pins: IN1 D7, IN2 D8, IN3 D9, EN D10 (10 kOhm to GND). The DC motor runs from the phone through ESP-motor.
3. BLDC firmware flashed. First try with `move()` only: EN high, command arrives, no holding torque. Cause: SimpleFOC 2.4.0 (installed by `^2.3.4`) changed `FOCMotor::move()`; in open loop it only computes the set point and `loopFOC()` writes the phase voltages. Fix: `loopFOC()` + `move()` every pass, `initFOC()` at start (as the library example SimpleFOCMini/open_loop), library pinned to `~2.4.0`.
4. The motor turns at 2 V, too weak and too slow. `BLDC_VOLTAGE_LIMIT` goes to 3 V and `BLDC_MAX_RAD_S` is raised.
5. Battery 7.6 V on the multimeter. VCC/11 wired to D1: ESP-motor reads 7.41-7.45 V (about 2 % low: ADC and divider tolerance). `driver.voltage_power_supply` follows this reading.
6. The user drives the slider to 100 % = 80 rad/s (about 760 rpm), no load, without the motor losing step. Ramp 0 to 100 % in 1 s.
7. Battery protection added: below `VBAT_CUTOFF_V` 6.4 V for 2 s both motors stop, allowed again above 6.8 V; the page shows "Battery x.x V LOW: motors off, charge the battery". Compiled and flashed, not tested with a low battery.
8. Both motors run from the phone; the selector DC/BLDC picks one at a time (Q145 = A).

## Photos of the prototypes (2026-12-18)

- `docs/report/img/2026-12-18_proto_esp_motor_bldc.jpg`: ESP-motor (right, USB-C), SimpleFOC Mini v2.3 (centre, 2S LiPo on the blue terminal, jumpers black GND, white EN, orange IN3, yellow IN2, purple IN1), motor BGM2208-70 (left, red/green/blue = M1/M2/M3). A resistor in one jumper near ESP-motor is the 10 kOhm EN pull-down (confirmed).
- `docs/report/img/2026-12-18_proto_esp_leds_dc_motor.jpg`: ESP-LEDs on Bernd's control box with the LED strip (right); DC motor prototype (left): ELEGOO breadboard power module (9 V adapter in, 5 V out; confirmed), small breadboard with NPN, 330 Ohm, 10 kOhm, flyback diode, brushed DC motor. PWM from ESP-motor D0.
- Originals (4096 x 2304) in the shared OneDrive folder Jhonattan-reports.
