#include "claw.h"
#include "config.h"

#if USE_CLAW_SWITCHES
Claw upperClaw = {AIN1, AIN2, PWMA, CLAW_SWITCH_UPPER, true};
Claw lowerClaw = {BIN1, BIN2, PWMB, CLAW_SWITCH_LOWER, true};
#else
Claw upperClaw = {AIN1, AIN2, PWMA, -1, true};  // assume unknown/open
Claw lowerClaw = {BIN1, BIN2, PWMB, -1, true};
#endif

/* ------------------------------------------------------------------------
 * Internal helpers
 * ---------------------------------------------------------------------- */

// Set direction and duty for one channel. Takes the driver out of standby.
static void setClawDrive(Claw *c, bool closing, uint8_t duty) {
    digitalWrite(MOTOR_STBY, HIGH);
    digitalWrite(c->in1, closing ? HIGH : LOW);
    digitalWrite(c->in2, closing ? LOW : HIGH);
    analogWrite(c->pwm, duty);
}

static bool clawSwitchClosed(Claw *c) {
    if (c->closedSwitchPin < 0) return false;
    return digitalRead(c->closedSwitchPin) == LOW;
}

// Drive for up to 'ms' at 'duty'. If stopOnSwitch is set and a switch is
// fitted, returns as soon as the switch reaches the wanted state.
static bool driveClawFor(Claw *c, bool closing, uint8_t duty,
                         unsigned long ms, bool stopOnSwitch) {
    setClawDrive(c, closing, duty);
    unsigned long start = millis();
    while (millis() - start < ms) {
        if (stopOnSwitch && c->closedSwitchPin >= 0 &&
            clawSwitchClosed(c) == closing) {
            return true;
        }
        delay(2);
    }
    return false;
}

/* ------------------------------------------------------------------------
 * Public API
 * ---------------------------------------------------------------------- */

void clawInit() {
    pinMode(AIN1, OUTPUT);
    pinMode(AIN2, OUTPUT);
    pinMode(PWMA, OUTPUT);
    pinMode(BIN1, OUTPUT);
    pinMode(BIN2, OUTPUT);
    pinMode(PWMB, OUTPUT);
    pinMode(MOTOR_STBY, OUTPUT);

#if FAST_CLAW_PWM
    TCCR3B = (TCCR3B & 0xF8) | 0x01;   // Timer3 (pin 5) ~31.4 kHz
    TCCR4B = (TCCR4B & 0xF8) | 0x01;   // Timer4 (pin 6) ~31.4 kHz
#endif

#if USE_CLAW_SWITCHES
    pinMode(CLAW_SWITCH_UPPER, INPUT_PULLUP);
    pinMode(CLAW_SWITCH_LOWER, INPUT_PULLUP);
#endif
}

void coastClaw(Claw *c) {
    analogWrite(c->pwm, 0);
    digitalWrite(c->in1, LOW);
    digitalWrite(c->in2, LOW);
}

void clawsStopAll() {
    coastClaw(&upperClaw);
    coastClaw(&lowerClaw);
    digitalWrite(MOTOR_STBY, LOW);   // TB6612 outputs off
}

bool closeClaw(Claw *c) {
    driveClawFor(c, true, CLAW_TRAVEL_PWM, CLAW_TRAVEL_MS, true);
    driveClawFor(c, true, CLAW_GRIP_PWM, CLAW_GRIP_MS, false);
    coastClaw(c);

    if (c->closedSwitchPin >= 0 && !clawSwitchClosed(c)) return false;
    c->isClawOpen = false;
    return true;
}

bool openClaw(Claw *c) {
    driveClawFor(c, false, CLAW_OPEN_PWM, CLAW_OPEN_MS, false);
    coastClaw(c);

    if (c->closedSwitchPin >= 0 && clawSwitchClosed(c)) return false;
    c->isClawOpen = true;
    return true;
}
