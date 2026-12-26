// A square with a circle inside, to set up the oscilloscope.

#include <Arduino.h>
#include <Scope.h>

Scope scope;

void setup() {
  Serial.begin(115200);
  scope.begin();

  scope.addSquare(20, 20, 215);
  scope.addCircle(127.5, 127.5, 60, 64);
  scope.addLine(35, 200, 55, 220);  // orientation mark, must be at the top left

  Serial.println("oscilloart: test-image");
}

void loop() {
  scope.show();
}
