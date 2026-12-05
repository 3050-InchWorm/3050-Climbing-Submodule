/*
 * fake_modules.h - stand-ins for claw, rod, distance_sensors, camera_logger
 * and button, so the state machine and setup() can be tested on their own.
 *
 * Every call is recorded in fake::m.calls (e.g. "open upper",
 * "moveRod extend lowerHolding"), and results are scripted through fake::m.
 *
 * The rod fake also simulates the robot: a successful move sets the body
 * length to EXTENDED_MM / RETRACTED_MM, and if the lower claw is the one that
 * was released, the lower segment (and so the ground height) moves by one
 * stroke.
 */

#ifndef FAKE_MODULES_H
#define FAKE_MODULES_H

#include <deque>
#include <string>
#include <vector>

namespace fake {

struct ModuleState {
    std::vector<std::string> calls;

    // Results for each call, oldest first. Empty queue = success.
    std::deque<bool> upperClose, lowerClose, upperOpen, lowerOpen;
    std::deque<bool> rodResults;

    // Sensors
    int body = 40;
    int height = 100;
    bool bodyFails = false;
    bool groundFails = false;
    bool rodPhysics = true;

    // Button: queued presses; empty queue = not pressed
    std::deque<bool> buttonPresses;
    long buttonCalls = 0;

    // Camera
    bool captureResult = true;
    int captures = 0;

    // Init results
    bool distInitResult = true;
    bool camInitResult = true;
    bool wireBegunBeforeDistInit = false;

    // Safety invariant: both claws open at once
    bool bothOpenSeen = false;
};

extern ModuleState m;
void reset();

int countCalls(const std::string &call);
int indexOf(const std::string &call, int startAt = 0);   // -1 if not found

}  // namespace fake

#endif  // FAKE_MODULES_H
