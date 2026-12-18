# How the boards talk (state 2026-12-18)

Three links carry everything: phone to ESP-LEDs, ESP-LEDs to ESP-motor, and ESP-motor to the SimpleFOC Mini. The first two are messages, the third is signals only. Constants are in `include/config.h`, the frame is in `lib/link/link_msg.h`. The same content, with a drawn diagram, is section 6 of `docs/report/2026-12-18_Project_Report.pdf`.

```
 Phone --WiFi ESP-NM, WebSocket /ws, JSON--> ESP-LEDs
 ESP-LEDs --ESP-NOW ch.1, LINK_CMD every 100 ms--> ESP-motor
 ESP-LEDs <--ESP-NOW ch.1, LINK_STATUS every 200 ms-- ESP-motor
 ESP-motor --IN1, IN2, IN3 PWM 20 kHz, EN--> SimpleFOC Mini
 ESP-motor <--VCC/11 (D1), CS1, CS2 (planned), analog-- SimpleFOC Mini
 SimpleFOC Mini --M1, M2, M3 (3 phases)--> BLDC motor
```

## 1. Phone and ESP-LEDs

| Who | Medium | What is sent | How often |
|---|---|---|---|
| Phone <-> ESP-LEDs | WiFi access point `ESP-NM`, WebSocket `/ws`, JSON text | Phone to hat: `drive` {en, speed}, `motor` {sel}, `stop`, `turbo`, `light`, `ping`. Hat to phone: `status` | Status every 200 ms and on connect; the page sends `ping` to keep the watchdog alive |

The phone page is the only user interface (`http://192.168.4.1`). If no frame arrives from the phone for 2 s (`WATCHDOG_MS`), ESP-LEDs switches the drive off. The speed slider (0 to 100 %) and the DC/BLDC selector (decision Q145 = A: one motor at a time) become the `drive` and `motor` messages. Message fields are in `README.md`, section Protocol.

## 2. ESP-LEDs and ESP-motor

| Who | Medium | What is sent | How often |
|---|---|---|---|
| ESP-LEDs to ESP-motor | ESP-NOW broadcast, WiFi channel 1, binary `LinkFrame` version 4 | `LINK_CMD`: magic, version, type, seq, en, motor, set_pct | Every 100 ms and on a change (at most every 20 ms) |
| ESP-motor to ESP-LEDs | same | `LINK_STATUS`: en, motor, set_pct, act_pct, vbat | Every 200 ms |

ESP-motor stops the drive after 500 ms without a command (`LINK_TIMEOUT_MS`). Its on-board user LED (GPIO21) is on while the link lives. Frames with a wrong magic, version, type or length are dropped. `act_pct` is the duty applied by ESP-motor after the ramp, `vbat` the supply voltage read from the Mini. ESP-NOW needs no pairing and runs on the channel of the access point.

## 3. ESP-motor and SimpleFOC Mini

| Who | Medium | What is sent | How often |
|---|---|---|---|
| ESP-motor to Mini | Three PWM signals (0 / 3.3 V, 20 kHz) on IN1 (D7), IN2 (D8), IN3 (D9), and EN (D10) | Duty of each phase; EN high = power stage on | Every pass of `loop()` (loopFOC) |
| Mini to ESP-motor | Analog voltage on VCC/11 (to D1), CS1 and CS2 (to D4, D5, planned) | Battery voltage / 11; phase currents at 150 mV/A | VCC/11 read every 200 ms: page, duty scaling, cutoff. CS not wired |

There is no protocol on this link. Each duty sets the average voltage of one motor wire (duty x Vbat). SimpleFOC computes the electrical angle theta, which advances at speed x 7 pole pairs, and three sines 120 degrees apart, centred at Vbat/2: duty_A = 0.5 + (3 V / 7.45 V) sin(theta), so about 50 % +- 40 %, and the phase voltages swing between about 0.7 V and 6.7 V. Example: 30 rad/s mechanical is 210 rad/s electrical, about 33 Hz.

The battery voltage from VCC/11 goes to the phone page, to the voltage-to-duty scaling in SimpleFOC and to the low-battery cutoff (below 6.4 V for 2 s both motors stop, allowed again above 6.8 V; compiled and flashed, not tested with a low battery). On the bench the 7.6 V battery (multimeter) read 7.41-7.45 V through VCC/11, about 2 % low.

SimpleFOC 2.4.0 needs `loopFOC()` next to `move()` in open loop; see `docs/claude/PASCAL_DRIVE_INTEGRATION.md`.
