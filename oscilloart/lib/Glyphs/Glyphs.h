// Letters and digits made of lines, for Scope.

#pragma once

#include <Scope.h>

// Adds one letter or digit. (x, y) is its bottom left corner. It is 4 grid
// steps wide and 8 high. A character without a shape is not drawn.
void addGlyph(Scope &scope, char letter, float x, float y, float gridX, float gridY);
