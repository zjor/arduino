// Toggles relay 1 every two seconds.
//
// Wiring (the JD-VCC/VCC jumper on the relay module is REMOVED):
//   Supply A, 5 V: (+) -> LPKit VCC and relay module VCC (4-pin header)
//                  (-) -> LPKit GND
//   Supply B, 5 V: (+) -> relay module JD-VCC
//                  (-) -> relay module GND (3-pin header)
//   LPKit GPIO25 -> relay module IN1
//   LPKit 3V3 is NOT connected to the relay module: 3.3 V on VCC lights the
//   LED but does not switch the relay.
//   LPKit GND is not connected to the relay module, so the grounds are separate.
//   Programmer: voltage switch 3.3V, power switch OFF while supply A is on.
//
// Do not connect mains voltage to the relay module.
// The LPKit has no user LED. The IN1 LED on the relay module shows the state.

#include <Arduino.h>

const uint8_t RELAY_PIN = 25;
const uint32_t TOGGLE_INTERVAL_MS = 2000;

// The module is active low.
const uint8_t RELAY_ON = LOW;
const uint8_t RELAY_OFF = HIGH;

bool relay_on = false;
uint32_t last_toggle_ms = 0;

void setup() {
  Serial.begin(115200);

  // Set the level first, so the relay does not click when the pin becomes an output.
  digitalWrite(RELAY_PIN, RELAY_OFF);
  pinMode(RELAY_PIN, OUTPUT);
}

void loop() {
  uint32_t now = millis();
  if (now - last_toggle_ms >= TOGGLE_INTERVAL_MS) {
    last_toggle_ms = now;
    relay_on = !relay_on;
    digitalWrite(RELAY_PIN, relay_on ? RELAY_ON : RELAY_OFF);
    Serial.println(relay_on ? "relay on" : "relay off");
  }
}
