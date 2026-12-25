# oscilloart

Vector drawing on an oscilloscope in X-Y mode, with the two built-in 8-bit DACs of an ESP32.

Board: SparkFun Thing Plus C with an ESP32-WROOM module. The ESP32-S3, C3 and C6 have no DAC.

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

The drawing is a list of lines. `renderFrame()` spreads 2000 points evenly along them, and I2S sends the points to both DACs by DMA at 100,000 points per second, so the image repeats 50 times per second.

The beam cannot be switched off. Between separate lines it jumps in one step, which leaves only a faint trace or none.

X seems to change slightly before Y, so a jump can leave a dot at (new x, old y). The letters start and end on the baseline to hide these dots.

## Animation

"MERRY CHRISTMAS, MA CHÉRIE MARINE" appears letter by letter, stays for a moment and starts again. The text is in `ROWS`, the letter shapes are in `GLYPHS`. Letters that are not in `GLYPHS` are not drawn.

## Test image

Set `SHOW_TEST_IMAGE` to `true` in `src/main.cpp` to show it.

A square with a circle inside, and a short diagonal mark at the top left. If the mark is at the bottom right, X and Y are swapped: swap the probes.
