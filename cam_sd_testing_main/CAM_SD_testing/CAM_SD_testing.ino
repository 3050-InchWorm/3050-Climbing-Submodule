// Standalone Arducam Mega -> SD card capture (no PC needed)
// Takes a JPEG every INTERVAL_MS and saves it as IMG00000.JPG, IMG00001.JPG, ...
// Hardware: Arduino Uno + Arducam Mega (CS on pin 7) + SD card module (CS on pin 10)
// Both devices share the SPI bus: SCK=13, MISO=12, MOSI=11.

#include <SPI.h>
#include <SD.h>
#include "Arducam_Mega.h"

const int CAM_CS = 7;                    // Arducam Mega chip select
const int SD_CS  = 10;                   // SD module chip select (some shields use 4)
const unsigned long INTERVAL_MS = 10000; // time between photos (10 s)
const int LED = LED_BUILTIN;             // blinks on capture, fast-blinks on error

Arducam_Mega myCAM(CAM_CS);
uint8_t buf[64];                         // small buffer: the Uno only has 2 KB of RAM
uint16_t fileIndex = 0;
unsigned long lastShot = 0;

void errorBlink() {
  while (true) {                         // halt with a fast blink so you can see it failed
    digitalWrite(LED, !digitalRead(LED));
    delay(100);
  }
}

void makeName(char* name, uint16_t i) {
  sprintf(name, "IMG%05u.JPG", i);       // 8.3 filename, required by the SD library
}

void captureToSD() {
  char name[13];
  makeName(name, fileIndex++);

  digitalWrite(LED, HIGH);
  myCAM.takePicture(CAM_IMAGE_MODE_VGA, CAM_IMAGE_PIX_FMT_JPG); // 640x480 JPEG
  uint32_t remaining = myCAM.getTotalLength();

  File f = SD.open(name, FILE_WRITE);
  if (!f) errorBlink();

  // Copy the image from the camera's buffer to the card in small chunks
  while (remaining > 0) {
    uint8_t n = remaining > sizeof(buf) ? sizeof(buf) : remaining;
    myCAM.readBuff(buf, n);
    f.write(buf, n);
    remaining -= n;
  }
  f.close();
  digitalWrite(LED, LOW);

  Serial.print(F("Saved "));
  Serial.println(name);                  // only visible if a PC happens to be connected
}

void setup() {
  Serial.begin(115200);
  pinMode(LED, OUTPUT);

  // Keep both devices deselected while the other initializes
  pinMode(CAM_CS, OUTPUT); digitalWrite(CAM_CS, HIGH);
  pinMode(SD_CS, OUTPUT);  digitalWrite(SD_CS, HIGH);

  myCAM.begin();
  if (!SD.begin(SD_CS)) errorBlink();

  // Continue numbering after any photos already on the card
  char name[13];
  do {
    makeName(name, fileIndex);
    if (!SD.exists(name)) break;
    fileIndex++;
  } while (true);

  delay(1000);                           // let the sensor settle exposure/white balance
}

void loop() {
  if (millis() - lastShot >= INTERVAL_MS) {
    lastShot = millis();
    captureToSD();
    Serial.println("Taking next photo");
  }
}
