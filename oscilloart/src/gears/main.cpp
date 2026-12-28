// Three meshed gears that turn with the magnet above the AS5048B sensor.
//
// The knob turns the big gear, which turns the middle one, which turns the
// small one. With 24, 12 and 8 teeth they make 1, 2 and 3 turns per turn of the
// knob: whole numbers, so 360 degrees fits to 0.
//
// A position on the outline of a gear is a "phase", counted in teeth: 0 is the
// middle of tooth 0, 0.5 the middle of the gap after it, 1 the next tooth.

#include <Arduino.h>
#include <AngleSensor.h>
#include <Scope.h>

const float MODULE = 6.4;  // pitch radius = MODULE * teeth / 2, same for all gears

// Shape of a tooth
const float TIP_HEIGHT = 0.9 * MODULE;   // above the pitch radius
const float ROOT_DEPTH = 1.15 * MODULE;  // below the pitch radius
const float TIP_END = 0.10;              // phase where the flat tip ends
const float ROOT_START = 0.33;           // phase where the flat gap starts

const int HUB_SEGMENTS = 16;

struct Gear {
  int teeth;
  int spokes;  // teeth / spokes must be a whole number
  float hubRadius;
  float direction;  // from this gear to the next one, degrees
  // Calculated
  float x, y;
  float angle;  // of tooth 0, radians
};

Gear gears[] = {
    {24, 6, 14, 45, 0, 0, 0},
    {12, 4, 9, -45, 0, 0, 0},
    {8, 4, 6, 0, 0, 0, 0},
};
const int GEARS = sizeof(gears) / sizeof(gears[0]);

// Center of the big gear, so that the whole picture is in the middle
const float FIRST_X = 89.5;
const float FIRST_Y = 106;

Scope scope;
AngleSensor sensor;
float angle = 0;  // degrees

float penX, penY;

void moveTo(float x, float y) {
  penX = x;
  penY = y;
}

void lineTo(float x, float y) {
  scope.addLine(penX, penY, x, y);
  moveTo(x, y);
}

float pitchRadius(const Gear &gear) {
  return MODULE * gear.teeth / 2;
}

float radiusAt(const Gear &gear, float phase) {
  float fromTooth = fabsf(phase - roundf(phase));  // 0: tooth, 0.5: gap
  float t = constrain((fromTooth - TIP_END) / (ROOT_START - TIP_END), 0.0f, 1.0f);
  return pitchRadius(gear) + TIP_HEIGHT - t * (TIP_HEIGHT + ROOT_DEPTH);
}

float phaseToAngle(const Gear &gear, float phase) {
  return gear.angle + 2 * PI * phase / gear.teeth;
}

float angleToPhase(const Gear &gear, float a) {
  return (a - gear.angle) * gear.teeth / (2 * PI);
}

void lineToPolar(const Gear &gear, float radius, float a) {
  lineTo(gear.x + radius * cosf(a), gear.y + radius * sinf(a));
}

void lineToOutline(const Gear &gear, float phase) {
  lineToPolar(gear, radiusAt(gear, phase), phaseToAngle(gear, phase));
}

// From the outline to the hub and back, the first spoke also draws the hub
void addSpoke(const Gear &gear, float phase, bool withHub) {
  float a = phaseToAngle(gear, phase);
  lineToPolar(gear, gear.hubRadius, a);
  if (withHub) {
    for (int i = 1; i <= HUB_SEGMENTS; i++) {
      lineToPolar(gear, gear.hubRadius, a + 2 * PI * i / HUB_SEGMENTS);
    }
  }
  lineToOutline(gear, phase);
}

// Draws the outline from one phase to a later one, and the spokes on the way
void addOutline(const Gear &gear, float from, float to) {
  const float CORNERS[] = {TIP_END, ROOT_START, 0.5, 1 - ROOT_START, 1 - TIP_END};
  int teethPerSpoke = gear.teeth / gear.spokes;

  for (int tooth = floorf(from); tooth < to; tooth++) {
    int number = ((tooth % gear.teeth) + gear.teeth) % gear.teeth;
    bool hasSpoke = number % teethPerSpoke == 0;
    for (float corner : CORNERS) {
      float phase = tooth + corner;
      if (phase <= from || phase > to) continue;
      if (corner == 0.5f && !hasSpoke) continue;
      lineToOutline(gear, phase);
      if (corner == 0.5f) addSpoke(gear, phase, number == 0);
    }
  }
  lineToOutline(gear, to);
}

// Draws a gear once around, starting at phase `start`. Where it touches the
// next gear, the beam goes over to it, draws it and comes back. The outlines
// almost touch there, so only a very short line between the teeth is added.
void addGearsFrom(int index, float start) {
  const Gear &gear = gears[index];
  float end = start + gear.teeth;
  if (index + 1 == GEARS) {
    addOutline(gear, start, end);
    return;
  }

  const Gear &next = gears[index + 1];
  float direction = gear.direction * DEG_TO_RAD;
  float contact = angleToPhase(gear, direction);
  contact -= gear.teeth * floorf((contact - start) / gear.teeth);  // start..end
  float nextContact = angleToPhase(next, direction + PI);

  addOutline(gear, start, contact);
  lineToOutline(next, nextContact);
  addGearsFrom(index + 1, nextContact);
  lineToOutline(gear, contact);
  addOutline(gear, contact, end);
}

// Places each gear next to the one before, with a tooth of one in a gap of the
// other. When one phase at the contact grows, the other gets smaller.
void setGears(float turn) {
  gears[0].x = FIRST_X;
  gears[0].y = FIRST_Y;
  gears[0].angle = turn;
  for (int i = 1; i < GEARS; i++) {
    const Gear &previous = gears[i - 1];
    Gear &gear = gears[i];
    float direction = previous.direction * DEG_TO_RAD;
    float distance = pitchRadius(previous) + pitchRadius(gear);
    gear.x = previous.x + distance * cosf(direction);
    gear.y = previous.y + distance * sinf(direction);
    float phase = 0.5f - angleToPhase(previous, direction);
    gear.angle = direction + PI - 2 * PI * phase / gear.teeth;
  }
}

void drawScene(float degrees) {
  setGears(degrees * DEG_TO_RAD);
  scope.clear();

  const Gear &first = gears[0];
  float a = phaseToAngle(first, 0);
  float radius = radiusAt(first, 0);
  moveTo(first.x + radius * cosf(a), first.y + radius * sinf(a));
  addGearsFrom(0, 0);
}

void setup() {
  Serial.begin(115200);
  scope.begin();
  sensor.begin();
  Serial.println("oscilloart: gears");
}

void loop() {
  sensor.read(angle);  // keeps the last angle if the sensor does not answer
  drawScene(angle);
  scope.show();
}
