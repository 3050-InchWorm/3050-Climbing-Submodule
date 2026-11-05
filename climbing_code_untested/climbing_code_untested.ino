#include <SD.h>
#include <SPI.h>
//#include <Wire.h>
#include "Arducam_Mega.h"
//#include <Adafruit_VL53L0X.h>

#define BUFFER_SIZE 64

/*
 * Tuning constants: 
 * TODO: Set these values based on actual items
 */

// Claw timing. The DRV8871's ILIM resistor caps motor current, which sets
// grip force: the stalled motor pushes at that limit until switched off.
// Make each time a little longer than the slowest full move you measure.
const unsigned long CLAW_CLOSE_MS = 2500;   // drive time to close and clamp
const unsigned long CLAW_OPEN_MS  = 2000;   // drive time to fully open
const long MAX_STROKE_STEPS = 2400;         // safety cap: a bit more than one full stroke
const int  STEPS_PER_CHECK  = 50;           // steps between proximity readings

//Body distances based on proximity sensor readings. 
const int RETRACTED_MM = 40;
const int EXTENDED_MM  = 140;
const unsigned int STEP_DELAY_US = 800;     // step pulse half-period
/*
 * Pin Definitions 
*/

// Claw motors (worm gear, H-bridge inputs)
const uint8_t wormGear1_in1 = 5;   // upper claw
const uint8_t wormGear1_in2 = 6;
const uint8_t wormGear2_in1 = A2;  // lower claw
const uint8_t wormGear2_in2 = A3;

// DRV8871 can't give digital feedback to current limit, so may add switches
const int8_t clawClosedSwitch1 = A0;  // upper claw
const int8_t clawClosedSwitch2 = A1;  // lower claw

//ArduCam
//const uint8_t cam_CS = 7; // Chip select pin

//Proximity Sensor
// Stepper driver (STEP/DIR style)
const uint8_t step_pin = 3;
const uint8_t step_dir = 4;

// SD Card
const uint8_t SD_CS = 8; // Chip select pin for SD card

// Start Button
const uint8_t startButton = 2; // Pin for the start button

//capture -> SD globals
uint8_t count = 0;
char name[10] = {0};

// ArduCam object
Arducam_Mega myCAM(cam_CS);

/*
 * States follow the inchworm cycle. The "lead" claw moves first:
 * the upper claw when climbing up, the lower claw when climbing down.
 * Both ANCHORED states have both claws closed, so they're the only
 * places the robot pauses, takes photos, or changes direction.
 */
enum ClimbingState {
    CALIBRATE,          // put claws into a known (closed) state at power-on
    IDLE,               // waiting for the start button
    ANCHORED_RETRACTED, // both claws closed, body short
    RELEASE_LEAD,       // open lead claw (trail claw must be holding)
    EXTENDING,          // push lead segment away
    GRIP_LEAD,          // close lead claw and confirm grip
    ANCHORED_EXTENDED,  // both claws closed, body long
    RELEASE_TRAIL,      // open trail claw (lead claw must be holding)
    RETRACTING,         // pull trail segment up behind
    GRIP_TRAIL,         // close trail claw and confirm grip
    CAPTURING_IMAGE,    // take a photo, then continue the cycle
    FAULT               // stop everything, clamp both claws
};

//struct to hold the state of the claw and the worm gear motors
struct claw {
    uint8_t wormGear_in1;
    uint8_t wormGear_in2;
    int8_t closedSwitchPin;   // TODO: change pin logic to be current sensing
    bool isClawOpen;
};

claw upperClaw = {wormGear1_in1, wormGear1_in2, -1, true}; // assume unknown/open
claw lowerClaw = {wormGear2_in1, wormGear2_in2, -1, true}; 

bool climbingUp = true;   // chooses which claw leads, not stepper direction
bool isExtended = false;  // set from the home switch in CALIBRATE
bool photoTakenThisCycle = false;

ClimbingState currentState = CALIBRATE;

void setup() {
    Serial.begin(115200);

    // chip select setup for cam and sd card
    pinMode(10, OUTPUT);       // required for SPI master mode on Uno
    pinMode(SD_CS, OUTPUT);
    //pinMode(cam_CS, OUTPUT);
    //stepper motor
    pinMode(step_pin, OUTPUT);
    pinMode(step_dir, OUTPUT);
    //worm gear motors
    pinMode(wormGear1_in1, OUTPUT);
    pinMode(wormGear1_in2, OUTPUT);
    pinMode(wormGear2_in1, OUTPUT);
    pinMode(wormGear2_in2, OUTPUT);
    //claw closed switches
    if (clawClosedSwitch1 >= 0) pinMode(clawClosedSwitch1, INPUT_PULLUP);
    if (clawClosedSwitch2 >= 0) pinMode(clawClosedSwitch2, INPUT_PULLUP);
    //start button
    pinMode(startButton, INPUT_PULLUP);

    // everything starts in a safe state: no motors running, claws open
    stopAllMotors();

    // Initialize I2C for proximity sensor
    //Wire.begin();
    //if (!proxBegin()) {
    //    Serial.println(F("Proximity sensor not found"));
    //    currentState = FAULT;
    //}

    // Initialize ArduCAM
    myCAM.begin();

    // Initialize SD card
    if (!SD.begin(SD_CS)) {
        Serial.println(F("SD card error"));
        currentState = FAULT;
    }
}

void loop() {
  currentState = climb(currentState);
}

// Helper functions to get the lead and trail claws based on climbing direction
claw* leadClaw()  { return climbingUp ? &upperClaw : &lowerClaw; }
claw* trailClaw() { return climbingUp ? &lowerClaw : &upperClaw; }

/**
 * Runs one step of the climbing state machine.
 * @param state The current state 
 * @return The next state
 */
ClimbingState climb(ClimbingState state) {
  switch (state) {
        case CALIBRATE:
            // Get the claws into a known state. The rod position comes from the home switch.
            if (!closeClaw(&upperClaw) || !closeClaw(&lowerClaw)) return FAULT;
            {
                int mm = readProxMm();
                if (mm < 0) return FAULT; // sensor error
                // Anything short of fully retracted counts as extended. From
                // ANCHORED_EXTENDED the robot retracts, which works from any
                // partial stroke (for example, after a fault mid-move).
                isExtended = (mm > RETRACTED_MM);
            }
            return IDLE;

        case IDLE:
            if (buttonPressed()) {
                return isExtended ? ANCHORED_EXTENDED : ANCHORED_RETRACTED;
            }
            return IDLE;

        case ANCHORED_RETRACTED:
            if (buttonPressed()) return IDLE;              // safe place to pause
            if (!photoTakenThisCycle) return CAPTURING_IMAGE;
            photoTakenThisCycle = false;
            return RELEASE_LEAD;

        case CAPTURING_IMAGE:
            if (!captureImage()) return FAULT;
            photoTakenThisCycle = true;
            return ANCHORED_RETRACTED;

        case RELEASE_LEAD:
            // If the trail claw is open, we cannot release the lead claw
            if (trailClaw()->isClawOpen) return FAULT;     // never release unless the other claw holds
            return openClaw(leadClaw()) ? EXTENDING : FAULT;

        case EXTENDING:
            if (!moveRod(true)) return FAULT;
            isExtended = true;
            return GRIP_LEAD;

        case GRIP_LEAD:
            return closeClaw(leadClaw()) ? ANCHORED_EXTENDED : FAULT;

        case ANCHORED_EXTENDED:
            if (buttonPressed()) return IDLE;              // safe place to pause
            return RELEASE_TRAIL;

        case RELEASE_TRAIL:
            // If the lead claw is open, we cannot release the trail claw
            if (leadClaw()->isClawOpen) return FAULT;      // never release unless the other claw holds
            return openClaw(trailClaw()) ? RETRACTING : FAULT;

        case RETRACTING:
            if (!moveRod(false)) return FAULT;
            isExtended = false;
            return GRIP_TRAIL;

        case GRIP_TRAIL:
            return closeClaw(trailClaw()) ? ANCHORED_RETRACTED : FAULT;

        case FAULT:
        default:
            stopAllMotors();
            // Clamp any open claw. Worm gears hold position once power is removed.
            if (upperClaw.isClawOpen) closeClaw(&upperClaw);
            if (lowerClaw.isClawOpen) closeClaw(&lowerClaw);
            Serial.println(F("FAULT: press button to recalibrate"));
            while (!buttonPressed()) { delay(10); }
            return CALIBRATE;
    }
}

/*
 * Claw control. The DRV8871 can't tell the Arduino when a claw stalls,
 * so each move runs for a fixed time. Its current limit keeps the stalled
 * motor at a safe current and sets how hard the claw grips. The worm gear
 * holds the claw in place once the motor is switched off.
 */
void driveClaw(claw *c, bool closing, unsigned long ms) {
    digitalWrite(c->wormGear_in1, closing ? HIGH : LOW);
    digitalWrite(c->wormGear_in2, closing ? LOW : HIGH);
    delay(ms);
    digitalWrite(c->wormGear_in1, LOW);   // both LOW = coast; worm gear holds
    digitalWrite(c->wormGear_in2, LOW);
}

bool clawSwitchClosed(claw *c) {
    return digitalRead(c->closedSwitchPin) == LOW;
}

// Returns false if a switch is fitted and it shows the claw didn't grip
bool closeClaw(claw *c) {
    driveClaw(c, true, CLAW_CLOSE_MS);
    if (c->closedSwitchPin >= 0 && !clawSwitchClosed(c)) return false;
    c->isClawOpen = false;
    return true;
}

// Returns false if a switch is fitted and it shows the claw didn't release
bool openClaw(claw *c) {
    driveClaw(c, false, CLAW_OPEN_MS);
    if (c->closedSwitchPin >= 0 && clawSwitchClosed(c)) return false;
    c->isClawOpen = true;
    return true;
}

/*
 * Rod control. Extending always pushes the segments apart, whatever the
 * climbing direction. The rod steps in short bursts with a proximity
 * reading between bursts, because an I2C reading is far too slow to take
 * on every step. Returns false if the sensor fails or the target isn't
 * reached within MAX_STROKE_STEPS (a jam, missed steps, or a slip).
 */
bool rodAtTarget(bool extending, int mm) {
    // Assumes the reading grows as the body extends. If your sensor reads
    // the other way, swap the comparisons here and the limits above.
    return extending ? (mm >= EXTENDED_MM) : (mm <= RETRACTED_MM);
}

bool moveRod(bool extending) {
    digitalWrite(step_dir, extending ? HIGH : LOW);
    long stepsTaken = 0;
    while (stepsTaken < MAX_STROKE_STEPS) {
        int mm = readProxMm();
        if (mm < 0) return false;                     // sensor error
        if (rodAtTarget(extending, mm)) return true;
        for (int s = 0; s < STEPS_PER_CHECK; s++) {
            digitalWrite(step_pin, HIGH);
            delayMicroseconds(STEP_DELAY_US);
            digitalWrite(step_pin, LOW);
            delayMicroseconds(STEP_DELAY_US);
        }
        stepsTaken += STEPS_PER_CHECK;
    }
    int mm = readProxMm();
    return mm >= 0 && rodAtTarget(extending, mm);
}

/*
 * Proximity sensor: VL53L0X time-of-flight (Adafruit library).
 * readProxMm() returns the distance in mm, or -1 on a failed reading.
 */
//Adafruit_VL53L0X lox;

//bool proxBegin() {
//    return lox.begin();   // default I2C address 0x29
//}

int readProxMm() {
    // VL53L0X_RangingMeasurementData_t m;
    // lox.rangingTest(&m, false);
    // if (m.RangeStatus == 4) return -1;   // 4 = invalid / out of range
    // return m.RangeMilliMeter;
    return -1;
}

void stopAllMotors() {
    digitalWrite(wormGear1_in1, LOW);
    digitalWrite(wormGear1_in2, LOW);
    digitalWrite(wormGear2_in1, LOW);
    digitalWrite(wormGear2_in2, LOW);
    digitalWrite(step_pin, LOW);
}

// Returns true once per press (falling edge), with simple debounce
bool buttonPressed() {
    static int lastReading = HIGH;
    static unsigned long lastChange = 0;
    int reading = digitalRead(startButton);
    bool pressed = false;
    if (reading != lastReading && millis() - lastChange > 30) {
        lastChange = millis();
        if (reading == LOW) pressed = true;
        lastReading = reading;
    }
    return pressed;
}

// Adapted from the ArduCAM capture2SD example; returns false instead of hanging
bool captureImage() {
    File outFile;
    uint8_t imageBuff[BUFFER_SIZE];
    uint8_t imageData = 0;
    uint8_t imageDataNext = 0;
    uint8_t headFlag = 0;
    uint8_t bufIndex = 0;

    myCAM.takePicture(CAM_IMAGE_MODE_QVGA, CAM_IMAGE_PIX_FMT_JPG);
    headFlag = 0;
    bufIndex = 0;
    while (myCAM.getReceivedLength()) {
        imageData = imageDataNext;
        imageDataNext = myCAM.readByte();
        if (headFlag == 1) {
            imageBuff[bufIndex++] = imageDataNext;
            if (bufIndex >= BUFFER_SIZE) {
                outFile.write(imageBuff, bufIndex);
                bufIndex = 0;
            }
        }
        if (imageData == 0xff && imageDataNext == 0xd8) {
            headFlag = 1;
            utoa(count++, name, 10);
            uint8_t nameLength = 0;
            while (name[nameLength] != '\0') nameLength++;
            name[nameLength++] = '.';
            name[nameLength++] = 'j';
            name[nameLength++] = 'p';
            name[nameLength++] = 'g';
            name[nameLength] = '\0';
            outFile = SD.open(name, FILE_WRITE);
            if (!outFile) {
                Serial.println(F("File open failed"));
                return false;
            }
            imageBuff[bufIndex++] = imageData;
            imageBuff[bufIndex++] = imageDataNext;
        }
        if (imageData == 0xff && imageDataNext == 0xd9) {
            headFlag = 0;
            outFile.write(imageBuff, bufIndex);
            bufIndex = 0;
            outFile.close();
            return true;
        }
    }
    if (outFile) outFile.close();
    return false; // never saw a complete JPEG
}
