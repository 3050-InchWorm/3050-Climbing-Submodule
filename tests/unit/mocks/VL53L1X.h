/*
 * VL53L1X.h (test mock of the Pololu library) - body length sensor.
 * Configure what it returns through fake_vl53l1x::s.
 */

#ifndef MOCK_VL53L1X_H
#define MOCK_VL53L1X_H

#include <Arduino.h>
#include <vector>

class VL53L1X {
public:
    enum DistanceMode { Short, Medium, Long, Unknown };
    enum RangeStatus : uint8_t {
        RangeValid = 0,
        SigmaFail = 1,
        SignalFail = 2,
        RangeValidMinRangeClipped = 3,
        OutOfBoundsFail = 4,
        HardwareFail = 5,
        None = 255,
    };
    struct RangingData {
        uint16_t range_mm;
        RangeStatus range_status;
    };

    RangingData ranging_data = {0, None};

    void setTimeout(uint16_t ms);
    bool init(bool io_2v8 = true);
    void setAddress(uint8_t addr);
    bool setDistanceMode(DistanceMode mode);
    bool setMeasurementTimingBudget(uint32_t budgetUs);
    void startContinuous(uint32_t periodMs);
    uint16_t read(bool blocking = true);
    bool timeoutOccurred();
};

namespace fake_vl53l1x {
struct State {
    bool present = true;              // false -> init() fails
    int initCalls = 0;
    std::vector<int> modesAtInit, levelsAtInit;
    std::vector<int> modesAtSetAddress;
    uint8_t address = 0x29;
    VL53L1X::DistanceMode mode = VL53L1X::Unknown;
    uint32_t budgetUs = 0;
    uint32_t periodMs = 0;
    bool continuous = false;
    uint16_t timeoutMs = 0;
    // next reading
    uint16_t reading = 0;
    bool timeout = false;
    VL53L1X::RangeStatus status = VL53L1X::RangeValid;
};
extern State s;
void reset();
}  // namespace fake_vl53l1x

#endif  // MOCK_VL53L1X_H
