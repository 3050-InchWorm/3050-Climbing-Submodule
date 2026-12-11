/*
 * config.h - feature flags, tuning constants and pin assignments
 *
 * Everything you might need to change on the real robot lives here.
 * TODO: set the tuning constants from measurements on the real robot.
 */

#ifndef CONFIG_H
#define CONFIG_H

#include <Arduino.h>

/* ------------------------------------------------------------------------
 * Feature flags
 * ---------------------------------------------------------------------- */

// Set to 1 once claw-closed switches are wired to A0 / A1.
#define USE_CLAW_SWITCHES 0

// Set to 1 if a start/pause button is wired to START_BUTTON.
// With 0, the robot starts climbing as soon as calibration finishes, and
// after a fault it stays stopped until the board is reset.
#ifndef USE_START_BUTTON
#define USE_START_BUTTON 0
#endif

// Set to 1 to move claw PWM to ~31 kHz (removes audible motor whine).
// Affects Timer3/Timer4 PWM on pins 2,3,5 and 6,7,8; those other pins are
// only used for digital I/O here, and millis()/delay() use Timer0.
#define FAST_CLAW_PWM 0

/* ------------------------------------------------------------------------
 * Tuning constants
 * ---------------------------------------------------------------------- */

// Claw timing and drive strength
const unsigned long CLAW_TRAVEL_MS = 2000;  // full-power closing travel
const unsigned long CLAW_GRIP_MS   = 500;   // reduced-power clamp at the end
const unsigned long CLAW_OPEN_MS   = 1500;  // time to fully open
const uint8_t CLAW_TRAVEL_PWM = 255;        // 0-255
const uint8_t CLAW_GRIP_PWM   = 120;        // sets grip force
const uint8_t CLAW_OPEN_PWM   = 200;        // a bit gentler into the open stop

// Rod (stepper on a microstep driver, e.g. TB6600 / DM542)
//
// Step timing works like stepper_test.ino: every step pulse is STEP_HIGH_US
// with PUL high, then STEP_LOW_US with PUL low. Change these two numbers to
// change the rod speed (smaller = faster). Each must be at least 3 us.
const unsigned int STEP_HIGH_US = 5000;
const unsigned int STEP_LOW_US  = 5000;
const unsigned long STEP_PERIOD_US = (unsigned long)STEP_HIGH_US + STEP_LOW_US;

// The sensors are read about every ROD_CHECK_MS while the rod moves, whatever
// the step timing above, so a slow rod doesn't go seconds between checks.
const unsigned long ROD_CHECK_MS = 80;
const int STEPS_PER_CHECK =
    (ROD_CHECK_MS * 1000UL >= STEP_PERIOD_US) ? (int)(ROD_CHECK_MS * 1000UL / STEP_PERIOD_US) : 1;

// MICROSTEPS must match the driver's DIP switch setting (1, 2, 4, 8, 16, 32...).
// It only scales the stroke safety cap; the speed comes from the timing above.
const int  MICROSTEPS            = 16;
const long MAX_STROKE_FULL_STEPS = 2400;    // safety cap: a bit more than one full stroke
const long MAX_STROKE_STEPS = MAX_STROKE_FULL_STEPS * MICROSTEPS;  // in microsteps

const unsigned int DIR_SETUP_US   = 10;     // DIR must settle before the first pulse (>= 5 us)

// Body length (VL53L1X, segment to segment).
// The VL53L1X can't range much closer than about 40 mm, so keep
// RETRACTED_MM at or above that (mount the sensor further back if needed).
const int RETRACTED_MM = 40;
const int EXTENDED_MM  = 140;

// Height above ground (VL53L0X on the lower segment).
// The VL53L0X reaches about 1.2 m in default mode and 1.5-2 m in long-range
// mode on a good target, so TOP_HEIGHT_MM must stay inside that.
const int TOP_HEIGHT_MM     = 1000; // at or above this, turn around and descend
const int BOTTOM_HEIGHT_MM  = 80;   // descending, at or below this, stop (done)
const int SLIP_TOLERANCE_MM = 25;   // allowed drift of the lower segment while it's holding

// I2C addresses
const uint8_t BODY_SENSOR_ADDR   = 0x30;  // VL53L1X, moved here at start-up
const uint8_t GROUND_SENSOR_ADDR = 0x29;  // VL53L0X, stays at default

// Camera transfer buffer
const uint8_t IMAGE_BUFFER_SIZE = 64;

// How long to wait for the camera to report ready at start-up
const unsigned long CAMERA_START_TIMEOUT_MS = 2000;

/* ------------------------------------------------------------------------
 * Pin definitions - Arduino Mega 2560
 *   PWM-capable pins: 2-13, 44-46
 *   SPI: 50 (MISO), 51 (MOSI), 52 (SCK), 53 (SS, must stay OUTPUT)
 *   I2C: 20 (SDA), 21 (SCL)
 * ---------------------------------------------------------------------- */

// TB6612FNG - channel A: upper claw
const uint8_t AIN1 = 22;
const uint8_t AIN2 = 23;
const uint8_t PWMA = 5;    // must be a PWM pin
// TB6612FNG - channel B: lower claw
const uint8_t BIN1 = 24;
const uint8_t BIN2 = 25;
const uint8_t PWMB = 6;    // must be a PWM pin
// TB6612FNG standby (LOW = all outputs off)
const uint8_t MOTOR_STBY = 26;

// Time-of-flight sensor shutdown pins
const uint8_t XSHUT_GROUND = 28;   // VL53L0X
const uint8_t XSHUT_BODY   = 29;   // VL53L1X

// Optional claw-closed switches (active LOW, internal pull-ups)
const int8_t CLAW_SWITCH_UPPER = A0;
const int8_t CLAW_SWITCH_LOWER = A1;

// SPI chip selects
const uint8_t CAM_CS     = 7;
const uint8_t SD_CS      = 8;
const uint8_t SPI_HW_SS  = 53;   // must be OUTPUT for SPI master mode

// Microstep stepper driver (common cathode: PUL-, DIR- to GND; ENA unconnected)
const uint8_t STEP_PIN = 3;    // PUL+
const uint8_t DIR_PIN  = 2;    // DIR+

// Optional start button (to GND), only used when USE_START_BUTTON is 1
const uint8_t START_BUTTON = 4;

#endif // CONFIG_H
