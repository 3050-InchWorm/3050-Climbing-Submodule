/*
 * claw.h - worm-gear claw control on a SparkFun TB6612FNG
 *
 * Channel A = upper claw, channel B = lower claw.
 *
 * TB6612FNG HAS NO CURRENT LIMIT
 * Rated 1.2 A average / 3.2 A peak per channel, VM 15 V max, thermal shutdown
 * only. Claws close at full PWM for the travel, then at a reduced grip duty
 * for the final clamp. Set CLAW_GRIP_PWM so (stall current x duty/255) stays
 * under about 1 A.
 *
 * TB6612FNG truth table (per channel):
 *   IN1 IN2 PWM  ->  H L H = CW, L H H = CCW, H H x = brake,
 *                    x x L = brake (PWM off phase), L L H = coast
 *   STBY LOW -> all outputs off
 */

#ifndef CLAW_H
#define CLAW_H

#include <Arduino.h>

// One claw = one TB6612FNG channel
struct Claw {
    uint8_t in1;
    uint8_t in2;
    uint8_t pwm;
    int8_t  closedSwitchPin;   // -1 = no switch fitted
    bool    isClawOpen;
};

extern Claw upperClaw;
extern Claw lowerClaw;

// Configure driver pins (and optional switches / fast PWM).
void clawInit();

// Close a claw: full-power travel, then reduced-power grip.
// Returns false if a switch is fitted and shows the claw didn't grip.
bool closeClaw(Claw *c);

// Open a claw. Returns false if a switch is fitted and shows it didn't release.
bool openClaw(Claw *c);

// Coast one channel. The worm gear holds the claw.
void coastClaw(Claw *c);

// Coast both claws and put the driver in standby.
void clawsStopAll();

#endif // CLAW_H
