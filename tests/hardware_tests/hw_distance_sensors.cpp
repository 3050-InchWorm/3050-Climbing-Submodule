// On-robot test: VL53L1X body sensor + VL53L0X ground sensor
// (src/distance_sensors.cpp)

#include "hw_tests.h"
#include "hw_util.h"
#include "src/config.h"
#include "src/distance_sensors.h"

static bool sensorsReady = false;

bool hwEnsureDistanceSensors() {
    if (!sensorsReady) {
        Serial.println(F("  Starting distance sensors over I2C..."));
        sensorsReady = initDistanceSensors();
    }
    return sensorsReady;
}

struct Stats {
    int valid;
    int minMm;
    int maxMm;
    long sumMm;
};

static Stats sample(int (*read)(), int n) {
    Stats s = {0, 32767, -1, 0};
    for (int i = 0; i < n; i++) {
        int mm = read();
        if (mm >= 0) {
            s.valid++;
            s.sumMm += mm;
            if (mm < s.minMm) s.minMm = mm;
            if (mm > s.maxMm) s.maxMm = mm;
        }
        delay(50);
    }
    return s;
}

static void printStats(const __FlashStringHelper *label, const Stats &s, int n) {
    Serial.print(F("    "));
    Serial.print(label);
    Serial.print(F(": "));
    Serial.print(s.valid);
    Serial.print('/');
    Serial.print(n);
    Serial.print(F(" valid"));
    if (s.valid > 0) {
        Serial.print(F(", min "));
        Serial.print(s.minMm);
        Serial.print(F(" / avg "));
        Serial.print(s.sumMm / s.valid);
        Serial.print(F(" / max "));
        Serial.print(s.maxMm);
        Serial.print(F(" mm"));
    }
    Serial.println();
}

void hwTestDistanceSensors() {
    hwHeader(F("Distance sensors"));

    sensorsReady = false;   // always re-run start-up in this test
    if (!hwCheck(F("both sensors found and addressed (VL53L1X -> 0x30, VL53L0X at 0x29)"),
                 hwEnsureDistanceSensors())) {
        Serial.println(F("    Check wiring: SDA 20, SCL 21, XSHUT 28 (ground) / 29 (body), power."));
        return;
    }

    const int N = 20;
    Serial.println(F("  Keep the robot still while sampling..."));

    Serial.println(F("  Reading body sensor..."));
    Stats body = sample(readBodyMm, N);
    printStats(F("body  "), body, N);
    hwCheck(F("body: every reading valid"), body.valid == N);
    hwCheck(F("body: steady (spread <= 10 mm)"), body.valid > 0 && body.maxMm - body.minMm <= 10);
    hwCheckByEye(F("body: does the avg match a ruler measurement (within ~10 mm)?"));

    Serial.println(F("  Reading ground sensor..."));
    Stats ground = sample(readGroundMm, N);
    printStats(F("ground"), ground, N);
    hwCheck(F("ground: every reading valid"), ground.valid == N);
    hwCheck(F("ground: steady (spread <= 20 mm)"), ground.valid > 0 && ground.maxMm - ground.minMm <= 20);
    hwCheckByEye(F("ground: does the avg match the height above the floor (within ~20 mm)?"));
}

void hwLiveSensorView() {
    hwHeader(F("Live sensor readings (type any key to stop)"));
    if (!hwEnsureDistanceSensors()) {
        Serial.println(F("  Sensors did not start."));
        return;
    }
    Serial.println(F("  Use this to set RETRACTED_MM / EXTENDED_MM / heights in config.h."));
    while (!hwKeyPressed()) {
        Serial.print(F("  body "));
        Serial.print(readBodyMm());
        Serial.print(F(" mm    ground "));
        Serial.print(readGroundMm());
        Serial.println(F(" mm"));
        delay(200);
    }
}
