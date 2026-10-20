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

//Enum for the different states of the climbing mechanism
enum ClimbingState {
    IDLE,               //this is before any action is taken
    CLIMBING,           //this is while the body is either extending or retracting
    EXTENDING,          //this puts the stepper motor in the extending state
    RETRACTING,         //this puts the stepper motor in the retracting state
    CLAW_OPENING,       //this puts the claw in the opening state
    CLAW_CLOSING,       //this puts the claw in the closing state
    CLAW_LOCKING,       //this puts the claw in the locking state
    CAPTURING_IMAGE     //to take a photo with the camera and save it to the SD card
};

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

ClimbingState currentState = IDLE;

void loop() {
  // put your main code here, to run repeatedly:
  currentState = climb(currentState);
}

ClimbingState climb(ClimbingState state) {
  // Code to control the climbing mechanism
  // This function will be implemented to control the motors and sensors for climbing
}

void extend() {
  // Code to control the stepper motor to extend the body
  // This function will be implemented to move the stepper motor in a specific pattern
}

void retract() {
  // Code to control the stepper motor to retract the body
  // This function will be implemented to move the stepper motor in a specific pattern
}

void closeClaw() {
  // Code to control the claw mechanism
  // This function will be implemented to open and close the claw using the worm gear motors
}

void openClaw() {
  // Code to control the claw mechanism
  // This function will be implemented to open and close the claw using the worm gear motors
}

void lockClaw() {
  // Code to lock the claw in place
  // This function will be implemented to lock the claw using the worm gear motors
}

// Function code from capture2SD example from ArduCAM library
void captureImage() {
  myCAM.takePicture(CAM_IMAGE_MODE_QVGA,CAM_IMAGE_PIX_FMT_JPG);
  while (myCAM.getReceivedLength())
  {
      imageData = imageDataNext;
      imageDataNext = myCAM.readByte();
      if (headFlag == 1)
      {
          imageBuff[i++]=imageDataNext;  
          if (i >= BUFFER_SIZE)
          {
              outFile.write(imageBuff, i);
              i = 0;
          }
      }
      if (imageData == 0xff && imageDataNext ==0xd8)
      {
          headFlag = 1;
          sprintf(name,"%d.jpg",count);
          count++;
          outFile = SD.open(name,FILE_WRITE|FILE_READ);
          if (! outFile)
          {
              Serial.println(F("File open failed"));
              while (1);
          }
          imageBuff[i++]=imageData;
          imageBuff[i++]=imageDataNext;  
      }
      if (imageData == 0xff && imageDataNext ==0xd9)
      {
          headFlag = 0;
          outFile.write(imageBuff, i);
          i = 0;
          outFile.close();
          Serial.println(F("Image save succeed"));
          break;
      }
  }
  arducamDelayMs(5000);
}


