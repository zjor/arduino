#include "AngleSensor.h"

#include <Wire.h>

static const uint8_t ADDRESS = 0x40;
static const uint8_t REG_ANGLE = 0xFE;  // upper 8 bits, then lower 6 bits

void AngleSensor::begin() {
  Wire.begin(21, 22, 400000);
  Wire.setTimeOut(5);  // ms, a missing sensor must not stop the drawing
}

bool AngleSensor::read(float &degrees) {
  Wire.beginTransmission(ADDRESS);
  Wire.write(REG_ANGLE);
  if (Wire.endTransmission(false) != 0) return false;
  if (Wire.requestFrom(ADDRESS, (uint8_t)2) != 2) return false;

  uint16_t high = Wire.read();
  uint16_t low = Wire.read();
  uint16_t raw = (high << 6) | (low & 0x3F);
  degrees = raw * 360.0f / 16384;
  return true;
}
