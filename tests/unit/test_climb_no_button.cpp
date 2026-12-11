/*
 * test_climb_no_button.cpp - the state machine with USE_START_BUTTON 0
 *
 * Without a button the robot starts as soon as calibration finishes, stops
 * for good once the climb is complete, and stays stopped after a fault.
 */

#define USE_START_BUTTON 0
#include "climb_state_machine.cpp"   // found through -I on the sketch folder

#include "fake_modules.h"
#include "test_framework.h"

static void setUp() {
    mock::reset();
    fake::reset();
    climbingUp = true;
    isExtended = false;
    photoTakenThisCycle = false;
    climbComplete = false;
    faultReported = false;
}

TEST(starts_right_after_calibration_when_retracted) {
    fake::m.body = RETRACTED_MM;
    CHECK(climb(CALIBRATE) == IDLE);
    CHECK(climb(IDLE) == ANCHORED_RETRACTED);
    CHECK_EQ(fake::m.buttonCalls, 0L);   // never asks for a button
}

TEST(starts_right_after_calibration_when_extended) {
    fake::m.body = RETRACTED_MM + 30;
    climb(CALIBRATE);
    CHECK(climb(IDLE) == ANCHORED_EXTENDED);
}

TEST(full_climb_then_stays_idle) {
    fake::m.height = 100;
    fake::m.body = RETRACTED_MM;
    ClimbingState s = climb(CALIBRATE);
    s = climb(s);
    CHECK(s == ANCHORED_RETRACTED);

    int maxHeight = fake::m.height;
    for (int i = 0; i < 10000 && s != IDLE && s != FAULT; i++) {
        s = climb(s);
        if (fake::m.height > maxHeight) maxHeight = fake::m.height;
    }
    CHECK(s == IDLE);
    CHECK(maxHeight >= TOP_HEIGHT_MM);
    CHECK(fake::m.height <= BOTTOM_HEIGHT_MM);
    CHECK(!fake::m.bothOpenSeen);

    // Done: it must not start a second climb on its own
    size_t callsBefore = fake::m.calls.size();
    CHECK(climb(IDLE) == IDLE);
    CHECK(climb(IDLE) == IDLE);
    CHECK_EQ(fake::m.calls.size(), callsBefore);
}

TEST(fault_stops_clamps_and_stays_in_fault) {
    upperClaw.isClawOpen = true;
    lowerClaw.isClawOpen = false;

    CHECK(climb(FAULT) == FAULT);
    CHECK_EQ(fake::countCalls("close upper"), 1);
    REQUIRE(!fake::m.calls.empty());
    CHECK_EQ(fake::m.calls.front(), std::string("clawsStopAll"));
    CHECK(fake::indexOf("rodStop") >= 0);
    CHECK_CONTAINS(Serial.output, "Reset the board");
    CHECK_EQ(fake::m.buttonCalls, 0L);

    // Calling it again keeps it stopped and doesn't repeat the message
    size_t outLen = Serial.output.size();
    CHECK(climb(FAULT) == FAULT);
    CHECK_EQ(Serial.output.size(), outLen);
}

TEST_MAIN("climb_no_button", setUp)
