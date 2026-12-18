# Hardware facts (collected 2026-12-12)

Status: V = verified from a source, ? = not found / not verified, ! = conflict or risk.

## controller Seeed XIAO ESP32S3
- V Pin map D0=GPIO1, D1=2, D2=3, D3=4, D4=5, D5=6, D6=43, D7=44, D8=7, D9=8, D10=9 (Seeed wiki).
- V Strapping pins: GPIO0, GPIO3 (D2), GPIO45, GPIO46. Avoid D2.
- V 3V3 pin: output of the on-board regulator, up to 700 mA (Seeed wiki).
- ! 5V pin = USB VBUS. Seeed: an external 5 V source on this pin needs a diode (anode at source, cathode at 5V pin). ESP-motor supply in the final design (proposal, 2026-12-18): U3 D24V5F5 from VBAT through the diode D1 1N5817; on the bench USB-C.
- V Pin drawing (bottom view, with the BAT pads): docs/report/img/xiao_esp32s3_pinout_bottom.png. From the top the two pin rows swap sides: D0 is top left.
- ADC1 is on GPIO1..GPIO10 (ESP32-S3 datasheet, local PDF esp32-s3_datasheet.pdf).

## motor driver SimpleFOC Mini v2.3 (DRV8316)
Sources: https://docs.simplefoc.com/mini_v23_connect_hardware, https://github.com/simplefoc/SimpleFOCMini, https://www.makerfabs.com/simplefocmini.html
- V Header (11 pins, order as in the docs table): GND, GND, EN, IN3, IN2, IN1, 3.3V (output, max 20 mA, not an input), CS3, CS2, CS1, VCC/11. No nFAULT/nSLEEP/nRESET on v2.3. Physical left-right order ? (check on the board photo).
- V Motor terminals M1, M2, M3; power terminals + / -.
- ! Supply: "5-35 V" (GitHub, Makerfabs, docs main page) but "8-35 V" (docs v2.3 connect page). The chip DRV8316 is rated 4.5-35 V (https://www.ti.com/product/DRV8316). The battery BAT2 gives 6.0-8.4 V (nominal 7.4 V). V Bench 2026-12-18: the Mini v2.3 works at 7.4-7.6 V (multimeter 7.6 V), so the 8 V minimum is not strict in practice. ? Behaviour near 6.4 V is untested.
- V Peak 8 A; for motors with phase resistance > 1 Ohm (gimbal motors are fine). Continuous rating ?.
- V Current sense: 3x low side, CS1..CS3, 150 mV/A. CS1 and CS2 are planned for D4 and D5 (CS3 open), not wired yet (no pins on the 5-hole row), see docs/claude/2026-12-18_bldc_simplefoc_wiring.md.
- V VCC/11 pin: supply voltage / 11 (47k/4.7k divider). Use it for the supply voltage instead of an own divider: 7.4 V -> 0.67 V, 8.4 V -> 0.76 V. Wired to D1 on 2026-12-18: ESP-motor reads 7.41-7.45 V for 7.6 V on the multimeter (about 2 % low, ADC and divider tolerance).
- V SimpleFOC code: `BLDCDriver3PWM driver(IN1, IN2, IN3, EN);`. EN tied to 3.3 V = always enabled. V EN high = power stage on (bench 2026-12-18).
- V Board 24 x 25 mm, 4 x M2 holes (21 x 20 mm), holes on GND.
- V Version confirmed by the user on 2026-12-18: v2.3. Only the 6-pin row is soldered; jumper colours: red M1, green M2, blue M3, black GND, white EN, orange IN3, yellow IN2, purple IN1; VCC/11 to D1 (colour not recorded).
- V SimpleFOC 2.4.0 (installed by ^2.3.4) changed `move()`: in open loop it only computes the set point, `loopFOC()` writes the phase voltages. The library is pinned to ~2.4.0.
- ? Logic level (3.3 V assumed; DRV8316 inputs accept 3.3 V logic).

## voltage regulator Pololu D24V5F5 (5 V, 500 mA), not used now (2026-12-18)
Source: https://www.pololu.com/product/2843
- V Input 5.1-36 V, output 5 V up to 500 mA, quiescent 200 uA.
- V Pins SHDN, VIN, GND, VOUT. SHDN has a 100 kOhm pull-up to VIN: leave open = enabled.
- ! No reverse-voltage protection: the LiPo connector polarity must be right.
- ! The local file PO2851.pdf is the user's guide of the D24V50F5 (5 A version, pins EN/VIN/GND/GND/VOUT, with reverse protection), not of the ordered D24V5F5.

## motor HT2205 gimbal with encoder AS5600 (dropped 2026-12-18, no encoder)
- ? KV, pole pairs, phase resistance, rated voltage/current: AliExpress page gave no data. Typical gimbal 2204/2205 motors: 7 pole pairs, about 10 Ohm per phase (not verified for this motor).
- ? AS5600 board pinout and pull-ups: check on the delivered board (photo encoder.avif).

## battery LiPo 2S 7.4 V 300 mAh Gens ace, not used now (2026-12-18)
- ? C rating, size, weight: Amazon page did not load (503). Connector JST-SYP and balancer JST-XH (shopping list).
- 2S range: 6.0 V empty (3.0 V/cell, do not go below about 6.4 V), 8.4 V full.

## battery VARTA 20000 (power bank)
- ? Exact model, current per USB-A port, auto-off at low load.

## level shifter 74AHCT125, LED ring WS2812B
- V 74xx125 DIP-14 pinout: 1 1OE, 2 1A, 3 1Y, 4 2OE, 5 2A, 6 2Y, 7 GND, 8 3Y, 9 3A, 10 3OE, 11 4Y, 12 4A, 13 4OE, 14 VCC.
- ? LED count 36 (Bernd) or 38 (render).

## motor DYS BGM2208-70 (gimbal, replaces the HT2205 since 2026-12-18)
Sources: http://www.dys.hk/product/BGM2208-70.html, http://www.myrcmart.com/rcx-bgm2208-70t-gimbal-brushless-motor-long-shaft-go-pro-cchd-p-6326.html
- V 12N14P: 14 magnets = 7 pole pairs. 70 turns of 0.15 mm wire. 28 x 26 mm, shaft 3.17 mm, 40 g. Rated 5 V, 0.45 A.
- V Ri 13.5 Ohm (resellers give 13.3 or 15 Ohm).
- ? Probably measured between two wires, so about 6.7 Ohm per phase. Not verified.
- ? KV not given.
- Control without encoder: open-loop velocity of SimpleFOC, see docs/claude/2026-12-18_bldc_simplefoc_wiring.md.
- V Bench 2026-12-18: voltage limit 3 V (2 V was too weak), 80 rad/s (about 760 rpm) reached without load at 100 % without losing step. SinePWM maximum = Vbat/2: 3.7 V at 7.4 V, 3.2 V at 6.4 V.
- ? KV, motor temperature at 3 V over minutes, behaviour with arm and car.

## brushed DC motor circuit (works, 2026-12-18)
- V Supply (user, 2026-12-18): final design is the 7.4 V LiPo BAT2 (6.0-8.4 V) behind SW1, then U5 = ELEGOO breadboard power module (MB102 type, linear 5 V regulator, confirmed by Jhonattan 2026-12-18) to 5 V. Typical MB102 modules use an AMS1117-5.0 with about 1.1 V dropout and accept about 6.5-12 V on the barrel jack (not verified for this unit): 5 V holds down to about 6.4 V of the battery, about 1.2 W of heat at 0.5 A from 7.4 V. Its 5 V output (VCC_DC) is the DC link of the DC motor only. The circuit was built and works with a 9 V mains adapter, which is only for the bench.
- V PWM 20 kHz on D0 / GPIO1, Rb = 330 Ohm to the base of a PN2222A (low side, type to confirm), emitter to GND, collector to motor minus. Base current (3.3 - 0.7) V / 330 Ohm = 7.9 mA.
- V 10 kOhm in parallel to collector-emitter of the transistor.
- V Flyback diode 1N5819 (type to confirm) across the motor: cathode at VCC_DC, anode at the collector. Motor plus to VCC_DC.
- V GND of ESP-motor on the negative pin of the supply (common ground). ESP-motor supply in the final design (proposal): Pololu D24V5F5 (U3) from VBAT through the Schottky diode D1 1N5817 to the XIAO 5V pin; on the bench USB-C.
- V Speed in percent = duty, ramp 0 to 100 % in 1 s. Confirmed working by Jhonattan on 2026-12-18.
- ? Motor type and current not recorded.
