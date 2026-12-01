// DRV8876 module + worm gear motor test (PH/EN mode, PMODE tied to GND)
// Runs forward 2 s, stops 1 s, reverse 2 s, stops 1 s, repeats.
// Open Serial Monitor at 9600 baud to see the CS reading and fault status.

const int PIN_EN    = 9;   // EN/IN1  - PWM sets speed
const int PIN_PH    = 8;   // PH/IN2  - direction
const int PIN_SLEEP = 7;   // NSLEEP  - HIGH = driver on
const int PIN_FAULT = 2;   // NFAULT  - LOW = fault
const int PIN_CS    = A0;  // CS (IPROPI) - optional current reading

// On-board R1 = 2.49 kOhm on CS, and IPROPI gives 1000 uA per amp,
// so CS voltage = motor current (A) x 2.49
const float CS_VOLTS_PER_AMP = 2.49;

const int SPEED = 180;     // 0-255

void setup() {
  Serial.begin(9600);
  pinMode(PIN_EN, OUTPUT);
  pinMode(PIN_PH, OUTPUT);
  pinMode(PIN_SLEEP, OUTPUT);
  pinMode(PIN_FAULT, INPUT_PULLUP);

  analogWrite(PIN_EN, 0);
  digitalWrite(PIN_SLEEP, LOW);
  delay(2);
  digitalWrite(PIN_SLEEP, HIGH);  // wake; PMODE and IMODE are latched now
  delay(2);
}

void drive(bool forward, int speed, unsigned long ms) {
  digitalWrite(PIN_PH, forward ? HIGH : LOW);
  analogWrite(PIN_EN, speed);

  unsigned long start = millis();
  while (millis() - start < ms) {
    float amps = analogRead(PIN_CS) * 5.0 / 1023.0 / CS_VOLTS_PER_AMP;
    Serial.print(forward ? "FWD  " : "REV  ");
    Serial.print(amps, 2);
    Serial.print(" A");
    // With the board's 20k IMODE resistor, NFAULT also goes LOW while the
    // current limit is active (e.g. motor stalled at end of travel).
    if (digitalRead(PIN_FAULT) == LOW) Serial.print("  LIMIT/FAULT");
    Serial.println();
    delay(100);
  }
  analogWrite(PIN_EN, 0);  // EN low = brake
}

void loop() {
  drive(true, SPEED, 2000);
  delay(1000);
  drive(false, SPEED, 2000);
  delay(1000);
}