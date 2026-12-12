#include <Arduino.h>

void setup() {
  Serial.begin(115200);
  delay(1500);
}

void loop() {
  Serial.println("hat boot");
  delay(1000);
}
