// On-robot test: body stepper on the microstep driver (src/rod.cpp)
//
// Starts with a short "jog" to prove the rod moves the commanded way before
// asking it for a full stroke, so wrong DIR wiring can't drive the rod into
// its end stop for MAX_STROKE_STEPS.

#include "hw_tests.h"
#include "hw_util.h"
#include "src/config.h"
#include "src/distance_sensors.h"
#include "src/rod.h"

static const int JOG_BURSTS = 4;

static void jog(bool extending, int bursts) {
    digitalWrite(DIR_PIN, extending ? HIGH : LOW);
    delayMicroseconds(DIR_SETUP_US);
    unsigned int lowUs = (STEP_PERIOD_US > STEP_PULSE_US * 2) ? STEP_PERIOD_US - STEP_PULSE_US : STEP_PULSE_US;
    for (long s = 0; s < (long)bursts * STEPS_PER_CHECK; s++) {
        digitalWrite(STEP_PIN, HIGH);
        delayMicroseconds(STEP_PULSE_US);
        digitalWrite(STEP_PIN, LOW);
        delayMicroseconds(lowUs);
    }
}

static void printBody(const __FlashStringHelper *label) {
    Serial.print(F("    "));
    Serial.print(label);
    Serial.print(readBodyMm());
    Serial.println(F(" mm"));
}

static bool timedMove(bool extending, const __FlashStringHelper *name) {
    unsigned long t0 = millis();
    Serial.println(extending ? F("  Extending...") : F("  Retracting..."));
    bool ok = moveRod(extending, false);   // bench test: no slip check
    unsigned long dt = millis() - t0;
    hwCheck(name, ok);
    Serial.print(F("    took "));
    Serial.print(dt);
    Serial.println(F(" ms"));
    printBody(F("body now "));
    return ok;
}

void hwTestRod() {
    hwHeader(F("Rod (stepper)"));

    if (!hwCheck(F("distance sensors ready (needed to measure the rod)"), hwEnsureDistanceSensors())) return;
    if (!hwConfirmSafe(F("The rod will move a full stroke. Robot OFF the pole, claws not gripping, "
                         "rod free to travel, driver powered."))) return;

    // 1. Jog away from the nearer end and check the direction
    int before = readBodyMm();
    if (!hwCheck(F("body sensor reading valid"), before >= 0)) return;
    bool extending = before < (RETRACTED_MM + EXTENDED_MM) / 2;
    Serial.println(extending ? F("  Jogging toward EXTENDED...") : F("  Jogging toward RETRACTED..."));
    jog(extending, JOG_BURSTS);
    delay(100);
    int after = readBodyMm();
    Serial.print(F("    body "));
    Serial.print(before);
    Serial.print(F(" -> "));
    Serial.print(after);
    Serial.println(F(" mm"));

    int moved = extending ? after - before : before - after;
    if (!hwCheck(F("rod moves when stepped"), after >= 0 && abs(after - before) >= 2)) {
        Serial.println(F("    Check driver power, PUL/DIR wiring, coil wiring, current setting."));
        return;
    }
    if (!hwCheck(F("rod moves in the commanded direction"), moved >= 2)) {
        Serial.println(F("    Backwards: swap DIR logic or one motor coil pair. Full stroke skipped."));
        return;
    }

    // 2. Full strokes using the real moveRod()
    if (readBodyMm() > RETRACTED_MM) {
        if (!timedMove(false, F("retract to start position"))) return;
    }
    if (!timedMove(true, F("full extend reaches EXTENDED_MM"))) return;
    timedMove(false, F("full retract reaches RETRACTED_MM"));

    rodStop();
    hwCheckByEye(F("did the rod move smoothly (no grinding, stalling or skipped steps)?"));
}
