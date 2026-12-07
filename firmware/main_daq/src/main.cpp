#include <Arduino.h>
#include <BajaFS.h>

BajaFS filesystem;

void setup() {
  // Set pin modes
  pinMode(LED_BUILTIN, OUTPUT);

  Serial.begin(115200);

  uint32_t start = millis();

  while (!Serial && millis() - start < 3000) {
    yield();
  }

  if (!filesystem.begin()) {
    Serial.println("SD failed to initialize or not present.");
    return;
  }

  Serial.println("SD initialized.");
}

void loop() {
  // put your main code here, to run repeatedly:
}