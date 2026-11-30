#include <Wire.h>
#include "Adafruit_VL53L0X.h"

Adafruit_VL53L0X lox = Adafruit_VL53L0X();

// Non-blocking timer variables
const unsigned long READ_INTERVAL_MS = 50; // 20Hz update rate
unsigned long lastReadTime = 0;

void setup() {
  Serial.begin(115200);
  
  // Wait for native USB serial, but timeout after 2 seconds so headless boards don't hang
  unsigned long serialStart = millis();
  while (!Serial && (millis() - serialStart < 2000)) {
    delay(10);
  }

  // Explicitly start I2C (helpful on ESP32/STM32 boards)
  Wire.begin();

  // Initialize sensor (you can pass sense mode here, e.g., VL53L0X_SENSE_HIGH_SPEED)
  if (!lox.begin()) {
    Serial.println(F("ERROR: Failed to boot VL53L0X. Check wiring."));
    while (1) {
      delay(100); // Yield to prevent watchdog resets on ESP32
    }
  }

  // Start continuous ranging for faster, non-blocking reads
  lox.startRangeContinuous();
  Serial.println(F("VL53L0X Ready."));
}

void loop() {
  unsigned long currentMillis = millis();

  // Read at a fixed interval without blocking the rest of your code
  if (currentMillis - lastReadTime >= READ_INTERVAL_MS) {
    lastReadTime = currentMillis;

    if (lox.isRangeComplete()) {
      uint16_t distance = lox.readRange();
      uint8_t status = lox.readRangeStatus();

      // Status 0 means a valid, accurate measurement (status 4 is phase failure/out of range)
      if (status == 0) {
        Serial.print(F("Distance (mm): "));
        Serial.println(distance);
      } else {
        Serial.println(F("Out of range / Invalid reading"));
      }
    }
  }

  // Your other non-blocking robot/sensor tasks can run freely here
}
