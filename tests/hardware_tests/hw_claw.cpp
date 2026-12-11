// On-robot test: claws on the TB6612FNG (src/claw.cpp)

#include "hw_tests.h"
#include "hw_util.h"
#include "src/claw.h"
#include "src/config.h"

static void openStep(Claw *c, bool upper) {
    Serial.println(F("  Opening..."));
    hwCheck(upper ? F("upper: openClaw() reports success") : F("lower: openClaw() reports success"),
            openClaw(c));
    hwCheckByEye(upper ? F("upper: did ONLY the upper claw open fully?")
                       : F("lower: did ONLY the lower claw open fully?"));
}

static void closeStep(Claw *c, bool upper) {
    Serial.println(F("  Closing..."));
    hwCheck(upper ? F("upper: closeClaw() reports success") : F("lower: closeClaw() reports success"),
            closeClaw(c));
    hwCheckByEye(upper ? F("upper: is it closed and gripping firmly (try to pull it open)?")
                       : F("lower: is it closed and gripping firmly (try to pull it open)?"));
}

static void testOneClaw(Claw *c, bool upper, bool openFirst) {
    Serial.println(upper ? F("  -- upper claw (channel A) --") : F("  -- lower claw (channel B) --"));

    if (openFirst) {
        openStep(c, upper);
        closeStep(c, upper);
    } else {
        closeStep(c, upper);
        openStep(c, upper);
    }
}

// Ask whether each claw should open first or close first.
static bool askOpenFirst() {
    while (Serial.available()) Serial.read();   // drop stale input
    Serial.print(F("  ? Start each claw by (o)pening or (c)losing? [o/c] "));
    char c;
    do {
        c = hwReadKey();
    } while (c != 'o' && c != 'c');
    Serial.println(c);
    return c == 'o';
}

void hwTestClaws() {
    hwHeader(F("Claws"));
#if USE_CLAW_SWITCHES
    Serial.println(F("  Claw-closed switches ENABLED: open/close results come from the switches."));
#else
    Serial.println(F("  Claw-closed switches disabled: open/close always report success, so watch them."));
#endif
    bool openFirst = askOpenFirst();
    if (!hwConfirmSafe(openFirst
                           ? F("Each claw will open, then close. Keep fingers clear; nothing gripped.")
                           : F("Each claw will close, then open. Keep fingers clear; nothing gripped."))) {
        return;
    }

    testOneClaw(&upperClaw, true, openFirst);
    testOneClaw(&lowerClaw, false, openFirst);

    clawsStopAll();
    hwCheck(F("driver in standby after stop (STBY LOW)"), digitalRead(MOTOR_STBY) == LOW);
    hwCheckByEye(F("did the motor driver stay cool (not hot to touch)?"));
}

/* ------------------------------------------------------------------------
 * Manual timed jog: "u 200 500" drives the upper claw at speed 200 for
 * 500 ms. Positive speed closes, negative opens ("l -150 300" opens the
 * lower claw at 150 for 300 ms). Speed is the PWM duty, 0-255.
 * No switch / end-of-travel checking, so keep moves short.
 * ---------------------------------------------------------------------- */

static const unsigned long CLAW_JOG_MAX_MS = 5000;
static const uint8_t CLAW_JOG_LINE_LEN = 24;

// Drive one claw for up to ms milliseconds. Any key stops early.
// Returns the time actually spent driving.
static unsigned long driveClawForMs(Claw *c, bool closing, uint8_t duty, unsigned long ms) {
    digitalWrite(MOTOR_STBY, HIGH);
    digitalWrite(c->in1, closing ? HIGH : LOW);
    digitalWrite(c->in2, closing ? LOW : HIGH);
    analogWrite(c->pwm, duty);

    unsigned long t0 = millis();
    while (millis() - t0 < ms) {
        if (Serial.available()) {
            Serial.println(F("    Stopped early by key press."));
            break;
        }
    }
    unsigned long dt = millis() - t0;
    clawsStopAll();
    while (Serial.available()) Serial.read();   // drop the stop key / leftovers
    return dt;
}

void hwClawTimedJog() {
    hwHeader(F("Claw timed jog (manual)"));

    if (!hwConfirmSafe(F("The claws will move on command with NO end-of-travel checking. "
                         "Keep fingers clear, nothing gripped. Keep moves short near the ends."))) return;

    Serial.println(F("  Commands:  u <speed> <ms>  upper (top) claw     e.g. u 200 500"));
    Serial.println(F("             l <speed> <ms>  lower (bottom) claw  e.g. l -150 300"));
    Serial.println(F("             q               quit"));
    Serial.println(F("  speed -255..255: positive CLOSES, negative OPENS."));
    Serial.print(F("  Max "));
    Serial.print(CLAW_JOG_MAX_MS);
    Serial.println(F(" ms per move. Send any key while moving to stop."));

    char line[CLAW_JOG_LINE_LEN];
    while (true) {
        Serial.print(F("  > "));
        hwReadLine(line, sizeof(line));
        Serial.println(line);

        char cmd = line[0];
        if (cmd >= 'A' && cmd <= 'Z') cmd += 'a' - 'A';
        if (cmd == 'q') break;
        if (cmd == 't') cmd = 'u';   // top = upper
        if (cmd == 'b') cmd = 'l';   // bottom = lower
        if (cmd != 'u' && cmd != 'l') {
            Serial.println(F("    Use u <speed> <ms>, l <speed> <ms> or q."));
            continue;
        }

        char *p = line + 1;
        char *end;
        long speed = strtol(p, &end, 10);
        if (end == p) {
            Serial.println(F("    Give a speed and a time, e.g. u 200 500."));
            continue;
        }
        p = end;
        long ms = strtol(p, &end, 10);
        if (end == p || ms <= 0) {
            Serial.println(F("    Give a time in ms after the speed, e.g. u 200 500."));
            continue;
        }
        if (speed == 0) {
            Serial.println(F("    Speed 0 does nothing; use -255..255."));
            continue;
        }
        if (speed > 255 || speed < -255) {
            Serial.println(F("    Speed capped at 255."));
            speed = speed > 0 ? 255 : -255;
        }
        if (ms > (long)CLAW_JOG_MAX_MS) {
            Serial.print(F("    Capped at "));
            Serial.print(CLAW_JOG_MAX_MS);
            Serial.println(F(" ms."));
            ms = CLAW_JOG_MAX_MS;
        }

        bool upper = (cmd == 'u');
        bool closing = speed > 0;
        uint8_t duty = (uint8_t)(closing ? speed : -speed);

        Serial.print(upper ? F("    Upper claw ") : F("    Lower claw "));
        Serial.print(closing ? F("closing at ") : F("opening at "));
        Serial.print(duty);
        Serial.print(F(" for "));
        Serial.print(ms);
        Serial.println(F(" ms..."));

        unsigned long dt = driveClawForMs(upper ? &upperClaw : &lowerClaw, closing, duty,
                                          (unsigned long)ms);
        Serial.print(F("    drove for "));
        Serial.print(dt);
        Serial.println(F(" ms"));
    }

    clawsStopAll();
    Serial.println(F("  Leaving claw timed jog."));
}
