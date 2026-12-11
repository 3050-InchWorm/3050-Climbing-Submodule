/*
 * test_climb_state_machine.cpp - the inchworm cycle (climb_state_machine.cpp)
 *
 * All hardware modules are replaced by fakes (fakes/fake_modules.cpp).
 * climb_state_machine.cpp is #included so its private state (climbingUp,
 * isExtended, photoTakenThisCycle) can be reset between tests.
 *
 * These tests are for a robot with the start button wired
 * (test_climb_no_button.cpp covers USE_START_BUTTON 0).
 */

#define USE_START_BUTTON 1
#include "climb_state_machine.cpp"   // found through -I on the sketch folder

#include "fake_modules.h"
#include "test_framework.h"

static const char *stateName(ClimbingState s) {
    switch (s) {
        case CALIBRATE: return "CALIBRATE";
        case IDLE: return "IDLE";
        case ANCHORED_RETRACTED: return "ANCHORED_RETRACTED";
        case RELEASE_LEAD: return "RELEASE_LEAD";
        case EXTENDING: return "EXTENDING";
        case GRIP_LEAD: return "GRIP_LEAD";
        case ANCHORED_EXTENDED: return "ANCHORED_EXTENDED";
        case RELEASE_TRAIL: return "RELEASE_TRAIL";
        case RETRACTING: return "RETRACTING";
        case GRIP_TRAIL: return "GRIP_TRAIL";
        case CAPTURING_IMAGE: return "CAPTURING_IMAGE";
        case FAULT: return "FAULT";
    }
    return "?";
}
namespace testing {
inline std::string show(const ClimbingState &s) { return stateName(s); }
}  // namespace testing

static void setUp() {
    mock::reset();
    fake::reset();
    climbingUp = true;
    isExtended = false;
    photoTakenThisCycle = false;
    climbComplete = false;
    faultReported = false;
}

// Both claws closed (as after CALIBRATE)
static void bothClawsClosed() {
    upperClaw.isClawOpen = false;
    lowerClaw.isClawOpen = false;
}

// Visit ANCHORED_RETRACTED with a photo, return the state after the height check
static ClimbingState anchorAt(int height) {
    fake::m.height = height;
    CHECK_EQ(climb(ANCHORED_RETRACTED), CAPTURING_IMAGE);
    CHECK_EQ(climb(CAPTURING_IMAGE), ANCHORED_RETRACTED);
    return climb(ANCHORED_RETRACTED);
}

/* ---------------- CALIBRATE / IDLE ---------------- */

TEST(calibrate_closes_both_claws_and_goes_idle) {
    CHECK_EQ(climb(CALIBRATE), IDLE);
    CHECK_EQ(fake::countCalls("close upper"), 1);
    CHECK_EQ(fake::countCalls("close lower"), 1);
    CHECK(!upperClaw.isClawOpen && !lowerClaw.isClawOpen);
    CHECK_CONTAINS(Serial.output, "Ready");
}

TEST(calibrate_resets_direction_to_up) {
    climbingUp = false;
    climb(CALIBRATE);
    CHECK(climbingUp);
}

TEST(retracted_body_starts_from_anchored_retracted) {
    fake::m.body = RETRACTED_MM;
    climb(CALIBRATE);
    fake::m.buttonPresses = {true};
    CHECK_EQ(climb(IDLE), ANCHORED_RETRACTED);
}

TEST(partly_extended_body_starts_from_anchored_extended) {
    fake::m.body = RETRACTED_MM + 30;
    climb(CALIBRATE);
    fake::m.buttonPresses = {true};
    CHECK_EQ(climb(IDLE), ANCHORED_EXTENDED);
}

TEST(idle_waits_for_button) {
    CHECK_EQ(climb(IDLE), IDLE);
    CHECK_EQ(climb(IDLE), IDLE);
    CHECK(fake::m.calls.empty());   // nothing moves while idle
}

TEST(calibrate_faults_if_claw_will_not_close) {
    fake::m.lowerClose = {false};
    CHECK_EQ(climb(CALIBRATE), FAULT);
    CHECK_CONTAINS(Serial.output, "calibration");
}

TEST(calibrate_faults_on_body_sensor_failure) {
    fake::m.bodyFails = true;
    CHECK_EQ(climb(CALIBRATE), FAULT);
}

TEST(calibrate_faults_on_ground_sensor_failure) {
    fake::m.groundFails = true;
    CHECK_EQ(climb(CALIBRATE), FAULT);
}

/* ---------------- photo + height check ---------------- */

TEST(anchored_retracted_takes_a_photo_first) {
    bothClawsClosed();
    fake::m.height = 300;
    fake::m.body = RETRACTED_MM;
    CHECK_EQ(climb(ANCHORED_RETRACTED), CAPTURING_IMAGE);
    CHECK_EQ(climb(CAPTURING_IMAGE), ANCHORED_RETRACTED);
    CHECK_EQ(fake::countCalls("capture h=300 b=40 up"), 1);
    CHECK_EQ(climb(ANCHORED_RETRACTED), RELEASE_LEAD);   // photo done, carry on
}

TEST(one_photo_per_cycle) {
    bothClawsClosed();
    anchorAt(300);
    CHECK_EQ(climb(ANCHORED_RETRACTED), CAPTURING_IMAGE);   // next cycle wants a new one
    CHECK_EQ(fake::m.captures, 1);
}

TEST(capture_failure_faults) {
    fake::m.captureResult = false;
    CHECK_EQ(climb(CAPTURING_IMAGE), FAULT);
    CHECK_CONTAINS(Serial.output, "image capture failed");
}

TEST(height_sensor_failure_at_anchor_faults) {
    bothClawsClosed();
    fake::m.groundFails = true;
    climb(ANCHORED_RETRACTED);
    climb(CAPTURING_IMAGE);
    CHECK_EQ(climb(ANCHORED_RETRACTED), FAULT);
}

TEST(reaching_top_turns_around) {
    bothClawsClosed();
    CHECK_EQ(anchorAt(TOP_HEIGHT_MM), RELEASE_LEAD);
    CHECK(!climbingUp);
    CHECK_CONTAINS(Serial.output, "Top reached");
}

TEST(below_top_keeps_climbing) {
    bothClawsClosed();
    CHECK_EQ(anchorAt(TOP_HEIGHT_MM - 1), RELEASE_LEAD);
    CHECK(climbingUp);
}

TEST(reaching_bottom_while_descending_finishes) {
    bothClawsClosed();
    climbingUp = false;
    CHECK_EQ(anchorAt(BOTTOM_HEIGHT_MM), IDLE);
    CHECK(climbingUp);   // ready for the next run
    CHECK_CONTAINS(Serial.output, "climb complete");
}

TEST(low_height_while_climbing_up_is_not_the_end) {
    bothClawsClosed();
    CHECK_EQ(anchorAt(BOTTOM_HEIGHT_MM - 10), RELEASE_LEAD);
}

/* ---------------- the inchworm moves ---------------- */

TEST(climbing_up_upper_claw_leads) {
    bothClawsClosed();
    CHECK_EQ(climb(RELEASE_LEAD), EXTENDING);
    CHECK_EQ(climb(EXTENDING), GRIP_LEAD);
    CHECK_EQ(climb(GRIP_LEAD), ANCHORED_EXTENDED);
    CHECK_EQ(climb(ANCHORED_EXTENDED), RELEASE_TRAIL);
    CHECK_EQ(climb(RELEASE_TRAIL), RETRACTING);
    CHECK_EQ(climb(RETRACTING), GRIP_TRAIL);
    CHECK_EQ(climb(GRIP_TRAIL), ANCHORED_RETRACTED);

    std::vector<std::string> expected = {
        "open upper", "moveRod extend lowerHolding", "close upper",
        "open lower", "moveRod retract upperHolding", "close lower"};
    CHECK(fake::m.calls == expected);
}

TEST(climbing_down_lower_claw_leads) {
    bothClawsClosed();
    climbingUp = false;
    climb(RELEASE_LEAD);
    climb(EXTENDING);
    climb(GRIP_LEAD);
    climb(ANCHORED_EXTENDED);
    climb(RELEASE_TRAIL);
    climb(RETRACTING);
    climb(GRIP_TRAIL);

    std::vector<std::string> expected = {
        "open lower", "moveRod extend upperHolding", "close lower",
        "open upper", "moveRod retract lowerHolding", "close upper"};
    CHECK(fake::m.calls == expected);
}

TEST(extending_and_retracting_track_body_state) {
    bothClawsClosed();
    climb(EXTENDING);
    CHECK(isExtended);
    climb(RETRACTING);
    CHECK(!isExtended);
}

TEST(never_releases_lead_while_trail_is_open) {
    upperClaw.isClawOpen = false;
    lowerClaw.isClawOpen = true;   // trail (lower) not holding
    CHECK_EQ(climb(RELEASE_LEAD), FAULT);
    CHECK_EQ(fake::countCalls("open upper"), 0);
    CHECK_CONTAINS(Serial.output, "trail claw not holding");
}

TEST(never_releases_trail_while_lead_is_open) {
    upperClaw.isClawOpen = true;   // lead (upper) not holding
    lowerClaw.isClawOpen = false;
    CHECK_EQ(climb(RELEASE_TRAIL), FAULT);
    CHECK_EQ(fake::countCalls("open lower"), 0);
}

TEST(claw_open_failure_faults) {
    bothClawsClosed();
    fake::m.upperOpen = {false};
    CHECK_EQ(climb(RELEASE_LEAD), FAULT);
}

TEST(claw_grip_failure_faults) {
    fake::m.upperClose = {false};
    CHECK_EQ(climb(GRIP_LEAD), FAULT);
    fake::m.lowerClose = {false};
    CHECK_EQ(climb(GRIP_TRAIL), FAULT);
}

TEST(rod_failure_faults) {
    fake::m.rodResults = {false};
    CHECK_EQ(climb(EXTENDING), FAULT);
    fake::m.rodResults = {false};
    CHECK_EQ(climb(RETRACTING), FAULT);
}

/* ---------------- pause ---------------- */

TEST(button_pauses_at_anchored_retracted) {
    bothClawsClosed();
    fake::m.buttonPresses = {true};
    CHECK_EQ(climb(ANCHORED_RETRACTED), IDLE);
}

TEST(button_pauses_at_anchored_extended) {
    bothClawsClosed();
    fake::m.buttonPresses = {true};
    CHECK_EQ(climb(ANCHORED_EXTENDED), IDLE);
}

/* ---------------- FAULT ---------------- */

TEST(fault_stops_motors_clamps_open_claws_and_waits_for_button) {
    upperClaw.isClawOpen = true;
    lowerClaw.isClawOpen = false;
    fake::m.buttonPresses = {false, false, true};

    CHECK_EQ(climb(FAULT), CALIBRATE);

    CHECK_EQ(fake::m.buttonCalls, 3L);
    CHECK_EQ(fake::countCalls("close upper"), 1);
    CHECK_EQ(fake::countCalls("close lower"), 0);   // already closed
    REQUIRE(!fake::m.calls.empty());
    CHECK_EQ(fake::m.calls.front(), std::string("clawsStopAll"));   // motors stop first
    CHECK(fake::indexOf("rodStop") >= 0);
    CHECK_CONTAINS(Serial.output, "Press button");
}

TEST(stop_all_motors_stops_claws_and_rod) {
    stopAllMotors();
    CHECK_EQ(fake::countCalls("clawsStopAll"), 1);
    CHECK_EQ(fake::countCalls("rodStop"), 1);
}

/* ---------------- whole run ---------------- */

TEST(full_climb_to_top_and_back_down) {
    fake::m.height = 100;
    fake::m.body = RETRACTED_MM;
    ClimbingState s = climb(CALIBRATE);
    CHECK_EQ(s, IDLE);
    fake::m.buttonPresses = {true};
    s = climb(IDLE);

    int maxHeight = fake::m.height;
    for (int i = 0; i < 10000 && s != IDLE && s != FAULT; i++) {
        s = climb(s);
        if (fake::m.height > maxHeight) maxHeight = fake::m.height;
    }

    CHECK_EQ(s, IDLE);
    CHECK(maxHeight >= TOP_HEIGHT_MM);
    CHECK(fake::m.height <= BOTTOM_HEIGHT_MM);
    CHECK(!fake::m.bothOpenSeen);                     // never let go with both claws
    CHECK(!upperClaw.isClawOpen && !lowerClaw.isClawOpen);
    // One photo per cycle, plus the one at the final stop
    CHECK_EQ(fake::m.captures, fake::countCalls("moveRod extend lowerHolding") +
                                   fake::countCalls("moveRod extend upperHolding") + 1);
}

TEST_MAIN("climb_state_machine", setUp)
