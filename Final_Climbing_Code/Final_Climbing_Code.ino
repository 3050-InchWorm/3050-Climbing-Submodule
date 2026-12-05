/*
 * Inchworm climbing robot - Arduino Mega 2560 + SparkFun TB6612FNG
 *
 * Claws:   two worm-gear DC motors on one TB6612FNG breakout
 *          (channel A = upper claw, channel B = lower claw)
 * Body:    stepper on a microstep driver (PUL/DIR, e.g. TB6600 / DM542)
 * Sensing: VL53L1X  -> distance between the body segments (rod length)
 *          VL53L0X  -> height above the ground (mounted on the LOWER segment,
 *                      pointing down)
 * Logging: Arducam Mega SPI camera -> SD card, plus climb.csv with the
 *          height and body length for every photo
 *
 * Libraries:
 *   - "Adafruit_VL53L0X" by Adafruit
 *   - "VL53L1X" by Pololu
 *   - Arducam_Mega, SD, SPI, Wire
 *
 * Source layout:
 *   config.h                 feature flags, tuning constants, pin map
 *   claw.h / .cpp            TB6612FNG claw drive (open / close / coast)
 *   rod.h / .cpp             stepper body extension with slip detection
 *   distance_sensors.h/.cpp  VL53L1X + VL53L0X start-up and readings
 *   camera_logger.h / .cpp   Arducam capture to SD and climb.csv log
 *   button.h / .cpp          debounced start/pause button
 *   climb_state_machine.h/.cpp  the inchworm climbing cycle
 */

#include <Wire.h>

#include "config.h"
#include "claw.h"
#include "rod.h"
#include "distance_sensors.h"
#include "camera_logger.h"
#include "button.h"
#include "climb_state_machine.h"

static ClimbingState currentState = CALIBRATE;

void setup() {
    Serial.begin(115200);

    rodInit();
    clawInit();
    buttonInit();

    // Everything starts safe: motors off, driver in standby
    stopAllMotors();

    // Distance sensors (I2C on pins 20/21)
    Wire.begin();
    if (!initDistanceSensors()) {
        currentState = FAULT;
    }

    // Camera and SD card (SPI)
    if (!cameraLoggerInit()) {
        currentState = FAULT;
    }
}

void loop() {
    currentState = climb(currentState);
}
