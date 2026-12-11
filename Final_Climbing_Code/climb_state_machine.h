/*
 * climb_state_machine.h - the inchworm climbing cycle
 *
 * States follow the inchworm cycle. The "lead" claw moves first:
 * the upper claw when climbing up, the lower claw when climbing down.
 * Both ANCHORED states have both claws closed, so they're the only
 * places the robot pauses, takes photos, or changes direction.
 */

#ifndef CLIMB_STATE_MACHINE_H
#define CLIMB_STATE_MACHINE_H

enum ClimbingState {
    CALIBRATE,          // put claws into a known (closed) state at power-on
    IDLE,               // waiting for the start button (or climb finished)
    ANCHORED_RETRACTED, // both claws closed, body short
    RELEASE_LEAD,       // open lead claw (trail claw must be holding)
    EXTENDING,          // push segments apart
    GRIP_LEAD,          // close lead claw and confirm grip
    ANCHORED_EXTENDED,  // both claws closed, body long
    RELEASE_TRAIL,      // open trail claw (lead claw must be holding)
    RETRACTING,         // pull segments together
    GRIP_TRAIL,         // close trail claw and confirm grip
    CAPTURING_IMAGE,    // take a photo, then continue the cycle
    FAULT               // stop everything, clamp both claws
};

/**
 * Runs one step of the climbing state machine.
 * @param state The current state
 * @return The next state
 */
ClimbingState climb(ClimbingState state);

// Coast both claws, put the motor driver in standby and idle the stepper.
void stopAllMotors();

#endif // CLIMB_STATE_MACHINE_H
