// The text on the screen: always all cells, row by row, filled with spaces.

#pragma once

#include <stddef.h>

const size_t COLUMNS = 10;
const size_t ROWS = 3;
const size_t CELLS = COLUMNS * ROWS;

typedef char Message[CELLS + 1];
