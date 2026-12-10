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
