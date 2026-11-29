#include <Wire.h>

#define AS5600_ADDR 0x36
#define ANGLE_REG   0x0E  // Starting register for 12-bit processed angle
#define STATUS_REG  0x0B  // Magnet status register

uint16_t prev_angle = 0;
long total_turns = 0;     // Tracks full rotations for continuous angle

void setup() {
  Serial.begin(115200);   // Faster serial baud rate for smoother plotting
  Wire.begin();
  Wire.setClock(400000);  // Set I2C to 400kHz Fast Mode

  // Initialize starting position
  prev_angle = readAngle();
}

// Reads both angle bytes in a single I2C transaction
uint16_t readAngle() {
  Wire.beginTransmission(AS5600_ADDR);
  Wire.write(ANGLE_REG);
  if (Wire.endTransmission(false) != 0) { // Send repeated start
    return prev_angle; // Return last valid reading if I2C fails
  }

  // Request 2 bytes at once (0x0E and 0x0F)
  if (Wire.requestFrom((uint8_t)AS5600_ADDR, (uint8_t)2) == 2) {
    uint16_t highByte = Wire.read();
    uint16_t lowByte = Wire.read();
    return ((highByte << 8) | lowByte) & 0x0FFF;
  }
  
  return prev_angle;
}

// Checks if the magnet is properly positioned (Optional diagnostic)
bool isMagnetDetected() {
  Wire.beginTransmission(AS5600_ADDR);
  Wire.write(STATUS_REG);
  Wire.endTransmission(false);
  
  if (Wire.requestFrom((uint8_t)AS5600_ADDR, (uint8_t)1) == 1) {
    uint8_t status = Wire.read();
    // Bit 5 (MD) = 1 means magnet is detected
    return (status & 0x20); 
  }
  return false;
}

void loop() {
  static unsigned long lastPrint = 0;

  // Non-blocking 50ms update loop (20Hz)
  if (millis() - lastPrint >= 50) {
    lastPrint = millis();

    if (!isMagnetDetected()) {
      Serial.println("Warning: Magnet missing or too weak!");
      return;
    }

    uint16_t rawAngle = readAngle();

    // Detect 0 <-> 4095 wrap-around to track full turns
    int16_t diff = rawAngle - prev_angle;
    if (diff > 2048) {
      total_turns--; // Wrapped backward (0 -> 4095)
    } else if (diff < -2048) {
      total_turns++; // Wrapped forward (4095 -> 0)
    }

    // Calculate single-turn degrees (0 to 360)
    float degrees = (rawAngle * 360.0) / 4096.0;
    
    // Calculate continuous multi-turn angle (can go beyond 360 or below 0)
    float continuousDegrees = ((total_turns * 4096L) + rawAngle) * (360.0 / 4096.0);

    // Output formatted data
    Serial.print("Prev: "); Serial.print(prev_angle);
    Serial.print(" | Raw: "); Serial.print(rawAngle);
    Serial.print(" | Deg: "); Serial.print(degrees, 2);
    Serial.print(" | Total Deg: "); Serial.println(continuousDegrees, 2);

    // Update prev_angle (which was missing in the original code)
    prev_angle = rawAngle;
  }
}

