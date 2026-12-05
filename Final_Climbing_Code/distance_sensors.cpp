#include "distance_sensors.h"
#include "config.h"

#include <Wire.h>
#include <Adafruit_VL53L0X.h>
#include <VL53L1X.h>

static Adafruit_VL53L0X groundSensor;
static VL53L1X bodySensor;

// I2C transaction time limit. The AVR Wire library has no timeout by default,
// so a wiring/power fault on SDA/SCL would otherwise freeze the program.
static const uint32_t I2C_TIMEOUT_US = 25000;

bool initDistanceSensors() {
    Wire.setWireTimeout(I2C_TIMEOUT_US, true);   // true = reset the I2C hardware on timeout

    // Hold both in shutdown (never drive XSHUT HIGH - see header)
    pinMode(XSHUT_GROUND, OUTPUT);
    pinMode(XSHUT_BODY, OUTPUT);
    digitalWrite(XSHUT_GROUND, LOW);
    digitalWrite(XSHUT_BODY, LOW);
    delay(10);

    // 1. VL53L1X (body): wake, move to its own address, set short mode
    pinMode(XSHUT_BODY, INPUT);   // breakout pull-up wakes it
    delay(10);
    bodySensor.setTimeout(500);
    if (!bodySensor.init()) {
        Serial.println(F("Body sensor (VL53L1X) not found"));
        return false;
    }
    bodySensor.setAddress(BODY_SENSOR_ADDR);
    // Short mode: up to ~1.3 m, best resistance to ambient light
    bodySensor.setDistanceMode(VL53L1X::Short);
    bodySensor.setMeasurementTimingBudget(33000);   // microseconds
    bodySensor.startContinuous(40);                 // ms between readings

    // 2. VL53L0X (ground): wake, keep default address, long-range mode
    pinMode(XSHUT_GROUND, INPUT);
    delay(10);
    if (!groundSensor.begin(GROUND_SENSOR_ADDR, false, &Wire,
                            Adafruit_VL53L0X::VL53L0X_SENSE_LONG_RANGE)) {
        Serial.println(F("Ground sensor (VL53L0X) not found"));
        return false;
    }
    return true;
}

int readBodyMm() {
    uint16_t mm = bodySensor.read();   // waits for the next continuous reading
    if (bodySensor.timeoutOccurred()) return -1;
    if (bodySensor.ranging_data.range_status != VL53L1X::RangeValid) return -1;
    return (int)mm;
}

int readGroundMm() {
    VL53L0X_RangingMeasurementData_t m;
    groundSensor.rangingTest(&m, false);
    // 0 = valid. 1 sigma fail, 2 signal fail, 3 min range fail, 4 out of range.
    if (m.RangeStatus != 0) return -1;
    return m.RangeMilliMeter;
}
