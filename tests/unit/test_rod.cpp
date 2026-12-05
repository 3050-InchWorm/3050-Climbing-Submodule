/*
 * test_rod.cpp - stepper body extension (rod.cpp)
 *
 * The distance sensors are replaced by a small simulation: every STEP pulse
 * moves the body by 1/STEPS_PER_MM mm in the direction set by DIR, and
 * readBodyMm() reports the resulting length.
 */

#include <functional>

#include "config.h"
#include "distance_sensors.h"
#include "rod.h"
#include "test_framework.h"

static const long STEPS_PER_MM = 100;   // simulated lead screw

static long netSteps;
static long totalSteps;
static int bodyStartMm;
static bool jammed;
static int bodyReads, groundReads;
static int failBodyOnRead;                  // -1 = never
static std::function<int()> ground;

int readBodyMm() {
    bodyReads++;
    if (bodyReads == failBodyOnRead) return -1;
    return bodyStartMm + static_cast<int>(netSteps / STEPS_PER_MM);
}

int readGroundMm() {
    groundReads++;
    return ground ? ground() : 500;
}

bool initDistanceSensors() { return true; }

static void setUp() {
    mock::reset();
    rodInit();
    netSteps = totalSteps = 0;
    bodyStartMm = RETRACTED_MM;
    jammed = false;
    bodyReads = groundReads = 0;
    failBodyOnRead = -1;
    ground = nullptr;
    mock::writeHook = [](uint8_t pin, int oldV, int newV) {
        if (pin == STEP_PIN && oldV == LOW && newV == HIGH) {
            totalSteps++;
            if (!jammed) netSteps += (mock::pins.level[DIR_PIN] == HIGH) ? 1 : -1;
        }
    };
    mock::events.clear();
}

static long stepsFor(int mm) {
    long needed = mm * STEPS_PER_MM;
    return ((needed + STEPS_PER_CHECK - 1) / STEPS_PER_CHECK) * STEPS_PER_CHECK;   // whole bursts
}

TEST(init_sets_step_and_dir_outputs_with_step_low) {
    mock::reset();
    rodInit();
    CHECK_EQ(mock::pins.mode[STEP_PIN], OUTPUT);
    CHECK_EQ(mock::pins.mode[DIR_PIN], OUTPUT);
    CHECK_EQ(mock::pins.level[STEP_PIN], LOW);
}

TEST(extend_sets_dir_high_and_stops_at_extended_limit) {
    CHECK(moveRod(true, false));
    CHECK_EQ(mock::pins.level[DIR_PIN], HIGH);
    CHECK_EQ(totalSteps, stepsFor(EXTENDED_MM - RETRACTED_MM));
    CHECK(bodyStartMm + netSteps / STEPS_PER_MM >= EXTENDED_MM);
    CHECK_EQ(mock::pins.level[STEP_PIN], LOW);
}

TEST(retract_sets_dir_low_and_stops_at_retracted_limit) {
    bodyStartMm = EXTENDED_MM;
    CHECK(moveRod(false, false));
    CHECK_EQ(mock::pins.level[DIR_PIN], LOW);
    CHECK_EQ(totalSteps, stepsFor(EXTENDED_MM - RETRACTED_MM));
    CHECK(bodyStartMm + netSteps / STEPS_PER_MM <= RETRACTED_MM);
}

TEST(already_at_target_takes_no_steps) {
    bodyStartMm = EXTENDED_MM + 5;
    CHECK(moveRod(true, false));
    CHECK_EQ(totalSteps, 0L);
}

TEST(steps_in_bursts_with_a_sensor_check_between) {
    CHECK(moveRod(true, false));
    long bursts = totalSteps / STEPS_PER_CHECK;
    CHECK_EQ(totalSteps % STEPS_PER_CHECK, 0L);
    CHECK_EQ((long)bodyReads, bursts + 1);   // one check before each burst, plus the final one
}

TEST(dir_settles_before_first_step) {
    CHECK(moveRod(true, false));
    auto dir = mock::eventsFor(DIR_PIN, mock::DIGITAL_WRITE);
    auto step = mock::eventsFor(STEP_PIN, mock::DIGITAL_WRITE);
    REQUIRE(!dir.empty());
    REQUIRE(!step.empty());
    CHECK(step[0].us - dir.back().us >= DIR_SETUP_US);
}

TEST(step_pulse_width_and_period_match_config) {
    CHECK(moveRod(true, false));
    auto step = mock::eventsFor(STEP_PIN, mock::DIGITAL_WRITE);
    REQUIRE(step.size() >= 4);
    // step[0] = HIGH, step[1] = LOW, step[2] = HIGH ... within the first burst
    CHECK_EQ(step[0].value, HIGH);
    CHECK_EQ(step[1].us - step[0].us, (unsigned long long)STEP_PULSE_US);
    CHECK_EQ(step[2].us - step[0].us, (unsigned long long)STEP_PERIOD_US);
}

TEST(jam_fails_at_stroke_limit) {
    jammed = true;
    CHECK(!moveRod(true, false));
    CHECK(totalSteps >= MAX_STROKE_STEPS);
    CHECK(totalSteps < MAX_STROKE_STEPS + STEPS_PER_CHECK);
    CHECK_CONTAINS(Serial.output, "stroke limit");
}

TEST(body_sensor_failure_stops_the_move) {
    failBodyOnRead = 3;
    CHECK(!moveRod(true, false));
    CHECK_EQ(totalSteps, 2L * STEPS_PER_CHECK);   // two bursts, then the failed read
    CHECK_CONTAINS(Serial.output, "body sensor");
}

TEST(lower_holding_detects_slip) {
    // Ground height drifts 10 mm per burst while the lower claw should be still.
    ground = [] { return 500 + static_cast<int>(10 * (totalSteps / STEPS_PER_CHECK)); };
    CHECK(!moveRod(true, true));
    CHECK_EQ(totalSteps, 3L * STEPS_PER_CHECK);   // 30 mm > SLIP_TOLERANCE_MM after 3 bursts
    CHECK_CONTAINS(Serial.output, "slipping");
}

TEST(lower_holding_allows_drift_within_tolerance) {
    ground = [] { return 500 + (totalSteps > 0 ? SLIP_TOLERANCE_MM : 0); };
    CHECK(moveRod(true, true));
}

TEST(lower_holding_ground_failure_at_start_takes_no_steps) {
    ground = [] { return -1; };
    CHECK(!moveRod(true, true));
    CHECK_EQ(totalSteps, 0L);
    CHECK_CONTAINS(Serial.output, "ground sensor");
}

TEST(lower_holding_ground_failure_mid_move_stops) {
    ground = [] { return groundReads >= 4 ? -1 : 500; };
    CHECK(!moveRod(true, true));
    CHECK(totalSteps > 0);
    CHECK_CONTAINS(Serial.output, "ground sensor");
}

TEST(upper_holding_ignores_ground_sensor) {
    ground = [] { return -1; };   // would fail if it were read
    CHECK(moveRod(true, false));
    CHECK_EQ(groundReads, 0);
}

TEST(stop_drives_step_low) {
    digitalWrite(STEP_PIN, HIGH);
    rodStop();
    CHECK_EQ(mock::pins.level[STEP_PIN], LOW);
}

TEST_MAIN("rod", setUp)
