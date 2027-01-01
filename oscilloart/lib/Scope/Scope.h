// Vector drawing on an oscilloscope in X-Y mode, using the two ESP32 DACs.
//
// Wiring: GPIO25 (A1) -> channel 1 (X), GPIO26 (A0) -> channel 2 (Y), GND -> GND.
//
// The drawing is a list of lines. It becomes a fixed number of points, which
// I2S sends to both DACs by DMA. The beam cannot be switched off, so between
// separate lines it jumps in one step, which is too fast to be clearly visible.
//
// X changes slightly before Y, so each jump leaves a dot at (new x, old y).

#pragma once

#include <Arduino.h>

class Scope {
 public:
  static const uint32_t POINT_RATE = 100000;  // points per second
  static const size_t FRAME_POINTS = 2000;    // 50 frames per second
  static const size_t MAX_LINES = 660;        // more lines are ignored

  void begin();

  // Removes all lines
  void clear();

  // Coordinates are 0..255, Y points up
  void addLine(float x1, float y1, float x2, float y2);
  void addSquare(float left, float bottom, float size);
  void addCircle(float cx, float cy, float radius, int segments);

  // Sends one frame. Call it again and again: it waits until DMA has space, so
  // the drawing repeats without gaps. The lines stay until clear().
  void show();

 private:
  struct Line {
    float x1, y1, x2, y2;
  };

  static float lengthOf(const Line &line);
  void setPoint(size_t index, float x, float y);
  void renderFrame();

  Line lines[MAX_LINES];
  size_t lineCount = 0;
  bool changed = false;              // lines are newer than the frame
  uint16_t frame[FRAME_POINTS * 2];  // two 16-bit samples per point
};
