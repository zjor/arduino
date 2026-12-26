// An L-system tree that grows and waves with the magnet above the AS5048B sensor.
//
// Rule: X -> F[+X][-X]. Draw a branch, then start two smaller trees from its
// end, one to the left and one to the right.

#include <Arduino.h>
#include <AngleSensor.h>
#include <Scope.h>

const int MAX_DEPTH = 5;
const float TRUNK_LENGTH = 65;    // screen units
const float LENGTH_RATIO = 0.78;  // length of a branch / length of its parent
const float ROOT_X = 127.5;
const float ROOT_Y = 26;

const float SPREAD = 25 * DEG_TO_RAD;  // between a branch and its parent
const float WAVE = 6 * DEG_TO_RAD;     // how much this angle changes
const int WAVES_PER_TURN = 3;          // whole number, so 360 degrees fits to 0

Scope scope;
AngleSensor sensor;
float angle = 0;  // degrees

// Not a whole number while a new level grows: at 3.4, the 4th level has 40% of
// its length. Grows in the first half of the turn, shrinks in the second half.
float depthAt(float degrees) {
  float growth = 1 - fabsf(degrees - 180) / 180;
  return 1 + (MAX_DEPTH - 1) * growth;
}

// Draws each branch there and back, and the branches on it in between. So the
// beam never jumps, and all branches are equally bright. `heading` 0 is up,
// positive is to the left.
void addTree(float x, float y, float heading, float length, int level, float depth, float phase) {
  float grown = min(depth - (level - 1), 1.0f);
  if (level > MAX_DEPTH || grown <= 0) return;

  float endX = x - length * grown * sinf(heading);
  float endY = y + length * grown * cosf(heading);
  scope.addLine(x, y, endX, endY);

  // Each level is a little later than its parent, so the wave moves to the
  // tips. `lean` turns both branches to the same side, like wind.
  float spread = SPREAD + WAVE * sinf(phase - level);
  float lean = WAVE * cosf(phase - level);
  addTree(endX, endY, heading + lean + spread, length * LENGTH_RATIO, level + 1, depth, phase);
  addTree(endX, endY, heading + lean - spread, length * LENGTH_RATIO, level + 1, depth, phase);

  scope.addLine(endX, endY, x, y);
}

void drawScene(float degrees) {
  scope.clear();
  addTree(ROOT_X, ROOT_Y, 0, TRUNK_LENGTH, 1, depthAt(degrees),
          WAVES_PER_TURN * degrees * DEG_TO_RAD);
}

void setup() {
  Serial.begin(115200);
  scope.begin();
  sensor.begin();
  Serial.println("oscilloart: tree");
}

void loop() {
  sensor.read(angle);  // keeps the last angle if the sensor does not answer
  drawScene(angle);
  scope.show();
}
