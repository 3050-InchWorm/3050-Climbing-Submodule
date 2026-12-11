#include "climb_state_machine.h"
#include "config.h"
#include "claw.h"
#include "rod.h"
#include "distance_sensors.h"
#include "camera_logger.h"
#include "button.h"

static bool climbingUp = true;   // chooses which claw leads, not stepper direction
static bool isExtended = false;  // set from the body sensor in CALIBRATE
static bool photoTakenThisCycle = false;
static bool climbComplete = false;  // bottom reached; without a button, stay idle
static bool faultReported = false;  // without a button, print the halt message once

// Lead and trail claws based on climbing direction
static Claw *leadClaw()  { return climbingUp ? &upperClaw : &lowerClaw; }
static Claw *trailClaw() { return climbingUp ? &lowerClaw : &upperClaw; }

// Print why we're faulting, then go to FAULT
static ClimbingState fault(const __FlashStringHelper *why) {
    Serial.print(F("FAULT: "));
    Serial.println(why);
    return FAULT;
}

// The lower claw anchors when climbing up and extending, or climbing down
// and retracting; only then can the ground sensor detect a slip.
static bool moveRodForCycle(bool extending) {
    return moveRod(extending, extending == climbingUp);
}

void stopAllMotors() {
    clawsStopAll();
    rodStop();
}

ClimbingState climb(ClimbingState state) {
    switch (state) {
        case CALIBRATE: {
            // Get the claws into a known state, then read both sensors.
            if (!closeClaw(&upperClaw) || !closeClaw(&lowerClaw)) {
                return fault(F("claw did not close during calibration"));
            }
            int body = readBodyMm();
            if (body < 0) return fault(F("body sensor read failed"));
            int height = readGroundMm();
            if (height < 0) return fault(F("ground sensor read failed"));

            // Anything short of fully retracted counts as extended. From
            // ANCHORED_EXTENDED the robot retracts, which works from any
            // partial stroke (for example, after a fault mid-move).
            isExtended = (body > RETRACTED_MM);
            climbingUp = true;
            climbComplete = false;
            faultReported = false;
            Serial.print(F("Ready. Height mm: "));
            Serial.print(height);
            Serial.print(F("  Body mm: "));
            Serial.println(body);
            return IDLE;
        }

        case IDLE:
#if USE_START_BUTTON
            if (buttonPressed()) {
                return isExtended ? ANCHORED_EXTENDED : ANCHORED_RETRACTED;
            }
#else
            // No button: start right away, but stop for good once the climb is done.
            if (!climbComplete) {
                return isExtended ? ANCHORED_EXTENDED : ANCHORED_RETRACTED;
            }
#endif
            return IDLE;

        case ANCHORED_RETRACTED: {
            if (buttonPressed()) return IDLE;           // safe place to pause
            if (!photoTakenThisCycle) return CAPTURING_IMAGE;
            photoTakenThisCycle = false;

            // Height check once per cycle, with both claws holding.
            int height = readGroundMm();
            if (height < 0) return fault(F("ground sensor read failed"));
            if (climbingUp && height >= TOP_HEIGHT_MM) {
                Serial.println(F("Top reached, descending"));
                climbingUp = false;                     // lower claw now leads
            } else if (!climbingUp && height <= BOTTOM_HEIGHT_MM) {
                Serial.println(F("Bottom reached, climb complete"));
                climbingUp = true;                      // ready for next run
                climbComplete = true;
                return IDLE;
            }
            return RELEASE_LEAD;
        }

        case CAPTURING_IMAGE: {
            // Read the sensors first, while the robot is still and anchored
            int heightMm = readGroundMm();
            int bodyMm = readBodyMm();
            if (!captureImage(heightMm, bodyMm, climbingUp)) {
                return fault(F("image capture failed"));
            }
            photoTakenThisCycle = true;
            return ANCHORED_RETRACTED;
        }

        case RELEASE_LEAD:
            // Never release unless the other claw holds
            if (trailClaw()->isClawOpen) return fault(F("trail claw not holding"));
            return openClaw(leadClaw()) ? EXTENDING : fault(F("lead claw did not open"));

        case EXTENDING:
            if (!moveRodForCycle(true)) return FAULT;   // moveRod prints the reason
            isExtended = true;
            return GRIP_LEAD;

        case GRIP_LEAD:
            return closeClaw(leadClaw()) ? ANCHORED_EXTENDED : fault(F("lead claw did not grip"));

        case ANCHORED_EXTENDED:
            if (buttonPressed()) return IDLE;           // safe place to pause
            return RELEASE_TRAIL;

        case RELEASE_TRAIL:
            // Never release unless the other claw holds
            if (leadClaw()->isClawOpen) return fault(F("lead claw not holding"));
            return openClaw(trailClaw()) ? RETRACTING : fault(F("trail claw did not open"));

        case RETRACTING:
            if (!moveRodForCycle(false)) return FAULT;  // moveRod prints the reason
            isExtended = false;
            return GRIP_TRAIL;

        case GRIP_TRAIL:
            return closeClaw(trailClaw()) ? ANCHORED_RETRACTED : fault(F("trail claw did not grip"));

        case FAULT:
        default:
            stopAllMotors();
            // Clamp any open claw. Worm gears hold position once power is removed.
            if (upperClaw.isClawOpen) closeClaw(&upperClaw);
            if (lowerClaw.isClawOpen) closeClaw(&lowerClaw);
            stopAllMotors();
#if USE_START_BUTTON
            Serial.println(F("Press button to recalibrate"));
            while (!buttonPressed()) { delay(10); }
            return CALIBRATE;
#else
            // No button: stay stopped and clamped until the board is reset.
            if (!faultReported) {
                Serial.println(F("Stopped. Reset the board to restart."));
                faultReported = true;
            }
            return FAULT;
#endif
    }
}
