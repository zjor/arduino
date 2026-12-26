// Unrelated frames, chosen by the angle of the magnet above the AS5048B sensor.
// Turned backwards, it is a countdown that ends with "LO AND BEHOLD".

#include <Arduino.h>
#include <AngleSensor.h>
#include <Glyphs.h>
#include <Scope.h>

const float LETTER_PITCH = 6;  // grid steps from one letter to the next
const float HYSTERESIS = 1;    // degrees past a border before the frame changes

struct Row {
  const char *text;
  float x, y;
  // The letter that is drawn first. A jump to a new row leaves a dot at (start
  // of this letter, bottom of the old row), so there must be a line there.
  size_t first;
};

const size_t MAX_ROWS = 3;

struct Frame {
  float gridX, gridY;
  Row rows[MAX_ROWS];
};

constexpr Frame digit(const char *text) {
  return {25, 25, {{text, 77.5, 28, 0}}};
}

const Frame FRAMES[] = {
    {6.5, 7, {{"LO", 95.5, 178, 0}, {"AND", 76, 100, 1}, {"BEHOLD", 17.5, 22, 3}}},
    digit("0"),
    digit("1"),
    digit("2"),
    digit("3"),
    digit("4"),
    digit("5"),
    digit("6"),
    digit("7"),
    digit("8"),
    digit("9"),
};
const int FRAME_COUNT = sizeof(FRAMES) / sizeof(FRAMES[0]);
const float FRAME_ANGLE = 360.0 / FRAME_COUNT;

Scope scope;
AngleSensor sensor;
float angle = 0;  // degrees
int shown = -1;   // index of the frame on the screen, -1: none yet

void drawFrame(const Frame &frame) {
  scope.clear();
  for (const Row &row : frame.rows) {
    if (row.text == nullptr) break;
    size_t length = strlen(row.text);
    for (size_t i = 0; i < length; i++) {
      size_t letter = (row.first + i) % length;
      addGlyph(scope, row.text[letter], row.x + letter * LETTER_PITCH * frame.gridX, row.y,
               frame.gridX, frame.gridY);
    }
  }
}

int chooseFrame(float degrees) {
  if (shown >= 0) {
    // Distance from the middle of the shown frame, the short way around
    float distance = fabsf(degrees - (shown + 0.5f) * FRAME_ANGLE);
    if (distance > 180) distance = 360 - distance;
    if (distance < FRAME_ANGLE / 2 + HYSTERESIS) return shown;
  }
  return (int)(degrees / FRAME_ANGLE) % FRAME_COUNT;
}

void setup() {
  Serial.begin(115200);
  scope.begin();
  sensor.begin();
  Serial.println("oscilloart: flipbook");
}

void loop() {
  sensor.read(angle);  // keeps the last angle if the sensor does not answer
  int next = chooseFrame(angle);
  if (next != shown) {
    shown = next;
    drawFrame(FRAMES[shown]);
  }
  scope.show();
}
