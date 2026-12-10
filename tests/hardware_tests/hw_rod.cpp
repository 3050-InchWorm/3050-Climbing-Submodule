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

/* ------------------------------------------------------------------------
 * Manual timed jog: "u 500" extends for 500 ms, "d 500" retracts for 500 ms.
 * No end-stop checking, so use short times near the ends of travel.
 * ---------------------------------------------------------------------- */

static const unsigned long TIMED_JOG_MAX_MS = 10000;
static const uint8_t JOG_LINE_LEN = 24;

// Read one line from Serial (blocking). Ends at a newline, or after 50 ms of
// silence so it also works with "No line ending" in the Serial Monitor.
static void readLine(char *buf, uint8_t len) {
    uint8_t n = 0;
    while (!Serial.available()) {}
    unsigned long last = millis();
    while (millis() - last < 50) {
        if (Serial.available()) {
            char c = Serial.read();
            last = millis();
            if (c == '\n' || c == '\r') {
                if (n > 0) break;
                continue;
            }
            if (n < len - 1) buf[n++] = c;
        }
    }
    buf[n] = '\0';
}

// Step in one direction for up to ms milliseconds. Any key stops early.
// Returns the time actually spent moving.
static unsigned long stepForMs(bool extending, unsigned long ms) {
    digitalWrite(DIR_PIN, extending ? HIGH : LOW);
    delayMicroseconds(DIR_SETUP_US);
    unsigned int lowUs = (STEP_PERIOD_US > STEP_PULSE_US * 2) ? STEP_PERIOD_US - STEP_PULSE_US : STEP_PULSE_US;
    unsigned long t0 = millis();
    while (millis() - t0 < ms) {
        if (Serial.available()) {
            Serial.println(F("    Stopped early by key press."));
            break;
        }
        digitalWrite(STEP_PIN, HIGH);
        delayMicroseconds(STEP_PULSE_US);
        digitalWrite(STEP_PIN, LOW);
        delayMicroseconds(lowUs);
    }
    rodStop();
    unsigned long dt = millis() - t0;
    while (Serial.available()) Serial.read();   // drop the stop key / leftovers
    return dt;
}

void hwRodTimedJog() {
    hwHeader(F("Rod timed jog (manual)"));

    if (!hwConfirmSafe(F("The rod will move on command with NO end-stop checking. Robot OFF the pole, "
                         "claws not gripping, driver powered. Keep moves short near the ends."))) return;

    bool sensors = hwEnsureDistanceSensors();
    if (!sensors) Serial.println(F("  (Distance sensors not ready: body length won't be shown.)"));

    Serial.println(F("  Commands:  u <ms>  extend (up)    e.g. u 500"));
    Serial.println(F("             d <ms>  retract (down) e.g. d 250"));
    Serial.println(F("             q       quit"));
    Serial.print(F("  Max "));
    Serial.print(TIMED_JOG_MAX_MS);
    Serial.println(F(" ms per move. Send any key while moving to stop."));

    char line[JOG_LINE_LEN];
    while (true) {
        if (sensors) printBody(F("body "));
        Serial.print(F("  > "));
        readLine(line, sizeof(line));
        Serial.println(line);

        char cmd = line[0];
        if (cmd >= 'A' && cmd <= 'Z') cmd += 'a' - 'A';
        if (cmd == 'q') break;
        if (cmd != 'u' && cmd != 'd') {
            Serial.println(F("    Use u <ms>, d <ms> or q."));
            continue;
        }

        long ms = atol(line + 1);
        if (ms <= 0) {
            Serial.println(F("    Give a time in ms, e.g. u 500."));
            continue;
        }
        if (ms > (long)TIMED_JOG_MAX_MS) {
            Serial.print(F("    Capped at "));
            Serial.print(TIMED_JOG_MAX_MS);
            Serial.println(F(" ms."));
            ms = TIMED_JOG_MAX_MS;
        }

        bool extending = (cmd == 'u');
        Serial.print(extending ? F("    Extending for ") : F("    Retracting for "));
        Serial.print(ms);
        Serial.println(F(" ms..."));
        unsigned long dt = stepForMs(extending, (unsigned long)ms);
        Serial.print(F("    moved for "));
        Serial.print(dt);
        Serial.println(F(" ms"));
    }

    rodStop();
    Serial.println(F("  Leaving timed jog."));
}
