#include "Glyphs.h"

// Letters and digits as one path of "xy" grid points, x 0..4 and y 0..9. A space draws a
// line to the next point, a slash jumps to it.
//
// Each jump leaves a dot at (new x, old y), see Scope.h.
// Every path starts and ends on the baseline (y = 0), which hides that dot
// at the start of the next letter.
//
// Digits also end where they start, so a digit alone on the screen has no jump.
// They go along all their lines equally often, so all lines are equally bright.
const Glyph CLASSIC_GLYPHS[] = {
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
    {'B', "00 08 38 47 45 34 04 34 43 41 30 00"},
    {',', "10 22 10"},
    {'e', "40 00 06 26/27 39 27/26 46 06 03 33 03 00"},  // É
    {'0', "10 01 07 18 38 47 41 30 10"},
    {'1', "10 20 28 16 28 20 30 10"},
    {'2', "00 40 00 45 47 38 18 07 06 07 18 38 47 45 00"},
    {'3', "10 01 10 30 41 43 34 14 34 45 47 38 18 07 18 38 47 45 34 43 41 30 10"},
    {'4', "30 38 02 42 02 38 30"},
    {'5', "10 01 10 30 41 44 35 05 08 48 08 05 35 44 41 30 10"},
    {'6', "10 30 41 44 35 05 07 18 38 47 38 18 07 05 01 10 30 41 44 35 05 01 10"},
    {'7', "10 48 08 48 10"},
    {'8', "10 30 41 43 05 07 18 38 47 45 03 01 10"},
    {'9', "10 01 10 30 41 43 47 38 18 07 04 13 43 47 38 18 07 04 13 43 41 30 10"},
};

// Cut corners and a slashed zero, like labels on cockpit panels. The dots of jumps
// fall on a line of the letter, except for '-' and ':', which do not touch the baseline.
const Glyph MILITARY_GLYPHS[] = {
    {'A', "00 03 43 03 06 28 46 40"},
    {'B', "00 08 38 47 45 34 04 34 43 41 30 00"},
    {'C', "10 30 41 30 10 01 07 18 38 47 38 18 07 01 10"},
    {'D', "00 08 28 46 42 20 00"},
    {'E', "40 00 08 48 08 04 34 04 00"},
    {'F', "00 08 48 08 04 34 04 00"},
    {'G', "10 01 07 18 38 47 38 18 07 01 10 30 41 44 24 44 41 30"},
    {'H', "00 08 04 44 48 40"},
    {'I', "10 20 28 18 38 28 20 30"},
    {'J', "10 01 10 30 41 48 41 30"},
    {'K', "00 08 04 48 04 40"},
    {'L', "00 08 00 40"},
    {'M', "00 08 25 48 40"},
    {'N', "00 08 40 48 40"},
    {'O', "10 01 07 18 38 47 41 30 10"},
    {'P', "00 08 38 47 45 34 04 00"},
    {'Q', "10 01 07 18 38 47 41 30 10/40 22 40"},
    {'R', "00 08 38 47 45 34 04 24 40"},
    {'S', "10 01 10 30 41 43 34 14 05 07 18 38 47 38 18 07 05 14 34 43 41 30"},
    {'T', "20 28 08 48 28 20"},
    {'U', "10 01 08 01 10 30 41 48 41 30"},
    {'V', "20 08 20 48 20"},
    {'W', "10 08 10 24 30 48 30"},
    {'X', "00 24 08 24 48 24 40"},
    {'Y', "20 24 08 24 48 24 20"},
    {'Z', "00 48 08 48 00 40"},
    {'0', "12 36 12/10 01 07 18 38 47 41 30 10"},
    {'1', "10 20 28 17 28 20 30"},
    {'2', "00 45 47 38 18 07 18 38 47 45 00 40"},
    {'3', "10 01 10 30 41 43 34 14 34 45 47 38 18 07 18 38 47 45 34 43 41 30 10"},
    {'4', "30 38 02 42 02 38 30"},
    {'5', "10 01 10 30 41 44 35 05 08 48 08 05 35 44 41 30 10"},
    {'6', "10 30 41 43 34 04 07 18 38 47 38 18 07 01 10"},
    {'7', "10 48 08 48 10"},
    {'8', "10 01 03 14 05 07 18 38 47 45 34 14 34 43 41 30 10"},
    {'9', "10 01 10 30 41 47 38 18 07 05 14 44 41 30"},
    {'.', "10 11 21 20 10"},
    {',', "10 21 10"},
    {'!', "28 23/21 20"},
    {'?', "23 24 45 47 38 18 07 18 38 47 45 24 23/21 20"},
    {'-', "14 34"},
    {':', "26 25/22 21"},
};

template <size_t N>
constexpr Font fontOf(const Glyph (&glyphs)[N]) {
  return {glyphs, N};
}

const Font CLASSIC_FONT = fontOf(CLASSIC_GLYPHS);
const Font MILITARY_FONT = fontOf(MILITARY_GLYPHS);

const char *glyphPath(const Font &font, char letter) {
  for (size_t i = 0; i < font.count; i++) {
    if (font.glyphs[i].letter == letter) return font.glyphs[i].path;
  }
  return nullptr;
}

void addGlyph(Scope &scope, char letter, float x, float y, float gridX, float gridY,
              const Font &font) {
  const char *p = glyphPath(font, letter);
  if (p == nullptr) return;
  float fromX = x + (p[0] - '0') * gridX;
  float fromY = y + (p[1] - '0') * gridY;
  while (p[2] != 0) {
    bool draw = p[2] == ' ';
    p += 3;
    float toX = x + (p[0] - '0') * gridX;
    float toY = y + (p[1] - '0') * gridY;
    if (draw) scope.addLine(fromX, fromY, toX, toY);
    fromX = toX;
    fromY = toY;
  }
}
