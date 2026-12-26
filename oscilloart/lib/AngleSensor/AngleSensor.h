// AS5048B magnetic encoder on I2C. Wiring and findings: ../as5048b/README.md
//
// Here the sensor runs on 3.3V: join its 5V and 3.3V pins, and connect the
// pull-ups to 3.3V. SDA = GPIO21, SCL = GPIO22, address pins A1 and A2 to GND.

#pragma once

#include <Arduino.h>

class AngleSensor {
 public:
  void begin();

  // Reads the angle, 0..360 degrees. Returns false and does not change
  // `degrees` if the sensor does not answer.
  bool read(float &degrees);
};
