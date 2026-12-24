// AS5048B magnetic encoder (AS5048B-EK-AB board) over I2C.
// Prints angle, AGC, magnitude and field status, to help set the magnet gap.
//
// Wiring: SDA/CSn -> SDA, SCL/SCK -> SCL, both with 4.7k pull-ups to the
// sensor supply (the board has none). A1/MOSI and A2/MISO -> GND (address 0x40).
// 5V MCU:   5V pin -> 5V, leave the 3.3V pin open (it is a regulator output).
// 3.3V MCU: 5V pin and 3.3V pin both -> 3.3V.

#include <Arduino.h>
#include <Wire.h>

const uint8_t AS5048B_ADDRESS = 0x40;

// Registers 0xFA..0xFF: AGC, diagnostics, magnitude (2 bytes), angle (2 bytes)
const uint8_t REG_AGC = 0xFA;
const uint8_t READOUT_LENGTH = 6;

const uint8_t DIAG_OCF = 1 << 0;        // offset compensation finished
const uint8_t DIAG_COF = 1 << 1;        // CORDIC overflow, angle is invalid
const uint8_t DIAG_COMP_LOW = 1 << 2;   // field too strong
const uint8_t DIAG_COMP_HIGH = 1 << 3;  // field too weak

bool readRegister(uint8_t reg, uint8_t &value) {
  Wire.beginTransmission(AS5048B_ADDRESS);
  Wire.write(reg);
  if (Wire.endTransmission(false) != 0) {
    return false;
  }
  if (Wire.requestFrom(AS5048B_ADDRESS, (uint8_t)1) != 1) {
    return false;
  }
  value = Wire.read();
  return true;
}

// 14-bit values: bits 13..6 in the first byte, bits 5..0 in the second
uint16_t toValue14(uint8_t high, uint8_t low) {
  return ((uint16_t)high << 6) | (low & 0x3F);
}

const char *fieldStatus(uint8_t diag) {
  if (!(diag & DIAG_OCF)) return "NOT READY";
  if (diag & DIAG_COF) return "ANGLE INVALID";
  if (diag & DIAG_COMP_HIGH) return "TOO WEAK: move magnet closer";
  if (diag & DIAG_COMP_LOW) return "TOO STRONG: move magnet away";
  return "OK";
}

void setup() {
  Serial.begin(115200);
  Wire.begin();
}

void loop() {
  uint8_t data[READOUT_LENGTH];
  bool ok = true;
  for (uint8_t i = 0; ok && i < READOUT_LENGTH; i++) {
    ok = readRegister(REG_AGC + i, data[i]);
  }

  if (!ok) {
    Serial.println("No answer from 0x40: check power, pull-ups, SDA/SCL, A1/A2");
    delay(1000);
    return;
  }

  uint16_t magnitude = toValue14(data[2], data[3]);
  uint16_t angle = toValue14(data[4], data[5]);

  Serial.print("angle: ");
  Serial.print(angle * 360.0f / 16384.0f, 2);
  Serial.print("\tagc: ");
  Serial.print(data[0]);
  Serial.print("\tmagnitude: ");
  Serial.print(magnitude);
  Serial.print("\tfield: ");
  Serial.println(fieldStatus(data[1]));
  delay(100);
}
