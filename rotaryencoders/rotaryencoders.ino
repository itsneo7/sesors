class QuadratureEncoder {
  private:
    const uint8_t _pinA;
    const uint8_t _pinB;
    volatile long _count;
    volatile uint8_t _lastA;
    volatile uint8_t _lastB;
    long _lastReportedCount;

    // Static pointer to route the global C-style ISR to this class instance
    static QuadratureEncoder* _instance;

    static void isrRouter() {
      if (_instance != nullptr) {
        _instance->update();
      }
    }

    void update() {
      uint8_t a = digitalRead(_pinA);
      uint8_t b = digitalRead(_pinB);

      if (a != _lastA) {
        _count += (a == b) ? 1 : -1;
      } else if (b != _lastB) {
        _count += (a != b) ? 1 : -1;
      }

      _lastA = a;
      _lastB = b;
    }

  public:
    QuadratureEncoder(uint8_t pinA, uint8_t pinB) 
      : _pinA(pinA), _pinB(pinB), _count(0), _lastReportedCount(0) {}

    void begin() {
      pinMode(_pinA, INPUT_PULLUP);
      pinMode(_pinB, INPUT_PULLUP);

      _lastA = digitalRead(_pinA);
      _lastB = digitalRead(_pinB);

      _instance = this;
      attachInterrupt(digitalPinToInterrupt(_pinA), isrRouter, CHANGE);
      attachInterrupt(digitalPinToInterrupt(_pinB), isrRouter, CHANGE);
    }

    long getCount() {
      noInterrupts();
      long currentCount = _count;
      interrupts();
      return currentCount;
    }

    void reset() {
      noInterrupts();
      _count = 0;
      _lastReportedCount = 0;
      interrupts();
    }

    bool hasChanged() {
      long current = getCount();
      if (current != _lastReportedCount) {
        _lastReportedCount = current;
        return true;
      }
      return false;
    }
};

// Initialize static instance pointer
QuadratureEncoder* QuadratureEncoder::_instance = nullptr;

// ==========================================
// Main Application (High-Level Logic)
// ==========================================

QuadratureEncoder encoder(2, 3);
unsigned long lastPrintTime = 0;

void setup() {
  Serial.begin(115200);
  encoder.begin();
}

void loop() {
  if (millis() - lastPrintTime >= 50) {
    lastPrintTime = millis();

    if (encoder.hasChanged()) {
      Serial.println(encoder.getCount());
    }
  }
}

