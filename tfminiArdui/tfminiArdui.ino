#include <TFMPlus.h>

TFMPlus tfmP;

// Configuration constants
const uint32_t PRINT_INTERVAL_MS = 100; // 10Hz print rate
const int16_t MIN_FLUX_THRESHOLD = 100; // Minimum reliable signal strength

uint32_t lastPrintTime = 0;

void setup() {
  Serial.begin(115200);
  while (!Serial && millis() < 3000); // Wait up to 3s for Serial Monitor

  // Hardware Serial 1 on Arduino Mega (Pin 19 RX, Pin 18 TX)
  Serial1.begin(115200);
  delay(20); // Allow UART port to stabilize

  tfmP.begin(&Serial1);
  Serial.println(F("TFmini Plus initialized..."));
}

void loop() {
  int16_t dist = 0;
  int16_t flux = 0;
  int16_t temp = 0;

  // Read continuously to prevent Serial1 buffer overflow (sensor runs at 100Hz)
  if (tfmP.getData(dist, flux, temp)) {
    
    // Print at a fixed interval without blocking the main loop
    if (millis() - lastPrintTime >= PRINT_INTERVAL_MS) {
      lastPrintTime = millis();

      // Check if signal strength is strong enough to trust the distance
      if (flux >= MIN_FLUX_THRESHOLD && dist > 0) {
        Serial.print(F("Distance: "));
        Serial.print(dist);
        Serial.print(F(" cm | Strength: "));
        Serial.print(flux);
        Serial.print(F(" | Temp: "));
        Serial.print(temp / 100.0, 1); // Format to 1 decimal place
        Serial.println(F(" °C"));
      } else {
        Serial.println(F("Warning: Weak signal or out of range."));
      }
    }
  } else {
    // Print error code if checksum fails or frame is corrupted
    if (tfmP.status != TFMP_READY) {
      tfmP.printFrame();
    }
  }
}
