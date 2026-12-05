/*
 * Adafruit_VL53L0X.h (test mock) - ground height sensor.
 * Configure what it returns through fake_vl53l0x::s.
 */

#ifndef MOCK_ADAFRUIT_VL53L0X_H
#define MOCK_ADAFRUIT_VL53L0X_H

#include <Arduino.h>
#include <Wire.h>
#include <vector>

#define VL53L0X_I2C_ADDR 0x29

typedef struct {
    uint32_t TimeStamp;
    uint32_t MeasurementTimeUsec;
    uint16_t RangeMilliMeter;
    uint16_t RangeDMaxMilliMeter;
    uint8_t RangeStatus;
} VL53L0X_RangingMeasurementData_t;

class Adafruit_VL53L0X {
public:
    enum VL53L0X_Sense_config_t {
        VL53L0X_SENSE_DEFAULT = 0,
        VL53L0X_SENSE_LONG_RANGE,
        VL53L0X_SENSE_HIGH_SPEED,
        VL53L0X_SENSE_HIGH_ACCURACY
    };

    boolean begin(uint8_t i2c_addr = VL53L0X_I2C_ADDR, boolean debug = false,
                  TwoWire *i2c = &Wire, VL53L0X_Sense_config_t vl_config = VL53L0X_SENSE_DEFAULT);
    int8_t rangingTest(VL53L0X_RangingMeasurementData_t *data, boolean debug = false);
};

namespace fake_vl53l0x {
struct State {
    bool present = true;   // false -> begin() fails
    int beginCalls = 0;
    int beginAddress = -1;
    int senseConfig = -1;
    std::vector<int> modesAtBegin;
    int rangingCalls = 0;
    // next reading
    uint16_t mm = 0;
    uint8_t status = 0;    // 0 = valid, 4 = out of range
};
extern State s;
void reset();
}  // namespace fake_vl53l0x

#endif  // MOCK_ADAFRUIT_VL53L0X_H
