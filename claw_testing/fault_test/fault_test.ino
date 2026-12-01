// nFAULT monitor test script
const int NFAULT_PIN = 2;  // interrupt-capable pin on Uno (2 or 3 — 3 is already used by PHASE_PIN)

volatile unsigned long faultCount = 0;
volatile unsigned long lastFaultTime = 0;

const int PHASE_PIN = 8;   // PH/IN2 - Direction
const int ENABLE_PIN = 9;  // EN/IN1 - Speed (PWM)

void nFaultISR() {
  faultCount++;
  lastFaultTime = millis();
}

void setup() {
  Serial.begin(9600);
  pinMode(NFAULT_PIN, INPUT_PULLUP); // nFAULT is open-drain; use Arduino's internal pull-up
  attachInterrupt(digitalPinToInterrupt(NFAULT_PIN), nFaultISR, FALLING);
  Serial.println("Monitoring nFAULT...");
}

void loop() {
  static unsigned long lastReportedCount = 0;

  noInterrupts();
  unsigned long count = faultCount;
  unsigned long t = lastFaultTime;
  interrupts();

  if (count != lastReportedCount) {
    Serial.print("FAULT pulse detected! Total count: ");
    Serial.print(count);
    Serial.print("  at (ms): ");
    Serial.println(t);
    lastReportedCount = count;
  }

  // Also report idle state once a second, to catch a fault that's stuck low continuously
  static unsigned long lastPrint = 0;
  if (millis() - lastPrint > 1000) {
    lastPrint = millis();
    Serial.print("nFAULT current state: ");
    Serial.println(digitalRead(NFAULT_PIN) == HIGH ? "HIGH (ok)" : "LOW (fault asserted right now!)");
  }
    digitalWrite(PHASE_PIN, HIGH);
    analogWrite(ENABLE_PIN, 5);

}