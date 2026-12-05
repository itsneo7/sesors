// Use IRAM_ATTR if running on an ESP32; remove it if using an Arduino Mega
#if defined(ESP32)
  #define ISR_ATTR IRAM_ATTR
#else
  #define ISR_ATTR
#endif

const uint8_t ENC_A = 18;
const uint8_t ENC_B = 19;

volatile long encoderCount = 0;

void ISR_ATTR encA_ISR() {
  // Channel A rose: check Channel B to determine direction
  if (digitalRead(ENC_B) == LOW) {
    encoderCount++;
  } else {
    encoderCount--;
  }
}

void ISR_ATTR encB_ISR() {
  // Channel B rose: check Channel A to determine direction
  if (digitalRead(ENC_A) == HIGH) {
    encoderCount++;
  } else {
    encoderCount--;
  }
}

void setup() {
  Serial.begin(115200);
  
  pinMode(ENC_A, INPUT_PULLUP);
  pinMode(ENC_B, INPUT_PULLUP);

  attachInterrupt(digitalPinToInterrupt(ENC_A), encA_ISR, RISING);
  attachInterrupt(digitalPinToInterrupt(ENC_B), encB_ISR, RISING);
}

void loop() {
  static long lastCount = 0;
  long currentCount;

  // Safely copy the volatile variable
  noInterrupts();
  currentCount = encoderCount;
  interrupts();

  // Only print when the encoder moves
  if (currentCount != lastCount) {
    Serial.print("Count: ");
    Serial.println(currentCount);
    lastCount = currentCount;
  }
}
