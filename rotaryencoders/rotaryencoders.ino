// Faster, bounce-resistant 4x decoding using a Gray-code lookup table
#define CLK 2
#define DT 3

volatile long counter = 0;
volatile uint8_t oldState = 0;

// Lookup table for valid quadrature transitions
const int8_t encTable[16] = {
   0, -1,  1,  0,
   1,  0,  0, -1,
  -1,  0,  0,  1,
   0,  1, -1,  0
};

void setup() {
  pinMode(CLK, INPUT_PULLUP);
  pinMode(DT, INPUT_PULLUP);
  Serial.begin(115200);

  oldState = (digitalRead(CLK) << 1) | digitalRead(DT);

  attachInterrupt(digitalPinToInterrupt(CLK), readEncoder, CHANGE);
  attachInterrupt(digitalPinToInterrupt(DT), readEncoder, CHANGE);
}

void loop() {
  static long lastPrinted = 0;
  long currentVal;

  noInterrupts();
  currentVal = counter;
  interrupts();

  // Only print when the position actually changes
  if (currentVal != lastPrinted) {
    Serial.println(currentVal);
    lastPrinted = currentVal;
  }
}

void readEncoder() {
  // Fast read for Arduino Uno/Nano pins 2 (PD2) and 3 (PD3)
  uint8_t newState = (PIND >> 2) & 0x03; 
  uint8_t index = (oldState << 2) | newState;
  counter += encTable[index];
  oldState = newState;
}

