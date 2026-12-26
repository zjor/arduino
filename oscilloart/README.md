# oscilloart

Vector drawing on an oscilloscope in X-Y mode, with the two built-in 8-bit DACs of an ESP32.

Board: SparkFun Thing Plus C with an ESP32-WROOM module. The ESP32-S3, C3 and C6 have no DAC.

## Sketches

Each sketch is a folder in `src/` with its own environment in `platformio.ini`. The ESP32 holds one sketch at a time.

| Environment | Picture |
|---|---|
| `phrase` (default) | "MERRY CHRISTMAS, ION WATER", letter by letter |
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

The shared drawing code is in `lib/Scope`.

## Wiring

| ESP32 | Oscilloscope |
|---|---|
| GPIO25 (A1) | Channel 1, X |
| GPIO26 (A0) | Channel 2, Y |
| GND | Ground of both probes |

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

The text appears letter by letter, stays for a moment and starts again. The text is in `ROWS`, the letter shapes are in `GLYPHS`. Letters that are not in `GLYPHS` are not drawn.

## test-image

A square with a circle inside, and a short diagonal mark at the top left. If the mark is at the bottom right, X and Y are swapped: swap the probes.

## Ideas

The angle `t` of an AS5048B magnetic encoder (see `../as5048b`) controls the scene: each frame is `drawScene(t)`.

- **Cube**: a 3D cube that turns with the magnet.
- **Unrelated frames (flipbook)**: store N drawings and show number `floor(t / 360 * N)`. Change the drawing only after the angle is about 1° past the border, so that sensor noise does not make it flicker.
- **Blinking eye**: only the upper lid depends on `t`. Cut off the part of the iris above the lid, because lines cannot hide other lines.

The scene should look the same at 0° and 360°, or it jumps there.
