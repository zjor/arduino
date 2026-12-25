// Vector drawing on an oscilloscope in X-Y mode, using the two ESP32 DACs.
//
// Wiring: GPIO25 (A1) -> channel 1 (X), GPIO26 (A0) -> channel 2 (Y), GND -> GND.
//
// The drawing is a list of lines. It becomes a fixed number of points, which
// I2S sends to both DACs by DMA. The beam cannot be switched off, so between
// separate lines it jumps in one step, which is too fast to be clearly visible.

#include <Arduino.h>
#include <driver/i2s.h>

const uint32_t POINT_RATE = 100000;  // points per second
const size_t FRAME_POINTS = 2000;    // 50 frames per second

const bool SHOW_TEST_IMAGE = false;  // square and circle, to set up the scope

// 'e' stands for É, see GLYPHS
const char *const ROWS[] = {"MERRY", "CHRISTMAS,", "MA CHeRIE", "MARINE"};
const size_t ROW_COUNT = sizeof(ROWS) / sizeof(ROWS[0]);
const unsigned long LETTER_MS = 250;  // time between letters
const unsigned long HOLD_MS = 4000;   // extra time for the finished text

struct Line {
  float x1, y1, x2, y2;  // 0..255, Y points up
};

const size_t MAX_LINES = 320;
Line lines[MAX_LINES];
size_t lineCount = 0;

uint16_t frame[FRAME_POINTS * 2];  // two 16-bit samples per point

void addLine(float x1, float y1, float x2, float y2) {
  if (lineCount < MAX_LINES) {
    lines[lineCount++] = {x1, y1, x2, y2};
  }
}

void addSquare(float left, float bottom, float size) {
  float right = left + size;
  float top = bottom + size;
  addLine(left, bottom, right, bottom);
  addLine(right, bottom, right, top);
  addLine(right, top, left, top);
  addLine(left, top, left, bottom);
}

void addCircle(float cx, float cy, float radius, int segments) {
  for (int i = 0; i < segments; i++) {
    float a = 2 * PI * i / segments;
    float b = 2 * PI * (i + 1) / segments;
    addLine(cx + radius * cosf(a), cy + radius * sinf(a),
            cx + radius * cosf(b), cy + radius * sinf(b));
  }
}

// Letters as one path of "xy" grid points, x 0..4 and y 0..9. A space draws a
// line to the next point, a slash jumps to it.
//
// X changes slightly before Y, so each jump leaves a dot at (new x, old y).
// Every path starts and ends on the baseline (y = 0), which hides that dot
// at the start of the next letter.
struct Glyph {
  char letter;
  const char *path;
};

const Glyph GLYPHS[] = {
    {'H', "00 08 04 44 48 40"},
    {'E', "40 00 08 48 08 04 34 04 00"},
    {'L', "00 08 00 40"},
    {'O', "10 01 07 18 38 47 41 30 10"},
    {'W', "10 08 10 25 30 48 30"},
    {'R', "00 08 38 47 45 34 04 24 40"},
    {'D', "00 08 28 46 42 20 00"},
    {'M', "00 08 24 48 40"},
    {'Y', "20 24 08 24 48 24 20"},
    {'C', "10 30 41 30 10 01 07 18 38 47 38 18 07 01 10"},
    {'I', "20 28 20"},
    {'S', "10 01 10 30 41 43 34 14 05 07 18 38 47 38 18 07 05 14 34 43 41 30"},
    {'T', "20 28 08 48 28 20"},
    {'A', "00 05 28 45 43 03 43 40"},
    {'N', "00 08 40 48 40"},
    {',', "10 22 10"},
    {'e', "40 00 06 26/27 39 27/26 46 06 03 33 03 00"},  // É
};

const float GRID_X = 4.25;
const float GRID_Y = 5;
const float LETTER_PITCH = 24;
// The row with C is one grid step to the left, so the bottom of C is exactly
// below the left foot of M. This hides the dots of the jumps between rows.
const float ROW_X[ROW_COUNT] = {13, 8.75, 13, 13};
const float ROW_Y[ROW_COUNT] = {195, 135, 75, 15};

void addLetter(char letter, float x, float y) {
  for (const Glyph &glyph : GLYPHS) {
    if (glyph.letter != letter) continue;
    const char *p = glyph.path;
    float fromX = x + (p[0] - '0') * GRID_X;
    float fromY = y + (p[1] - '0') * GRID_Y;
    while (p[2] != 0) {
      bool draw = p[2] == ' ';
      p += 3;
      float toX = x + (p[0] - '0') * GRID_X;
      float toY = y + (p[1] - '0') * GRID_Y;
      if (draw) addLine(fromX, fromY, toX, toY);
      fromX = toX;
      fromY = toY;
    }
    return;
  }
}

size_t letterCount() {
  size_t count = 0;
  for (const char *row : ROWS) {
    for (; *row != 0; row++) {
      if (*row != ' ') count++;
    }
  }
  return count;
}

// Adds the first `count` letters
void addText(size_t count) {
  for (size_t row = 0; row < ROW_COUNT; row++) {
    for (size_t i = 0; ROWS[row][i] != 0; i++) {
      if (ROWS[row][i] == ' ') continue;
      if (count == 0) return;
      addLetter(ROWS[row][i], ROW_X[row] + i * LETTER_PITCH, ROW_Y[row]);
      count--;
    }
  }
}

void addTestImage() {
  addSquare(20, 20, 215);
  addCircle(127.5, 127.5, 60, 64);
  addLine(35, 200, 55, 220);  // orientation mark, must be at the top left
}

float lengthOf(const Line &line) {
  return hypotf(line.x2 - line.x1, line.y2 - line.y1);
}

void setPoint(size_t index, float x, float y) {
  // The first sample goes to GPIO25, the second to GPIO26.
  // The DAC uses only the upper 8 bits of each sample.
  uint16_t xSample = (uint16_t)constrain(lroundf(x), 0L, 255L) << 8;
  uint16_t ySample = (uint16_t)constrain(lroundf(y), 0L, 255L) << 8;
  frame[index * 2] = xSample;
  frame[index * 2 + 1] = ySample;
}

// Spreads the points evenly along all lines, so every line is equally bright
void renderFrame() {
  float total = 0;
  for (size_t i = 0; i < lineCount; i++) total += lengthOf(lines[i]);
  if (total <= 0) return;

  size_t current = 0;
  float lineStart = 0;
  for (size_t i = 0; i < FRAME_POINTS; i++) {
    float position = total * i / FRAME_POINTS;
    while (current + 1 < lineCount && position >= lineStart + lengthOf(lines[current])) {
      lineStart += lengthOf(lines[current]);
      current++;
    }
    const Line &line = lines[current];
    float length = lengthOf(line);
    float t = length > 0 ? (position - lineStart) / length : 0;
    setPoint(i, line.x1 + (line.x2 - line.x1) * t, line.y1 + (line.y2 - line.y1) * t);
  }
}

void startDac() {
  i2s_config_t config = {};
  config.mode = (i2s_mode_t)(I2S_MODE_MASTER | I2S_MODE_TX | I2S_MODE_DAC_BUILT_IN);
  config.sample_rate = POINT_RATE;
  config.bits_per_sample = I2S_BITS_PER_SAMPLE_16BIT;
  config.channel_format = I2S_CHANNEL_FMT_RIGHT_LEFT;
  config.communication_format = I2S_COMM_FORMAT_STAND_MSB;
  config.dma_buf_count = 4;
  config.dma_buf_len = 500;
  ESP_ERROR_CHECK(i2s_driver_install(I2S_NUM_0, &config, 0, nullptr));
  ESP_ERROR_CHECK(i2s_set_dac_mode(I2S_DAC_CHANNEL_BOTH_EN));
}

void setup() {
  Serial.begin(115200);

  if (SHOW_TEST_IMAGE) {
    addTestImage();
    renderFrame();
  }
  startDac();
  Serial.printf("oscilloart: %u points, %u frames/s\n", (unsigned)FRAME_POINTS,
                (unsigned)(POINT_RATE / FRAME_POINTS));
}

// Shows one more letter every LETTER_MS, then starts again
void updateText() {
  static size_t shown = 0;
  static unsigned long nextChange = 0;
  if ((long)(millis() - nextChange) < 0) return;

  shown = shown < letterCount() ? shown + 1 : 1;
  lineCount = 0;
  addText(shown);
  renderFrame();

  bool finished = shown == letterCount();
  nextChange = millis() + LETTER_MS + (finished ? HOLD_MS : 0);
}

void loop() {
  if (!SHOW_TEST_IMAGE) updateText();

  // Waits until DMA has space, so the drawing repeats without gaps
  size_t written;
  i2s_write(I2S_NUM_0, frame, sizeof(frame), &written, portMAX_DELAY);
}
