/*
 * test_distance_sensors.cpp - VL53L1X + VL53L0X start-up and readings
 * (distance_sensors.cpp)
 */

#include <Adafruit_VL53L0X.h>
#include <VL53L1X.h>
#include <Wire.h>

#include "config.h"
#include "distance_sensors.h"
#include "test_framework.h"

static void setUp() {
    mock::reset();
    fake_vl53l1x::reset();
    fake_vl53l0x::reset();
}

TEST(init_succeeds_when_both_sensors_present) { CHECK(initDistanceSensors()); }

TEST(init_sets_an_i2c_timeout_so_a_bad_bus_cannot_freeze_the_robot) {
    initDistanceSensors();
    CHECK(Wire.timeoutUs > 0);
    CHECK(Wire.resetOnTimeout);
}

TEST(body_sensor_is_woken_alone) {
    initDistanceSensors();
    auto &b = fake_vl53l1x::s;
    REQUIRE(b.initCalls == 1);
    CHECK_EQ(b.modesAtInit[XSHUT_BODY], INPUT);      // released -> awake
    CHECK_EQ(b.modesAtInit[XSHUT_GROUND], OUTPUT);   // ground held in shutdown...
    CHECK_EQ(b.levelsAtInit[XSHUT_GROUND], LOW);     // ...by driving it LOW
}

TEST(body_sensor_moves_address_before_ground_wakes) {
    initDistanceSensors();
    auto &b = fake_vl53l1x::s;
    CHECK_EQ(b.address, BODY_SENSOR_ADDR);
    REQUIRE(!b.modesAtSetAddress.empty());
    CHECK_EQ(b.modesAtSetAddress[XSHUT_GROUND], OUTPUT);
}

TEST(body_sensor_configured_for_short_range_continuous) {
    initDistanceSensors();
    auto &b = fake_vl53l1x::s;
    CHECK_EQ(b.mode, VL53L1X::Short);
    CHECK_EQ(b.budgetUs, 33000u);
    CHECK(b.continuous);
    CHECK_EQ(b.periodMs, 40u);
    CHECK(b.timeoutMs > 0);
}

TEST(ground_sensor_starts_at_default_address_in_long_range_mode) {
    initDistanceSensors();
    auto &g = fake_vl53l0x::s;
    REQUIRE(g.beginCalls == 1);
    CHECK_EQ(g.beginAddress, (int)GROUND_SENSOR_ADDR);
    CHECK_EQ(g.senseConfig, (int)Adafruit_VL53L0X::VL53L0X_SENSE_LONG_RANGE);
    CHECK_EQ(g.modesAtBegin[XSHUT_GROUND], INPUT);   // woken before begin()
}

TEST(xshut_pins_are_never_driven_high) {
    initDistanceSensors();
    CHECK(!mock::everWrote(XSHUT_BODY, HIGH));
    CHECK(!mock::everWrote(XSHUT_GROUND, HIGH));
}

TEST(init_fails_if_body_sensor_missing) {
    fake_vl53l1x::s.present = false;
    CHECK(!initDistanceSensors());
    CHECK_EQ(fake_vl53l0x::s.beginCalls, 0);
    CHECK_CONTAINS(Serial.output, "VL53L1X");
}

TEST(init_fails_if_ground_sensor_missing) {
    fake_vl53l0x::s.present = false;
    CHECK(!initDistanceSensors());
    CHECK_CONTAINS(Serial.output, "VL53L0X");
}

TEST(read_body_returns_mm_when_valid) {
    fake_vl53l1x::s.reading = 87;
    CHECK_EQ(readBodyMm(), 87);
}

TEST(read_body_returns_minus_one_on_timeout) {
    fake_vl53l1x::s.reading = 87;
    fake_vl53l1x::s.timeout = true;
    CHECK_EQ(readBodyMm(), -1);
}

TEST(read_body_returns_minus_one_on_bad_range_status) {
    fake_vl53l1x::s.reading = 87;
    fake_vl53l1x::s.status = VL53L1X::SignalFail;
    CHECK_EQ(readBodyMm(), -1);
    fake_vl53l1x::s.status = VL53L1X::OutOfBoundsFail;
    CHECK_EQ(readBodyMm(), -1);
}

TEST(read_ground_returns_mm_when_valid) {
    fake_vl53l0x::s.mm = 640;
    fake_vl53l0x::s.status = 0;
    CHECK_EQ(readGroundMm(), 640);
}

TEST(read_ground_returns_minus_one_when_out_of_range) {
    fake_vl53l0x::s.mm = 8190;
    fake_vl53l0x::s.status = 4;
    CHECK_EQ(readGroundMm(), -1);
}

TEST(read_ground_returns_minus_one_on_any_failed_status) {
    fake_vl53l0x::s.mm = 640;
    for (uint8_t status = 1; status <= 3; status++) {   // sigma, signal, min range fail
        fake_vl53l0x::s.status = status;
        CHECK_EQ(readGroundMm(), -1);
    }
}

TEST_MAIN("distance_sensors", setUp)
