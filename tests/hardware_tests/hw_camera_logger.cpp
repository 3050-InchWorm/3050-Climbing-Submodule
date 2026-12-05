// On-robot test: Arducam -> SD card + climb.csv (src/camera_logger.cpp)

#include <SD.h>

#include "hw_tests.h"
#include "hw_util.h"
#include "src/camera_logger.h"
#include "src/config.h"
#include "src/distance_sensors.h"

static bool cameraReady = false;

static long logSize() {
    File f = SD.open("climb.csv");
    if (!f) return 0;
    long size = f.size();
    f.close();
    return size;
}

void hwTestCameraLogger() {
    hwHeader(F("Camera + SD card"));

    if (!cameraReady) {
        Serial.println(F("  Checking camera and mounting SD card (up to a few seconds)..."));
        cameraReady = cameraLoggerInit();
    }
    if (!hwCheck(F("camera answered and SD card mounted"), cameraReady)) {
        Serial.println(F("    See the message above. Camera: CS pin 7, SPI 50-52, power."));
        Serial.println(F("    SD: card inserted and FAT32, CS pin 8, SPI 50-52."));
        return;
    }

    // Use real readings if the sensors are up, otherwise log -1
    bool sensors = hwEnsureDistanceSensors();
    int heightMm = sensors ? readGroundMm() : -1;
    int bodyMm = sensors ? readBodyMm() : -1;

    long sizeBefore = logSize();
    Serial.println(F("  Taking a photo..."));
    unsigned long t0 = millis();
    bool ok = captureImage(heightMm, bodyMm, true);
    unsigned long dt = millis() - t0;

    hwCheck(F("photo captured and saved as a complete JPEG"), ok);
    Serial.print(F("    took "));
    Serial.print(dt);
    Serial.println(F(" ms"));
    hwCheck(F("climb.csv gained a line"), logSize() > sizeBefore);

    Serial.println(F("    Afterwards, open the newest N.jpg on a PC to check it looks right."));
    Serial.println(F("    (This test adds a line to climb.csv - delete it before a real run if you like.)"));
}
