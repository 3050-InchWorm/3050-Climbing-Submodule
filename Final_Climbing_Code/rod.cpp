#include "rod.h"
#include "config.h"
#include "distance_sensors.h"

static bool rodAtTarget(bool extending, int mm) {
    // Assumes the reading grows as the body extends. If your sensor reads
    // the other way, swap the comparisons here and the limits in config.h.
    return extending ? (mm >= EXTENDED_MM) : (mm <= RETRACTED_MM);
}

// delayMicroseconds() is only accurate up to about 16383 us, so longer
// waits are split into milliseconds plus the remainder.
static void waitUs(unsigned int us) {
    if (us >= 10000) delay(us / 1000);
    delayMicroseconds(us >= 10000 ? us % 1000 : us);
}

// Same pulse as stepper_test.ino: high for STEP_HIGH_US, low for STEP_LOW_US.
static void stepBurst(int steps) {
    for (int s = 0; s < steps; s++) {
        digitalWrite(STEP_PIN, HIGH);
        waitUs(STEP_HIGH_US);
        digitalWrite(STEP_PIN, LOW);
        waitUs(STEP_LOW_US);
    }
}

void rodInit() {
    pinMode(STEP_PIN, OUTPUT);
    pinMode(DIR_PIN, OUTPUT);
    digitalWrite(STEP_PIN, LOW);
}

void rodStop() {
    digitalWrite(STEP_PIN, LOW);
}

bool moveRod(bool extending, bool lowerHolding) {
    int startHeight = -1;
    if (lowerHolding) {
        startHeight = readGroundMm();
        if (startHeight < 0) {
            Serial.println(F("FAULT: ground sensor read failed"));
            return false;
        }
    }

    digitalWrite(DIR_PIN, extending ? HIGH : LOW);
    delayMicroseconds(DIR_SETUP_US);
    long stepsTaken = 0;
    while (true) {
        int body = readBodyMm();
        if (body < 0) {
            Serial.println(F("FAULT: body sensor read failed"));
            return false;
        }

        if (lowerHolding) {
            int height = readGroundMm();
            if (height < 0) {
                Serial.println(F("FAULT: ground sensor read failed"));
                return false;
            }
            if (abs(height - startHeight) > SLIP_TOLERANCE_MM) {
                Serial.println(F("FAULT: lower claw slipping"));
                return false;
            }
        }

        if (rodAtTarget(extending, body)) return true;
        if (stepsTaken >= MAX_STROKE_STEPS) {
            Serial.println(F("FAULT: stroke limit reached before target"));
            return false;
        }

        stepBurst(STEPS_PER_CHECK);
        stepsTaken += STEPS_PER_CHECK;
    }
}
