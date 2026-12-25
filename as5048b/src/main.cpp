// AS5048B magnetic encoder (AS5048B-EK-AB board) over I2C.
// Prints angle, AGC, magnitude and field status, to help set the magnet gap.
// Shows the angle as a bar on both lines of a 16x2 I2C LCD (same bus).
//
// Wiring: SDA/CSn -> SDA, SCL/SCK -> SCL, both with 4.7k pull-ups to the
// sensor supply (the board has none). A1/MOSI and A2/MISO -> GND (address 0x40).
// 5V MCU:   5V pin -> 5V, leave the 3.3V pin open (it is a regulator output).
// 3.3V MCU: 5V pin and 3.3V pin both -> 3.3V.

#include <Arduino.h>
#include <Wire.h>
#include <hd44780.h>
#include <hd44780ioClass/hd44780_I2Cexp.h>

const uint8_t AS5048B_ADDRESS = 0x40;

// Registers 0xFA..0xFF: AGC, diagnostics, magnitude (2 bytes), angle (2 bytes)
const uint8_t REG_AGC = 0xFA;
const uint8_t READOUT_LENGTH = 6;

const uint8_t DIAG_OCF = 1 << 0;        // offset compensation finished
const uint8_t DIAG_COF = 1 << 1;        // CORDIC overflow, angle is invalid
const uint8_t DIAG_COMP_LOW = 1 << 2;   // field too strong
const uint8_t DIAG_COMP_HIGH = 1 << 3;  // field too weak

const uint8_t LCD_COLS = 16;
const uint8_t LCD_ROWS = 2;
const uint8_t CELL_WIDTH = 5;  // pixel columns in one character
const uint8_t BAR_MAX = LCD_COLS * CELL_WIDTH;

const unsigned long PRINT_INTERVAL_MS = 100;

hd44780_I2Cexp lcd;  // finds the LCD address by itself
bool lcdReady = false;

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

// Custom characters 1..5 have that many pixel columns filled from the left
void createBarCharacters() {
  for (uint8_t width = 1; width <= CELL_WIDTH; width++) {
    uint8_t rows[8];
    memset(rows, (0x1F << (CELL_WIDTH - width)) & 0x1F, sizeof(rows));
    lcd.createChar(width, rows);
  }
}

// Full turn = 81 levels (0..80 pixel columns), about 4.4 degrees each
void drawBar(uint16_t angle) {
  static int16_t shownLevel = -1;
  int16_t level = ((uint32_t)angle * (BAR_MAX + 1)) >> 14;
  if (level == shownLevel) return;
  shownLevel = level;

  for (uint8_t row = 0; row < LCD_ROWS; row++) {
    lcd.setCursor(0, row);
    for (uint8_t col = 0; col < LCD_COLS; col++) {
      int16_t filled = constrain(level - col * CELL_WIDTH, 0, CELL_WIDTH);
      lcd.write(filled == 0 ? (uint8_t)' ' : (uint8_t)filled);
    }
  }
}

void setup() {
  Serial.begin(115200);
  Wire.begin();

  lcdReady = lcd.begin(LCD_COLS, LCD_ROWS) == 0;
  if (lcdReady) {
    createBarCharacters();
  } else {
    Serial.println("LCD not found: check its wiring, then press reset");
  }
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

  if (lcdReady) drawBar(angle);

  static unsigned long lastPrint = 0;
  if (millis() - lastPrint < PRINT_INTERVAL_MS) return;
  lastPrint = millis();

  Serial.print("angle: ");
  Serial.print(angle * 360.0f / 16384.0f, 2);
  Serial.print("\tagc: ");
  Serial.print(data[0]);
  Serial.print("\tmagnitude: ");
  Serial.print(magnitude);
  Serial.print("\tfield: ");
  Serial.println(fieldStatus(data[1]));
}
