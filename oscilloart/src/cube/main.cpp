// A wireframe cube that turns with the magnet above the AS5048B sensor.
//
// Axes: x to the right, y up, z towards the viewer. The cube goes from -1 to 1.

#include <Arduino.h>
#include <AngleSensor.h>
#include <Scope.h>

const float TILT = 25 * DEG_TO_RAD;  // towards the viewer, shows the top
const float VIEW_DISTANCE = 6;       // from the center, smaller = more perspective
const float SCALE = 68;              // screen units per cube unit
const float CENTER_X = 127.5;
const float CENTER_Y = 142;  // perspective makes the lower half bigger

const int CORNERS = 8;  // bit 0, 1, 2 of the number: x, y, z is 1, not -1

struct Vector {
  float x, y, z;
};

Scope scope;
AngleSensor sensor;
float angle = 0;  // degrees

Vector screen[CORNERS];  // only x and y are used
bool faceVisible[3][2];  // [axis][0: side at -1, 1: side at 1]
bool edgeDrawn[CORNERS][3];
bool cornerVisited[CORNERS];

Vector rotate(Vector v, float turn) {
  float x = v.x * cosf(turn) + v.z * sinf(turn);
  float z = v.z * cosf(turn) - v.x * sinf(turn);
  return {x, v.y * cosf(TILT) - z * sinf(TILT), v.y * sinf(TILT) + z * cosf(TILT)};
}

// A face is visible if its normal points to the viewer:
// normal * (viewer - face center) > 0. In this cube the face center is equal
// to the normal, and the viewer is at (0, 0, VIEW_DISTANCE).
bool isVisible(Vector normal) {
  return normal.z * VIEW_DISTANCE > 1;
}

// The edge from `corner` along `axis` belongs to two faces, one for each of
// the other axes. It is visible if one of them is visible.
bool isEdgeVisible(int corner, int axis) {
  int a = (axis + 1) % 3;
  int b = (axis + 2) % 3;
  return faceVisible[a][corner >> a & 1] || faceVisible[b][corner >> b & 1];
}

// Draws each visible edge there and back, and the edges behind it in between.
// So the beam never jumps, and all edges are equally bright.
void drawFrom(int corner) {
  cornerVisited[corner] = true;
  for (int axis = 0; axis < 3; axis++) {
    int next = corner ^ (1 << axis);
    int start = min(corner, next);
    if (edgeDrawn[start][axis] || !isEdgeVisible(corner, axis)) continue;
    edgeDrawn[start][axis] = true;

    scope.addLine(screen[corner].x, screen[corner].y, screen[next].x, screen[next].y);
    if (!cornerVisited[next]) drawFrom(next);
    scope.addLine(screen[next].x, screen[next].y, screen[corner].x, screen[corner].y);
  }
}

void drawScene(float degrees) {
  float turn = degrees * DEG_TO_RAD;

  for (int i = 0; i < CORNERS; i++) {
    Vector corner = {i & 1 ? 1.0f : -1.0f, i & 2 ? 1.0f : -1.0f, i & 4 ? 1.0f : -1.0f};
    Vector v = rotate(corner, turn);
    float size = SCALE * VIEW_DISTANCE / (VIEW_DISTANCE - v.z);  // closer is bigger
    screen[i] = {CENTER_X + v.x * size, CENTER_Y + v.y * size, 0};
  }
  for (int side = 0; side < 2; side++) {
    float n = side ? 1 : -1;
    faceVisible[0][side] = isVisible(rotate({n, 0, 0}, turn));
    faceVisible[1][side] = isVisible(rotate({0, n, 0}, turn));
    faceVisible[2][side] = isVisible(rotate({0, 0, n}, turn));
  }

  memset(edgeDrawn, 0, sizeof(edgeDrawn));
  memset(cornerVisited, 0, sizeof(cornerVisited));
  scope.clear();
  drawFrom(2);  // a corner of the top face, which is always visible
}

void setup() {
  Serial.begin(115200);
  scope.begin();
  sensor.begin();
  Serial.println("oscilloart: cube");
}

void loop() {
  sensor.read(angle);  // keeps the last angle if the sensor does not answer
  drawScene(angle);
  scope.show();
}
