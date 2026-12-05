/*
 * test_main.cpp - setup() and loop() in Final_Climbing_Code.ino
 *
 * The .ino is #included as C++. The modules are fakes, and climb() /
 * stopAllMotors() are defined here so setup() and loop() can be checked on
 * their own.
 */

#include "Final_Climbing_Code.ino"   // found through -I on the sketch folder

#include "fake_modules.h"
#include "test_framework.h"

static std::vector<ClimbingState> climbInputs;
static std::deque<ClimbingState> climbReturns;

ClimbingState climb(ClimbingState state) {
    climbInputs.push_back(state);
    if (climbReturns.empty()) return state;
    ClimbingState next = climbReturns.front();
    climbReturns.pop_front();
    return next;
}

void stopAllMotors() { fake::m.calls.push_back("stopAllMotors"); }

static void setUp() {
    mock::reset();
    fake::reset();
    climbInputs.clear();
    climbReturns.clear();
    currentState = CALIBRATE;
}

TEST(setup_opens_serial_at_115200) {
    setup();
    CHECK_EQ(Serial.baud, 115200UL);
}

TEST(setup_configures_pins_then_stops_motors_before_anything_else) {
    setup();
    int rod = fake::indexOf("rodInit");
    int claw = fake::indexOf("clawInit");
    int button = fake::indexOf("buttonInit");
    int stop = fake::indexOf("stopAllMotors");
    REQUIRE(rod >= 0 && claw >= 0 && button >= 0 && stop >= 0);
    CHECK(rod < stop);
    CHECK(claw < stop);
    CHECK(stop < fake::indexOf("initDistanceSensors"));
    CHECK(stop < fake::indexOf("cameraLoggerInit"));
}

TEST(setup_starts_i2c_before_distance_sensors) {
    setup();
    CHECK(fake::m.wireBegunBeforeDistInit);
}

TEST(healthy_start_calibrates) {
    setup();
    loop();
    REQUIRE(climbInputs.size() == 1);
    CHECK(climbInputs[0] == CALIBRATE);
}

TEST(missing_distance_sensor_starts_in_fault) {
    fake::m.distInitResult = false;
    setup();
    loop();
    REQUIRE(climbInputs.size() == 1);
    CHECK(climbInputs[0] == FAULT);
}

TEST(missing_sd_card_starts_in_fault) {
    fake::m.camInitResult = false;
    setup();
    loop();
    REQUIRE(climbInputs.size() == 1);
    CHECK(climbInputs[0] == FAULT);
}

TEST(loop_feeds_each_result_into_the_next_call) {
    setup();
    climbReturns = {IDLE, ANCHORED_RETRACTED, CAPTURING_IMAGE};
    loop();
    loop();
    loop();
    loop();
    REQUIRE(climbInputs.size() == 4);
    CHECK(climbInputs[0] == CALIBRATE);
    CHECK(climbInputs[1] == IDLE);
    CHECK(climbInputs[2] == ANCHORED_RETRACTED);
    CHECK(climbInputs[3] == CAPTURING_IMAGE);
}

TEST_MAIN("main sketch (setup/loop)", setUp)
