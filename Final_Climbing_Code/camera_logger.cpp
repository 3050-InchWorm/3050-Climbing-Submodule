#include "camera_logger.h"
#include "config.h"

#include <SD.h>
#include <SPI.h>
#include "Arducam_Mega.h"

static Arducam_Mega myCAM(CAM_CS);
static uint16_t imageCount = 0;
static char imageName[13] = {0};   // 8.3 file name

// Picks the next unused file name so a restart never appends to an old JPEG
static bool nextImageName() {
    while (imageCount < 65535) {
        utoa(imageCount++, imageName, 10);
        strcat(imageName, ".jpg");
        if (!SD.exists(imageName)) return true;
    }
    return false;
}

// Appends one line per photo: file name, height above ground, body length
static void logCapture(int heightMm, int bodyMm, bool climbingUp) {
    File logFile = SD.open("climb.csv", FILE_WRITE);
    if (!logFile) {
        Serial.println(F("Log open failed"));
        return;   // a missing log line isn't worth stopping the climb for
    }
    logFile.print(imageName);
    logFile.print(',');
    logFile.print(heightMm);
    logFile.print(',');
    logFile.print(bodyMm);
    logFile.print(',');
    logFile.println(climbingUp ? F("up") : F("down"));
    logFile.close();
}

// Arducam register map (from the library's ArducamCamera.c)
static const uint8_t CAM_REG_SENSOR_STATE = 0x44;
static const uint8_t CAM_SENSOR_STATE_MASK = 0x03;
static const uint8_t CAM_SENSOR_STATE_IDLE = 0x02;

// The Arducam library's begin() loops forever until the camera reports idle,
// so a missing or miswired camera would freeze setup(). Read the same status
// register here, with a time limit, before handing over to the library.
static bool cameraResponds(unsigned long timeoutMs) {
    SPI.begin();
    unsigned long start = millis();
    do {
        digitalWrite(CAM_CS, LOW);
        SPI.transfer(CAM_REG_SENSOR_STATE);
        SPI.transfer(0x00);
        uint8_t state = SPI.transfer(0x00);
        digitalWrite(CAM_CS, HIGH);
        if ((state & CAM_SENSOR_STATE_MASK) == CAM_SENSOR_STATE_IDLE) return true;
        delay(10);
    } while (millis() - start < timeoutMs);
    return false;
}

bool cameraLoggerInit() {
    // On the Mega, hardware SS (53) must be an OUTPUT for master mode.
    // Deselect both SPI devices before either library starts talking.
    pinMode(SPI_HW_SS, OUTPUT);
    pinMode(SD_CS, OUTPUT);
    pinMode(CAM_CS, OUTPUT);
    digitalWrite(SD_CS, HIGH);
    digitalWrite(CAM_CS, HIGH);

    if (!cameraResponds(CAMERA_START_TIMEOUT_MS)) {
        Serial.println(F("Camera not responding (check SPI wiring, CS pin, power)"));
        return false;
    }
    myCAM.begin();

    if (!SD.begin(SD_CS)) {
        Serial.println(F("SD card error"));
        return false;
    }
    return true;
}

// Adapted from the ArduCAM capture2SD example; returns false instead of hanging
bool captureImage(int heightMm, int bodyMm, bool climbingUp) {
    File outFile;
    uint8_t imageBuff[IMAGE_BUFFER_SIZE];
    uint8_t imageData = 0;
    uint8_t imageDataNext = 0;
    uint8_t headFlag = 0;
    uint8_t bufIndex = 0;

    myCAM.takePicture(CAM_IMAGE_MODE_QVGA, CAM_IMAGE_PIX_FMT_JPG);
    while (myCAM.getReceivedLength()) {
        imageData = imageDataNext;
        imageDataNext = myCAM.readByte();
        if (headFlag == 1) {
            imageBuff[bufIndex++] = imageDataNext;
            if (bufIndex >= IMAGE_BUFFER_SIZE) {
                outFile.write(imageBuff, bufIndex);
                bufIndex = 0;
            }
        }
        if (imageData == 0xff && imageDataNext == 0xd8) {   // JPEG start
            headFlag = 1;
            if (!nextImageName()) {
                Serial.println(F("No free file names"));
                return false;
            }
            outFile = SD.open(imageName, FILE_WRITE);
            if (!outFile) {
                Serial.println(F("File open failed"));
                return false;
            }
            imageBuff[bufIndex++] = imageData;
            imageBuff[bufIndex++] = imageDataNext;
        }
        if (imageData == 0xff && imageDataNext == 0xd9) {   // JPEG end
            headFlag = 0;
            outFile.write(imageBuff, bufIndex);
            bufIndex = 0;
            outFile.close();
            logCapture(heightMm, bodyMm, climbingUp);
            return true;
        }
    }
    if (outFile) outFile.close();
    return false;   // never saw a complete JPEG
}
