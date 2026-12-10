// TB6600-style step/direction driver test for the Arduino Mega 2560.
// Connect STEP_PIN to PUL+, DIR_PIN to DIR+, and the driver input negatives to GND.
const uint8_t STEP_PIN = 3;
const uint8_t DIR_PIN = 4;

const unsigned int STEP_PERIOD_US = 1600;
const unsigned int STEP_PULSE_US = 5;
const unsigned int DIR_SETUP_US = 10;
const unsigned long MAX_STEPS_PER_COMMAND = 100000UL;

char inputBuffer[32];
uint8_t inputLength = 0;
bool inputOverflow = false;

bool motorRunning = false;
bool pulseHigh = false;
bool stopRequested = false;
unsigned long stepsRemaining = 0;
unsigned long pulseStartedAt = 0;
unsigned long nextStepAt = 0;

void handleCommand(char *command);

void printHelp() {
  Serial.println(F("Commands (end each line with newline):"));
  Serial.println(F("  F <pulses>  move forward"));
  Serial.println(F("  R <pulses>  move in reverse"));
  Serial.println(F("  S           stop after the current pulse"));
  Serial.println(F("Pulse count is driver input pulses (microsteps)."));
  Serial.println(F("Example: F 800"));
}

void finishInputLine() {
  if (inputOverflow) {
    Serial.println(F("ERROR: command too long"));
  } else if (inputLength > 0) {
    inputBuffer[inputLength] = '\0';
    handleCommand(inputBuffer);
  }

  inputLength = 0;
  inputOverflow = false;
}

void readSerialInput() {
  while (Serial.available() > 0) {
    const char incoming = (char)Serial.read();
    if (incoming == '\n' || incoming == '\r') {
      finishInputLine();
    } else if (!inputOverflow) {
      if (inputLength < sizeof(inputBuffer) - 1) {
        inputBuffer[inputLength++] = incoming;
      } else {
        inputOverflow = true;
      }
    }
  }
}

void handleCommand(char *command) {
  char *cursor = command;
  while (*cursor == ' ' || *cursor == '\t') {
    cursor++;
  }
  if (*cursor == '\0') {
    return;
  }

  char action = *cursor++;
  if (action >= 'a' && action <= 'z') {
    action = (char)(action - 'a' + 'A');
  }

  while (*cursor == ' ' || *cursor == '\t') {
    cursor++;
  }

  if (action == 'S') {
    if (*cursor != '\0') {
      Serial.println(F("ERROR: use S without a pulse count"));
    } else if (motorRunning) {
      stopRequested = true;
      Serial.println(F("Stopping after the current pulse"));
    } else {
      Serial.println(F("Motor is idle"));
    }
    return;
  }

  if (action != 'F' && action != 'R') {
    Serial.println(F("ERROR: unknown command"));
    printHelp();
    return;
  }
  if (motorRunning) {
    Serial.println(F("ERROR: motor is busy; send S to stop"));
    return;
  }

  unsigned long pulseCount = 0;
  bool hasDigit = false;
  bool invalidCount = false;
  while (*cursor >= '0' && *cursor <= '9') {
    const uint8_t digit = (uint8_t)(*cursor - '0');
    hasDigit = true;
    if (pulseCount > (MAX_STEPS_PER_COMMAND - digit) / 10) {
      invalidCount = true;
    } else if (!invalidCount) {
      pulseCount = pulseCount * 10 + digit;
    }
    cursor++;
  }

  while (*cursor == ' ' || *cursor == '\t') {
    cursor++;
  }
  if (!hasDigit || invalidCount || *cursor != '\0' || pulseCount == 0) {
    Serial.print(F("ERROR: enter 1-"));
    Serial.print(MAX_STEPS_PER_COMMAND);
    Serial.println(F(" pulses, e.g. F 800"));
    return;
  }

  digitalWrite(DIR_PIN, action == 'F' ? HIGH : LOW);
  delayMicroseconds(DIR_SETUP_US);
  stepsRemaining = pulseCount;
  stopRequested = false;
  pulseHigh = false;
  nextStepAt = micros();
  motorRunning = true;

  Serial.print(F("Moving "));
  Serial.print(action == 'F' ? F("forward ") : F("reverse "));
  Serial.print(pulseCount);
  Serial.println(F(" pulses"));
}

void updateMotor() {
  if (!motorRunning) {
    return;
  }

  const unsigned long now = micros();
  if (pulseHigh) {
    if (now - pulseStartedAt < STEP_PULSE_US) {
      return;
    }

    digitalWrite(STEP_PIN, LOW);
    pulseHigh = false;
    stepsRemaining--;

    if (stopRequested) {
      motorRunning = false;
      Serial.println(F("Stopped"));
      return;
    }
    if (stepsRemaining == 0) {
      motorRunning = false;
      Serial.println(F("Done"));
      return;
    }
  }

  if (stopRequested) {
    motorRunning = false;
    Serial.println(F("Stopped"));
  } else if ((long)(now - nextStepAt) >= 0) {
    digitalWrite(STEP_PIN, HIGH);
    pulseHigh = true;
    pulseStartedAt = now;
    nextStepAt = now + STEP_PERIOD_US;
  }
}

void setup() {
  pinMode(STEP_PIN, OUTPUT);
  pinMode(DIR_PIN, OUTPUT);
  digitalWrite(STEP_PIN, LOW);
  digitalWrite(DIR_PIN, LOW);

  Serial.begin(115200);
  Serial.println(F("TB6600 stepper serial test"));
  printHelp();
}

void loop() {
  readSerialInput();
  updateMotor();
}
