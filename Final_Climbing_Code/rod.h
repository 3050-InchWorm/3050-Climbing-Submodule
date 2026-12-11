/*
 * rod.h - body extension stepper (microstep driver, e.g. TB6600 / DM542)
 *
 * The driver takes PUL (step) and DIR inputs; ENA is left unconnected. Microstepping is set by
 * the driver's DIP switches and must match MICROSTEPS in config.h.
 * Speed is set directly by the pulse high/low times (STEP_HIGH_US and
 * STEP_LOW_US in config.h), the same way stepper_test.ino does it.
 *
 * Extending always pushes the segments apart, whatever the climbing
 * direction. The rod steps in short bursts with sensor readings between
 * bursts.
 *
 * The body sensor (VL53L1X) decides when the stroke is done.
 * The ground sensor (VL53L0X) rides on the lower segment. In any move where
 * the lower claw is the one holding, the lower segment must not move, so a
 * change in height beyond SLIP_TOLERANCE_MM means the lower claw is slipping.
 *   climbing up,   extending  -> lower claw holds (upper segment moves up)
 *   climbing down, retracting -> lower claw holds (upper segment moves down)
 */

#ifndef ROD_H
#define ROD_H

// Configure PUL/DIR pins.
void rodInit();

// Move the rod until the body sensor reaches the extended or retracted limit.
// lowerHolding: true if the lower claw is the anchor for this move, which
// turns on slip detection with the ground sensor.
// Returns false (after printing the reason) on a sensor error, a slip, or if
// the target isn't reached within MAX_STROKE_STEPS (a jam or missed steps).
bool moveRod(bool extending, bool lowerHolding);

// Make sure the PUL line is idle.
void rodStop();

#endif // ROD_H
