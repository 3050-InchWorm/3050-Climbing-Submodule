#include <SD.h>
#include <SPI.h>
#include <Arducam_Mega.h>

#define  BUFFER_SIZE  0xff
/*
 * Pin Definitions 
*/
// Claw Motor1
const int wormGear1_in1 = 12; 
const int wormGear1_in2 = 13;

// Claw Motor2
const int wormGear2_in1 = 10;
const int wormGear2_in2 = 11;

//ArduCam
const int cam_CS = 7; // Chip select pin
const int cam_SCK = 13; // SPI Clock pin
const int cam_MOSI = 11; // SPI MOSI pin
const int cam_MISO = 12; // SPI MISO pin

//Proximity Sensor
const int prox_slc = A5; // Slave select pin
const int prox_sda = A4; // SDA pin

//Stepper Motor (TODO: updaate for different driver)
const int step_in1 = 3;
const int step_in2 = 4;
const int step_in3 = 5;
const int step_in4 = 6;

// SD Card
const int SD_CS = 8; // Chip select pin for SD card

//capture -> SD constants
uint8_t count = 0;
char name[10] = {0};
uint8_t rtlength = 0;
File outFile;
uint8_t imageData = 0;
uint8_t imageDataNext = 0;
uint8_t headFlag = 0;
unsigned int i = 0;
uint8_t imageBuff[BUFFER_SIZE] = {0};

// ArduCam object
Arducam_Mega myCAM( CS );
uint8_t keyState = 0;
uint8_t isCaptureFlag = 0;

// 

void setup() {
    // SD card setup:
    pinMode(SD_CS, OUTPUT);
    Serial.begin(115200);
    myCAM.begin();
    myCAM.takePicture(CAM_IMAGE_MODE_QVGA,CAM_IMAGE_PIX_FMT_JPG);
    myCAM.begin();
    myCAM.takePicture(CAM_IMAGE_MODE_QVGA,CAM_IMAGE_PIX_FMT_JPG);
    while(!SD.begin(SD_CS))
    {
        Serial.println(F("SD Card Error!")); 
        arducamDelayMs(1000);
    }
    Serial.println(F("SD Card detected."));

    // Worm Gear Motor setup:
    pinMode(wormGear1_in1, OUTPUT);
    pinMode(wormGear1_in2, OUTPUT);
    pinMode(wormGear2_in1, OUTPUT);
    pinMode(wormGear2_in2, OUTPUT);

    // Proximity Sensor setup:
    pinMode(prox_slc, OUTPUT);
    pinMode(prox_sda, INPUT);

    // Stepper Motor setup:
    pinMode(step_in1, OUTPUT);
    pinMode(step_in2, OUTPUT);
    pinMode(step_in3, OUTPUT);
    pinMode(step_in4, OUTPUT);
}

void loop() {
  // put your main code here, to run repeatedly:
  climb();
}

void climb() {
  // Code to control the climbing mechanism
  // This function will be implemented to control the motors and sensors for climbing
}

void moveStepper() {
  // Code to control the stepper motor
  // This function will be implemented to move the stepper motor in a specific pattern
}

void controlClaw() {
  // Code to control the claw mechanism
  // This function will be implemented to open and close the claw using the worm gear motors
}

void captureImage() {
    // Code to capture an image using the ArduCam and save it to the SD card
    // This function will be implemented to handle image capture and storage
}


