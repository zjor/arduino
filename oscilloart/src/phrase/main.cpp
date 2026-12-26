// A text that appears letter by letter.

#include <Arduino.h>
#include <Scope.h>

// 'e' stands for É, see GLYPHS
const char *const ROWS[] = {"MERRY", "CHRISTMAS,", "ION WATER"};
const size_t ROW_COUNT = sizeof(ROWS) / sizeof(ROWS[0]);
const unsigned long LETTER_MS = 250;  // time between letters
const unsigned long HOLD_MS = 4000;   // extra time for the finished text

Scope scope;

// Letters as one path of "xy" grid points, x 0..4 and y 0..9. A space draws a
// line to the next point, a slash jumps to it.
//
// Each jump leaves a dot at (new x, old y), see Scope.h.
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
// The rows are shifted so that M, C and I all start at the same x (13). This
// hides the dots of the jumps between rows.
const float ROW_X[ROW_COUNT] = {13, 8.75, 4.5};
const float ROW_Y[ROW_COUNT] = {165, 105, 45};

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
      if (draw) scope.addLine(fromX, fromY, toX, toY);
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
