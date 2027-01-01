// Letters and digits made of lines, for Scope.

#pragma once

#include <Scope.h>

struct Glyph {
  char letter;
  const char *path;  // see Glyphs.cpp
};

struct Font {
  const Glyph *glyphs;
  size_t count;
};

extern const Font CLASSIC_FONT;   // only the letters that the first sketches needed
extern const Font MILITARY_FONT;  // A to Z, 0 to 9 and . , ! ? - :

// The shape of a character, or nullptr if the font does not have it
const char *glyphPath(const Font &font, char letter);

// Adds one letter or digit. (x, y) is its bottom left corner. It is 4 grid
// steps wide and 8 high. A character without a shape is not drawn.
void addGlyph(Scope &scope, char letter, float x, float y, float gridX, float gridY,
              const Font &font = CLASSIC_FONT);
