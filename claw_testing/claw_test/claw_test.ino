// DRV8876 Inchworm Actuator Control (PH/EN Mode, PMODE tied to GND)

const int PHASE_PIN = 6;   // PH/IN2 - Direction
const int ENABLE_PIN = 5;  // EN/IN1 - Speed (PWM)
const int CurrentSensePin = A0;

const float A_IPROPI = 1000.0;
const float R_IPROPI = 2490.0;

const float CURRENT_THRESHOLD = 0.5;  // amps - stop point for both strokes
const int RUN_SPEED = 5;            // 0-255, tune for your motor
const unsigned long HOLD_TIME_MS = 1000; // how long to hold before reversing
const unsigned long DEBOUNCE_MS = 50;    // current must stay above threshold this long to count

enum State { CLOSING, HOLD_CLOSED, OPENING, HOLD_OPEN };
State state = CLOSING;

unsigned long stateTimer = 0;
unsigned long aboveThresholdSince = 0;
bool wasAboveThreshold = false;

float readCurrent() {
  int raw = analogRead(CurrentSensePin);
  float v_cs = raw * (5.0 / 1023.0);
  return (v_cs * 1000000.0) / (A_IPROPI * R_IPROPI);
}

void setup() {
  Serial.begin(9600);
  pinMode(PHASE_PIN, OUTPUT);
  pinMode(ENABLE_PIN, OUTPUT);
  pinMode(CurrentSensePin, INPUT);
  analogWrite(ENABLE_PIN, 0);
  stateTimer = millis();
}

void loop() {
  float current = readCurrent();
  Serial.print("Current: ");
  Serial.print(current);
  Serial.print("  State: ");
  Serial.println(state);

  // Debounce: require current above threshold continuously for DEBOUNCE_MS
  bool overThreshold = current > CURRENT_THRESHOLD;
  if (overThreshold && !wasAboveThreshold) {
    aboveThresholdSince = millis();
  }
  bool confirmedOverThreshold = overThreshold && (millis() - aboveThresholdSince >= DEBOUNCE_MS);
  wasAboveThreshold = overThreshold;

  switch (state) {
    case CLOSING:
      digitalWrite(PHASE_PIN, HIGH);
      analogWrite(ENABLE_PIN, RUN_SPEED);
      if (confirmedOverThreshold) {
        analogWrite(ENABLE_PIN, 0);  // stop and hold - worm gear self-locks
        state = HOLD_CLOSED;
        stateTimer = millis();
        Serial.println("-> Reached closed threshold, holding");
      }
      break;

    case HOLD_CLOSED:
      if (millis() - stateTimer >= HOLD_TIME_MS) {
        state = OPENING;
        wasAboveThreshold = false; // reset debounce tracking for the new stroke
        Serial.println("-> Beginning open stroke");
      }
      break;

    case OPENING:
      digitalWrite(PHASE_PIN, LOW);
      analogWrite(ENABLE_PIN, RUN_SPEED);
      if (confirmedOverThreshold) {
        analogWrite(ENABLE_PIN, 0);
        state = HOLD_OPEN;
        stateTimer = millis();
        Serial.println("-> Reached open threshold, holding");
      }
      break;

    case HOLD_OPEN:
      if (millis() - stateTimer >= HOLD_TIME_MS) {
        state = CLOSING;
        wasAboveThreshold = false;
        Serial.println("-> Beginning close stroke");
      }
      break;
  }

  delay(20); // faster loop than before since we need responsive current checks
}