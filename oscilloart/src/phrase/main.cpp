// A text that appears letter by letter.

#include <Arduino.h>
#include <Glyphs.h>
#include <Scope.h>

// 'e' stands for É, see Glyphs.cpp
const char *const ROWS[] = {"MERRY", "CHRISTMAS,", "ION WATER"};
const size_t ROW_COUNT = sizeof(ROWS) / sizeof(ROWS[0]);
const unsigned long LETTER_MS = 250;  // time between letters
const unsigned long HOLD_MS = 4000;   // extra time for the finished text

Scope scope;

const float GRID_X = 4.25;
const float GRID_Y = 5;
const float LETTER_PITCH = 24;
// The rows are shifted so that M, C and I all start at the same x (13). This
// hides the dots of the jumps between rows.
const float ROW_X[ROW_COUNT] = {13, 8.75, 4.5};
const float ROW_Y[ROW_COUNT] = {165, 105, 45};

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
      addGlyph(scope, ROWS[row][i], ROW_X[row] + i * LETTER_PITCH, ROW_Y[row], GRID_X, GRID_Y);
      count--;
    }
  }
}

void setup() {
  Serial.begin(115200);
  scope.begin();
  Serial.println("oscilloart: phrase");
}

// Shows one more letter every LETTER_MS, then starts again
void updateText() {
  static size_t shown = 0;
  static unsigned long nextChange = 0;
  if ((long)(millis() - nextChange) < 0) return;

  shown = shown < letterCount() ? shown + 1 : 1;
  scope.clear();
  addText(shown);

  bool finished = shown == letterCount();
  nextChange = millis() + LETTER_MS + (finished ? HOLD_MS : 0);
}

void loop() {
  updateText();
  scope.show();
}
