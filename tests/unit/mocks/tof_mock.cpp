// Fake implementations of the two time-of-flight sensor libraries.
#include <Adafruit_VL53L0X.h>
#include <VL53L1X.h>

namespace fake_vl53l1x {
State s;
void reset() { s = State(); }
}  // namespace fake_vl53l1x

namespace fake_vl53l0x {
State s;
void reset() { s = State(); }
}  // namespace fake_vl53l0x

/* ---------------- VL53L1X ---------------- */

void VL53L1X::setTimeout(uint16_t ms) { fake_vl53l1x::s.timeoutMs = ms; }

bool VL53L1X::init(bool) {
    fake_vl53l1x::s.initCalls++;
    fake_vl53l1x::s.modesAtInit = mock::snapshotModes();
    fake_vl53l1x::s.levelsAtInit = mock::snapshotLevels();
    return fake_vl53l1x::s.present;
}

void VL53L1X::setAddress(uint8_t addr) {
    fake_vl53l1x::s.address = addr;
    fake_vl53l1x::s.modesAtSetAddress = mock::snapshotModes();
}

bool VL53L1X::setDistanceMode(DistanceMode mode) {
    fake_vl53l1x::s.mode = mode;
    return true;
}

bool VL53L1X::setMeasurementTimingBudget(uint32_t budgetUs) {
    fake_vl53l1x::s.budgetUs = budgetUs;
    return true;
}

void VL53L1X::startContinuous(uint32_t periodMs) {
    fake_vl53l1x::s.continuous = true;
    fake_vl53l1x::s.periodMs = periodMs;
}

uint16_t VL53L1X::read(bool) {
    ranging_data.range_mm = fake_vl53l1x::s.reading;
    ranging_data.range_status = fake_vl53l1x::s.status;
    return fake_vl53l1x::s.reading;
}

bool VL53L1X::timeoutOccurred() { return fake_vl53l1x::s.timeout; }

/* ---------------- VL53L0X ---------------- */

boolean Adafruit_VL53L0X::begin(uint8_t i2c_addr, boolean, TwoWire *, VL53L0X_Sense_config_t cfg) {
    fake_vl53l0x::s.beginCalls++;
    fake_vl53l0x::s.beginAddress = i2c_addr;
    fake_vl53l0x::s.senseConfig = cfg;
    fake_vl53l0x::s.modesAtBegin = mock::snapshotModes();
    return fake_vl53l0x::s.present;
}

int8_t Adafruit_VL53L0X::rangingTest(VL53L0X_RangingMeasurementData_t *data, boolean) {
    fake_vl53l0x::s.rangingCalls++;
    data->RangeMilliMeter = fake_vl53l0x::s.mm;
    data->RangeStatus = fake_vl53l0x::s.status;
    return 0;
}
