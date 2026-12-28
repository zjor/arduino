# oscilloart

Vector drawing on an oscilloscope in X-Y mode, with the two built-in 8-bit DACs of an ESP32.

![The setup with "LO AND BEHOLD" on the oscilloscope, and close-ups of the digits, the growing tree and the turning cube](assets/gallery.jpg)

A knob with a magnet controls the picture. Left: the setup. Right: frames of `flipbook`, `tree` and `cube`.

Board: SparkFun Thing Plus C with an ESP32-WROOM module. The ESP32-S3, C3 and C6 have no DAC.

## Sketches

Each sketch is a folder in `src/` with its own environment in `platformio.ini`. The ESP32 holds one sketch at a time.

| Environment | Picture |
|---|---|
| `phrase` (default) | "MERRY CHRISTMAS, ION WATER", letter by letter |
| `cube` | 3D wireframe cube that turns with a magnet (needs the AS5048B) |
| `flipbook` | "LO AND BEHOLD" and the digits 0 to 9, chosen by the magnet (needs the AS5048B) |
| `tree` | L-system tree that grows and waves with the magnet (needs the AS5048B) |
| `gears` | Three meshed gears of different sizes, turned by the magnet (needs the AS5048B) |
| `test-image` | Square and circle, to set up the oscilloscope |

From the repo root:

```bash
pio run -d oscilloart -e phrase -t upload
```

To add a sketch, create `src/<name>/main.cpp` and add this to `platformio.ini`:

```ini
[env:<name>]
build_src_filter = +<<name>/>
```

Shared code: `lib/Scope` draws, `lib/Glyphs` has the letters and digits, `lib/AngleSensor` reads the AS5048B.

## Wiring

| ESP32 | Oscilloscope |
|---|---|
| GPIO25 (A1) | Channel 1, X |
| GPIO26 (A0) | Channel 2, Y |
| GND | Ground of both probes |

Only for `cube`, `flipbook`, `tree` and `gears`, the AS5048B board (see `../as5048b`):

| ESP32 | AS5048B board |
|---|---|
| 3V3 | 5V and 3.3V, joined |
| GND | GND, A1, A2 |
| GPIO21 (SDA) | SDA, 4.7 kΩ pull-up to 3V3 |
| GPIO22 (SCL) | SCL, 4.7 kΩ pull-up to 3V3 |

Never connect the sensor or its pull-ups to 5V here: the ESP32 pins are not 5V tolerant.

## Oscilloscope

- X-Y mode, both channels DC coupled, 0.5 V/div, same probe setting (×1 or ×10)
- Timebase: at least one full frame (20 ms) on the screen, for example 5 ms/div
- Display type: points, not vectors, so that jumps are not drawn as lines
- Persistence about 100 ms, if available

On a UNI-T MSO2102-S: `HORI MENU` → time base `XY`, X-Y `CH1-CH2`; `DISPLAY` → type `Point`.

## How it works

The drawing is a list of lines. `Scope` spreads 2000 points evenly along them, and I2S sends the points to both DACs by DMA at 100,000 points per second, so the image repeats 50 times per second.

The beam cannot be switched off. Between separate lines it jumps in one step, which leaves only a faint trace or none.

X seems to change slightly before Y, so a jump can leave a dot at (new x, old y). The letters start and end on the baseline to hide these dots.

## phrase

The text appears letter by letter, stays for a moment and starts again. The text is in `ROWS`, the letter shapes are in `GLYPHS` in `lib/Glyphs`. Letters that are not in `GLYPHS` are not drawn.

## cube

One turn of the magnet is one turn of the cube around its vertical axis. The cube is tilted by 25°, so the top is visible.

A face is visible if its normal points to the viewer. An edge is drawn if at least one of its two faces is visible. The beam goes along each visible edge there and back, so it never jumps and all edges are equally bright.

One frame needs about 8.5 ms of calculation, out of 20 ms.

## flipbook

One turn of the magnet is split into equal parts, one for each frame in `FRAMES`. The frames are unrelated, nothing is calculated between them. Turned backwards, it is a countdown that ends with "LO AND BEHOLD".

The frame changes only when the angle is 1° past a border, so that sensor noise (about 0.2°) does not make it flicker.

## tree

An L-system with the rule `X -> F[+X][-X]`: draw a branch, then start two smaller trees from its end.

- **Growth**: the depth goes from 1 to 5 in the first half of the turn and back to 1 in the second half, so nothing jumps at 0°. The depth is not a whole number, so new branches grow out of the tips.
- **Wave**: the angles between branches change by a small sine, three waves per turn. Each level is a little later than its parent, so the wave moves to the tips.

## gears

The magnet turns the big gear, which turns the middle one, which turns the small one. They have 24, 12 and 8 teeth, so one turn of the magnet gives 1, 2 and 3 turns. These are whole numbers, so nothing jumps at 0°.

The beam draws all three gears in one path: where two gears touch, it goes over to the next gear, draws it and comes back. Spokes are drawn there and back.

## test-image

A square with a circle inside, and a short diagonal mark at the top left. If the mark is at the bottom right, X and Y are swapped: swap the probes.

## Ideas

The angle `t` of an AS5048B magnetic encoder (see `../as5048b`) can control any scene: each frame is `drawScene(t)`.

- **Blinking eye**: only the upper lid depends on `t`. Cut off the part of the iris above the lid, because lines cannot hide other lines.

The scene should look the same at 0° and 360°, or it jumps there.
