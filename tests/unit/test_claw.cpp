/*
 * test_claw.cpp - TB6612FNG claw driver (claw.cpp)
 */

#include "claw.h"
#include "config.h"
#include "test_framework.h"

static void setUp() {
    mock::reset();
    upperClaw.isClawOpen = true;
    lowerClaw.isClawOpen = true;
}

static unsigned long long msSince(unsigned long long t0, const mock::Event &e) { return (e.us - t0) / 1000ULL; }

TEST(init_sets_all_driver_pins_to_output) {
    clawInit();
    const uint8_t driverPins[] = {AIN1, AIN2, PWMA, BIN1, BIN2, PWMB, MOTOR_STBY};
    for (uint8_t p : driverPins) CHECK_EQ(mock::pins.mode[p], OUTPUT);
}

TEST(claws_use_the_right_driver_channels) {
    CHECK_EQ(upperClaw.in1, AIN1);
    CHECK_EQ(upperClaw.in2, AIN2);
    CHECK_EQ(upperClaw.pwm, PWMA);
    CHECK_EQ(lowerClaw.in1, BIN1);
    CHECK_EQ(lowerClaw.in2, BIN2);
    CHECK_EQ(lowerClaw.pwm, PWMB);
#if !USE_CLAW_SWITCHES
    CHECK_EQ(upperClaw.closedSwitchPin, -1);
    CHECK_EQ(lowerClaw.closedSwitchPin, -1);
#endif
}

TEST(close_runs_travel_then_grip_then_coasts) {
    unsigned long long t0 = mock::nowUs;
    CHECK(closeClaw(&upperClaw));

    auto pwm = mock::eventsFor(PWMA, mock::ANALOG_WRITE);
    REQUIRE(pwm.size() == 3);
    CHECK_EQ(pwm[0].value, (int)CLAW_TRAVEL_PWM);
    CHECK_EQ(msSince(t0, pwm[0]), 0ULL);
    CHECK_EQ(pwm[1].value, (int)CLAW_GRIP_PWM);
    CHECK_EQ(msSince(t0, pwm[1]), (unsigned long long)CLAW_TRAVEL_MS);
    CHECK_EQ(pwm[2].value, 0);
    CHECK_EQ(msSince(t0, pwm[2]), (unsigned long long)(CLAW_TRAVEL_MS + CLAW_GRIP_MS));

    CHECK(!upperClaw.isClawOpen);
}

TEST(close_drives_in1_high_in2_low_with_driver_enabled) {
    unsigned long long t0 = mock::nowUs;
    closeClaw(&upperClaw);
    unsigned long long mid = t0 + 1000ULL * CLAW_TRAVEL_MS / 2;
    CHECK_EQ(mock::levelAt(AIN1, mid), HIGH);
    CHECK_EQ(mock::levelAt(AIN2, mid), LOW);
    CHECK_EQ(mock::levelAt(MOTOR_STBY, mid), HIGH);
}

TEST(open_drives_in1_low_in2_high_then_coasts) {
    upperClaw.isClawOpen = false;
    unsigned long long t0 = mock::nowUs;
    CHECK(openClaw(&upperClaw));

    auto pwm = mock::eventsFor(PWMA, mock::ANALOG_WRITE);
    REQUIRE(pwm.size() == 2);
    CHECK_EQ(pwm[0].value, (int)CLAW_OPEN_PWM);
    CHECK_EQ(pwm[1].value, 0);
    CHECK_EQ(msSince(t0, pwm[1]), (unsigned long long)CLAW_OPEN_MS);

    unsigned long long mid = t0 + 1000ULL * CLAW_OPEN_MS / 2;
    CHECK_EQ(mock::levelAt(AIN1, mid), LOW);
    CHECK_EQ(mock::levelAt(AIN2, mid), HIGH);
    CHECK(upperClaw.isClawOpen);
}

TEST(after_a_move_the_channel_coasts) {
    closeClaw(&lowerClaw);
    CHECK_EQ(mock::pins.pwm[PWMB], 0);
    CHECK_EQ(mock::pins.level[BIN1], LOW);
    CHECK_EQ(mock::pins.level[BIN2], LOW);
}

TEST(moving_one_claw_does_not_touch_the_other) {
    closeClaw(&upperClaw);
    openClaw(&upperClaw);
    CHECK(mock::eventsFor(BIN1, mock::DIGITAL_WRITE).empty());
    CHECK(mock::eventsFor(BIN2, mock::DIGITAL_WRITE).empty());
    CHECK(mock::eventsFor(PWMB, mock::ANALOG_WRITE).empty());
    CHECK(lowerClaw.isClawOpen);   // unchanged
}

TEST(stop_all_coasts_both_and_enters_standby) {
    digitalWrite(MOTOR_STBY, HIGH);
    digitalWrite(AIN1, HIGH);
    digitalWrite(BIN2, HIGH);
    analogWrite(PWMA, 200);
    analogWrite(PWMB, 200);

    clawsStopAll();

    CHECK_EQ(mock::pins.level[MOTOR_STBY], LOW);
    CHECK_EQ(mock::pins.pwm[PWMA], 0);
    CHECK_EQ(mock::pins.pwm[PWMB], 0);
    const uint8_t dirPins[] = {AIN1, AIN2, BIN1, BIN2};
    for (uint8_t p : dirPins) CHECK_EQ(mock::pins.level[p], LOW);
}

/* ---- claw-closed switch logic (a Claw with a switch pin, independent of
 *      USE_CLAW_SWITCHES) ---- */

TEST(switch_ends_travel_early_then_still_grips) {
    Claw c = {AIN1, AIN2, PWMA, CLAW_SWITCH_UPPER, true};
    unsigned long long t0 = mock::nowUs;
    unsigned long long closesAt = t0 + 800000ULL;   // switch closes after 800 ms
    mock::readHook = [&](uint8_t pin) {
        return (pin == CLAW_SWITCH_UPPER && mock::nowUs >= closesAt) ? LOW : HIGH;
    };

    CHECK(closeClaw(&c));
    auto pwm = mock::eventsFor(PWMA, mock::ANALOG_WRITE);
    REQUIRE(pwm.size() == 3);
    CHECK_EQ(msSince(t0, pwm[1]), 800ULL);                                    // grip starts at the switch
    CHECK_EQ(msSince(t0, pwm[2]), (unsigned long long)(800 + CLAW_GRIP_MS));  // full grip time
    CHECK(!c.isClawOpen);
}

TEST(close_fails_if_switch_never_closes) {
    Claw c = {AIN1, AIN2, PWMA, CLAW_SWITCH_UPPER, true};
    mock::readHook = [](uint8_t) { return HIGH; };
    CHECK(!closeClaw(&c));
    CHECK(c.isClawOpen);                 // not marked as holding
    CHECK_EQ(mock::pins.pwm[PWMA], 0);   // but the motor is still stopped
}

TEST(open_fails_if_switch_stays_closed) {
    Claw c = {AIN1, AIN2, PWMA, CLAW_SWITCH_UPPER, false};
    mock::readHook = [](uint8_t) { return LOW; };
    CHECK(!openClaw(&c));
    CHECK(!c.isClawOpen);
}

TEST(open_succeeds_when_switch_releases) {
    Claw c = {AIN1, AIN2, PWMA, CLAW_SWITCH_UPPER, false};
    mock::readHook = [](uint8_t) { return HIGH; };
    CHECK(openClaw(&c));
    CHECK(c.isClawOpen);
}

TEST_MAIN("claw", setUp)
