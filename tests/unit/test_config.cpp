/*
 * test_config.cpp - sanity checks on the constants in config.h.
 * These catch typos and impossible settings before they reach the robot.
 */

#include <set>

#include "config.h"
#include "test_framework.h"

static bool isMegaPwmPin(int pin) { return (pin >= 2 && pin <= 13) || (pin >= 44 && pin <= 46); }

TEST(claw_pwm_pins_are_pwm_capable) {
    CHECK(isMegaPwmPin(PWMA));
    CHECK(isMegaPwmPin(PWMB));
}

// START_BUTTON is listed even when USE_START_BUTTON is 0, so the pin stays
// free for when a button is added.
TEST(no_pin_is_used_twice) {
    const int pinList[] = {AIN1, AIN2, PWMA, BIN1, BIN2, PWMB, MOTOR_STBY,
                           XSHUT_GROUND, XSHUT_BODY, CLAW_SWITCH_UPPER, CLAW_SWITCH_LOWER,
                           CAM_CS, SD_CS, SPI_HW_SS, STEP_PIN, DIR_PIN, START_BUTTON};
    std::set<int> seen;
    for (int p : pinList) {
        if (!seen.insert(p).second) testing::fail(__FILE__, __LINE__, "pin " + std::to_string(p) + " used twice");
    }
}

TEST(no_pin_collides_with_spi_or_i2c_bus) {
    const int pinList[] = {AIN1, AIN2, PWMA, BIN1, BIN2, PWMB, MOTOR_STBY, XSHUT_GROUND,
                           XSHUT_BODY, CAM_CS, SD_CS, STEP_PIN, DIR_PIN, START_BUTTON};
    for (int p : pinList) {
        CHECK(p != 20 && p != 21);            // I2C SDA / SCL
        CHECK(p != 50 && p != 51 && p != 52); // SPI MISO / MOSI / SCK
    }
}

TEST(sensor_addresses_differ) {
    CHECK(BODY_SENSOR_ADDR != GROUND_SENSOR_ADDR);
    CHECK_EQ(GROUND_SENSOR_ADDR, 0x29);   // VL53L0X stays at its power-on address
}

TEST(claw_grip_is_gentler_than_travel) {
    CHECK(CLAW_GRIP_PWM < CLAW_TRAVEL_PWM);
    CHECK(CLAW_GRIP_PWM > 0);
    CHECK(CLAW_OPEN_PWM > 0);
}

TEST(microsteps_is_a_power_of_two) {
    CHECK(MICROSTEPS >= 1);
    CHECK((MICROSTEPS & (MICROSTEPS - 1)) == 0);
}

TEST(step_timing_meets_driver_minimums) {
    CHECK(STEP_HIGH_US >= 3);   // opto-isolated drivers need >= ~2.5 us
    CHECK(STEP_LOW_US >= 3);
    CHECK(DIR_SETUP_US >= 5);
    CHECK_EQ(STEP_PERIOD_US, (unsigned long)STEP_HIGH_US + STEP_LOW_US);
}

TEST(step_counts_are_sensible) {
    CHECK_EQ(MAX_STROKE_STEPS, MAX_STROKE_FULL_STEPS * MICROSTEPS);
    CHECK(STEPS_PER_CHECK > 0);
    // One burst takes about ROD_CHECK_MS (or one step, if a step is longer).
    CHECK((unsigned long)STEPS_PER_CHECK * STEP_PERIOD_US <= ROD_CHECK_MS * 1000UL ||
          STEPS_PER_CHECK == 1);
    CHECK(STEPS_PER_CHECK <= MAX_STROKE_STEPS);
}

TEST(body_limits_are_sensible) {
    CHECK(RETRACTED_MM >= 40);   // VL53L1X can't range much closer
    CHECK(EXTENDED_MM > RETRACTED_MM);
}

TEST(height_limits_are_sensible) {
    CHECK(BOTTOM_HEIGHT_MM < TOP_HEIGHT_MM);
    CHECK(TOP_HEIGHT_MM <= 1500);   // VL53L0X long-range limit on a good target
    CHECK(SLIP_TOLERANCE_MM > 0);
}

TEST_MAIN("config", nullptr)
