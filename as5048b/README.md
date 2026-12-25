# AS5048B magnetic encoder

A toy project to learn the ams AS5048B, a 14-bit magnetic angle sensor, using the AS5048B-EK-AB adapter board (PCB marking `AS5048-AB-1.1`) and a diametric magnet.

## Documents

- [Adapter board manual, rev. 1.2](docs/AS5048-AB-adapter-board-manual-v1.2.pdf) ([source](https://static.chipdip.ru/lib/844/DOC012844156.pdf)): mounting p. 4, pinout p. 5, schematic and layout p. 11
- [AS5048A/AS5048B datasheet, v1-11](docs/AS5048A-AS5048B-datasheet-v1-11.pdf) ([source](https://cdn.sparkfun.com/assets/e/d/e/1/d/AS5048_DS000298_4-00.pdf))

Items marked *(inferred)* or *(calculated)* below do not come directly from these documents.

## How it works

1. A magnetic field perpendicular to a Hall element produces a voltage proportional to that field (Bz).
2. Hall elements sit in a circle of about 1.1 mm radius under the magnet. One side sees the N pole, the other the S pole.
3. As the magnet turns, the chip combines the element voltages into `A·sin(θ)` and `A·cos(θ)`.
4. A CORDIC block computes `θ = atan2(sin, cos)` as a 14-bit value: 16384 steps per turn, 0.022° per step.

The amplitude `A` cancels in the ratio, so small gap changes have little effect on the angle. Uniform external fields mostly cancel because opposite elements are subtracted.

The angle is absolute within one turn. The chip does not count full turns.

## Magnet

| Parameter | Value |
|---|---|
| Magnetization | Diametric: N and S side by side on the flat face. An ordinary axial disc magnet does not work. |
| Size | 6-8 mm diameter, at least 2.5 mm high |
| Gap, magnet to chip package | 0.5-2 mm (board manual); start at about 1 mm |
| Field at the chip | 30-70 mT peak, on a circle of 1.1 mm radius |
| Centering on the chip | Within 0.25 mm (datasheet); the board manual allows 0.5 mm |
| Holder | Not ferromagnetic: brass, copper, aluminum, stainless steel |

The magnet can be above or below the board. Above is easier because the PCB thickness does not add to the gap.

### Setting the gap with AGC

The automatic gain control value (0-255, I²C only) shows the field strength:

- near 0: field too strong, move the magnet away (flag `COMP Low`)
- near 255: field too weak, move it closer (flag `COMP High`)
- near the middle: good

## Board

```
 ┌──────────── 22 mm ───────────┐
 │ 5V 3V3 PWM SDA SCL A1 A2 GND │
 │                              │
 │           ams logo           │
 │                              │
 │  (O)      [C1] [C2]     (O)  │ ─┐
 │                              │  │
 │            [ U1 ]            │  11 mm     board height:
 │                              │  │         28 mm
 │  (O)                    (O)  │ ─┘
 │     AS5048A / AS5048B        │
 └──────────────────────────────┘
     |<------- 18 mm ------>|
```

- Four 2.6 mm holes, 18 × 11 mm between centers.
- The chip center is where the diagonals between the holes cross. Thin lines on the PCB show it.
- Components: U1 (sensor), C1 2.2 µF on `3.3V`, C2 1 µF on `5V`, and the header. There are no I²C pull-ups, and nothing sets A1/A2.
- The A and B versions share this PCB. Check the mark next to the version name at the bottom edge, or the text on the chip.

| Pin | Function on the AS5048B |
|---|---|
| 5V | Supply |
| 3.3V | Internal regulator output, or supply in 3.3V operation |
| PWM | Angle as duty cycle, push-pull output |
| SDA/CSn | I²C data |
| SCL/SCK | I²C clock |
| A1/MOSI, A2/MISO | I²C address selection |
| GND | Ground |

Use the pin names, not the numbers: the manual's table (p. 5) has pin 1 as GND, its schematic (p. 11) has pin 1 as 5V.

The B version has I²C and PWM. SPI exists only on the AS5048A, so the SPI names are unused here.

## Wiring

| | 5V MCU (Uno, Nano) | 3.3V MCU (ESP32) |
|---|---|---|
| `5V` pin | 5V | 3.3V |
| `3.3V` pin | Leave open, it is an output | 3.3V |
| SDA, SCL pull-ups (about 4.7 kΩ) | to 5V | to 3.3V |
| A1, A2 | GND | GND |

- Never put 5V on the `3.3V` pin, and do not power anything from it.
- With a 5V supply the datasheet requires 10 µF on `3.3V`, but the board has 2.2 µF. If the angle is noisy, add 10 µF between `3.3V` and GND.
- For PWM only, still connect A1 and A2 to GND and pull SDA and SCL up, so that no input floats *(inferred)*.

### LCD 1602 with I²C backpack

The LCD shares the bus with the sensor: SDA to SDA, SCL to SCL, VCC to 5V, GND to GND. Its address is usually `0x27` or `0x3F`, so it does not conflict with the sensor at `0x40`. The sketch finds the address itself and shows 0-360° as a bar on both lines, in 80 pixel columns.

This wiring is for a 5V MCU. Many backpacks pull SDA and SCL up to their VCC, so a 5V LCD must not share the bus directly with a 3.3V MCU or a 3.3V sensor supply.

## I²C

The microcontroller is the master: it asks, the sensor answers. The address is `0x40` with A1 and A2 low. The sensor supports 100 kHz, 400 kHz and high-speed mode up to 3.4 MHz.

| Register | Content |
|---|---|
| 0xFA | AGC |
| 0xFB | Diagnostics: bit 3 `COMP High` (weak field), bit 2 `COMP Low` (strong field), bit 1 `COF` (angle invalid), bit 0 `OCF` (ready) |
| 0xFC, 0xFD | Magnitude: bits 13..6, then bits 5..0 |
| 0xFE, 0xFF | Angle: bits 13..6, then bits 5..0 |

`angle = ((reg[0xFE] << 6) | (reg[0xFF] & 0x3F)) × 360 / 16384`

The zero position can be burned into the chip only once, and this cannot be undone.

## PWM

The sensor's internal clock sets the frequency: 1 kHz typical, 0.907-1.102 kHz. The microcontroller cannot change it.

One period is 4119 clocks:

| Section | Clocks | Level |
|---|---|---|
| Init | 12 | high |
| Error_n | 4 | high if there is no error |
| Data | 4095 | high in proportion to the angle, low on error |
| Exit | 8 | low |

Measure both the high time and the period, because the ratio cancels clock drift:

`angle = (t_high / t_period × 4119 − 16) × 360 / 4095`

The resolution is about 12 bits (0.09°). On an Uno, `micros()` has 4 µs steps, which is about 1.5°, so use a hardware timer there.

### On an oscilloscope

Use 1 V/div, DC coupling, 200 µs/div, and a rising-edge trigger at about 1.5 V. The high level is about 3.3 V even with a 5V supply. The rising edge stays fixed and the falling edge moves with the magnet.

| Angle | High time at 1 kHz *(calculated)* | Duty |
|---|---|---|
| 0° | 3.9 µs | 0.4% |
| 90° | 252 µs | 25.2% |
| 180° | 501 µs | 50.1% |
| 270° | 749 µs | 74.9% |
| almost 360° | 998 µs | 99.8% |

- At 0° the pulse jumps between very narrow and almost full width. This is the normal 360° to 0° wrap.
- On error the high time stays at about 2.9 µs.
- With the magnet still, a changing frequency with constant duty is clock drift, which is harmless. A changing duty is angle noise or magnet movement.

## Latency

The sensor samples continuously at about 11.25 kHz, with an internal propagation delay of about 100 µs on any interface. The rest is *(calculated)*, without software overhead:

| Interface | Transfer time | Total delay |
|---|---|---|
| I²C, 100 kHz | ~480 µs | ~580 µs |
| I²C, 400 kHz | ~120 µs | ~220 µs |
| PWM | ~1 ms | ~1.1 ms |

I²C can add up to 90 µs of waiting for the next sample.

The angle error while turning is `speed × delay`. At 220 µs:

| Speed | Error |
|---|---|
| 60 rpm | 0.08° |
| 1000 rpm | 1.3° |
| 6000 rpm | 7.9° |

I²C is the better choice for learning, because PWM does not give AGC or the field flags.
