#include <Wire.h>
#include <MPU6050.h>

MPU6050 mpu;

// Default sensitivity scale factors for ±2g and ±250°/s
const float ACCEL_SCALE = 16384.0;
const float GYRO_SCALE  = 131.0;

// Non-blocking print timer (50ms = 20Hz)
unsigned long lastPrintTime = 0;
const unsigned long PRINT_INTERVAL = 50;

// Gyroscope calibration offsets
float gyroOffsetX = 0, gyroOffsetY = 0, gyroOffsetZ = 0;

void calibrateGyro(int samples = 500) {
  long sumX = 0, sumY = 0, sumZ = 0;
  int16_t ax, ay, az, gx, gy, gz;

  Serial.println("Calibrating gyro... Keep the sensor still.");
  for (int i = 0; i < samples; i++) {
    mpu.getMotion6(&ax, &ay, &az, &gx, &gy, &gz);
    sumX += gx;
    sumY += gy;
    sumZ += gz;
    delay(3);
  }
  gyroOffsetX = sumX / (float)samples;
  gyroOffsetY = sumY / (float)samples;
  gyroOffsetZ = sumZ / (float)samples;
  Serial.println("Calibration complete.");
}

void setup() {
  Serial.begin(115200);
  
  // Wait briefly for native USB serial ports (e.g., ESP32-S3, STM32, Leonardo)
  unsigned long startWait = millis();
  while (!Serial && (millis() - startWait < 2000));

  Wire.begin();
  Wire.setClock(400000); // Fast-mode I2C (400kHz) for quicker reads

  Serial.println("Initializing MPU6050...");
  mpu.initialize();

  // Retry connection instead of locking up immediately on a transient glitch
  while (!mpu.testConnection()) {
    Serial.println("MPU6050 connection failed! Retrying...");
    delay(500);
  }
  Serial.println("MPU6050 connected.");

  // Explicitly set ranges to match our scale constants
  mpu.setFullScaleAccelRange(MPU6050_ACCEL_FS_2);
  mpu.setFullScaleGyroRange(MPU6050_GYRO_FS_250);
  
  // Enable the built-in Digital Low Pass Filter (DLPF) to reduce motor/vibration noise
  mpu.setDLPFMode(MPU6050_DLPF_BW_42);

  calibrateGyro();
}

void loop() {
  unsigned long now = millis();

  if (now - lastPrintTime >= PRINT_INTERVAL) {
    lastPrintTime = now;

    int16_t ax, ay, az;
    int16_t gx, gy, gz;
    mpu.getMotion6(&ax, &ay, &az, &gx, &gy, &gz);

    // Convert raw values to g's and degrees per second (°/s)
    float accelX = ax / ACCEL_SCALE;
    float accelY = ay / ACCEL_SCALE;
    float accelZ = az / ACCEL_SCALE;

    float gyroX = (gx - gyroOffsetX) / GYRO_SCALE;
    float gyroY = (gy - gyroOffsetY) / GYRO_SCALE;
    float gyroZ = (gz - gyroOffsetZ) / GYRO_SCALE;

    // Formatted single-line output (compatible with Serial Plotter & Monitor)
    Serial.printf("Accel(g): %.2f, %.2f, %.2f | Gyro(dps): %.2f, %.2f, %.2f\n",
                  accelX, accelY, accelZ, gyroX, gyroY, gyroZ);
  }
}
