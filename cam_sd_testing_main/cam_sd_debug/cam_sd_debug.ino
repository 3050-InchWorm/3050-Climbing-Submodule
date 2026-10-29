// DEBUG version of the Arducam Mega -> SD sketch.
// Open the Serial Monitor at 115200 baud. Each step prints before and after,
// so the last line you see shows exactly where it stops or fails.

#include <SPI.h>
#include <SD.h>
#include "Arducam_Mega.h"

const int CAM_CS = 7;                    // must match your camera wiring
const int SD_CS  = 10;                   // must match the value that worked in CardInfo
const unsigned long INTERVAL_MS = 10000;

Arducam_Mega myCAM(CAM_CS);
uint8_t buf[64];
uint16_t fileIndex = 0;
unsigned long lastShot = 0;

void step(const __FlashStringHelper* msg) {
  Serial.println(msg);
  Serial.flush();                        // make sure it prints even if the next call hangs
}

void halt() {
  step(F("HALTED"));
  while (true) {}
}

void makeName(char* name, uint16_t i) {
  sprintf(name, "IMG%05u.JPG", i);
}

void captureToSD() {
  char name[13];
  makeName(name, fileIndex++);
  Serial.print(F("\n--- Capture -> ")); Serial.println(name);

  step(F("takePicture..."));
  myCAM.takePicture(CAM_IMAGE_MODE_VGA, CAM_IMAGE_PIX_FMT_JPG);
  uint32_t total = myCAM.getTotalLength();
  Serial.print(F("Image length: ")); Serial.println(total);
  if (total == 0) { step(F("Camera returned 0 bytes - skipping")); return; }

  step(F("SD.open..."));
  File f = SD.open(name, FILE_WRITE);
  if (!f) { step(F("SD.open FAILED")); halt(); }

  uint32_t remaining = total, written = 0;
  while (remaining > 0) {
    uint8_t n = remaining > sizeof(buf) ? sizeof(buf) : remaining;
    myCAM.readBuff(buf, n);
    written += f.write(buf, n);
    remaining -= n;
  }
  f.close();
  Serial.print(F("Bytes written: ")); Serial.println(written);

  // Re-open to confirm the file really exists on the card
  File check = SD.open(name);
  if (check) {
    Serial.print(F("Verified on card, size: ")); Serial.println(check.size());
    if (check.size() > 1) {
      check.seek(0);
      uint8_t a = check.read(), b = check.read();
      Serial.print(F("First bytes: 0x")); Serial.print(a, HEX);
      Serial.print(F(" 0x")); Serial.println(b, HEX); // should be 0xFF 0xD8 for a JPEG
    }
    check.close();
  } else {
    step(F("File NOT found after writing"));
  }
}

void setup() {
  Serial.begin(115200);
  while (!Serial) {}
  step(F("\n=== Arducam Mega SD debug ==="));

  pinMode(CAM_CS, OUTPUT); digitalWrite(CAM_CS, HIGH);
  pinMode(SD_CS, OUTPUT);  digitalWrite(SD_CS, HIGH);

  step(F("SD.begin..."));
  if (!SD.begin(SD_CS)) { step(F("SD.begin FAILED")); halt(); }
  step(F("SD.begin OK"));

  step(F("myCAM.begin..."));
  CamStatus s = myCAM.begin();
  Serial.print(F("myCAM.begin status: ")); Serial.println((int)s); // 0 = success
  Serial.flush();

  // Re-test the card AFTER the camera has initialized
  step(F("Re-checking SD after camera init..."));
  File t = SD.open("TEST.TXT", FILE_WRITE);
  if (!t) { step(F("Write test FAILED after camera init")); halt(); }
  t.println(F("hello"));
  t.close();
  step(F("Write test OK (TEST.TXT)"));

  char name[13];
  do {
    makeName(name, fileIndex);
    if (!SD.exists(name)) break;
    fileIndex++;
  } while (true);
  Serial.print(F("Next file index: ")); Serial.println(fileIndex);

  delay(1000);
  lastShot = millis() - INTERVAL_MS;     // take the first photo immediately
}

void loop() {
  if (millis() - lastShot >= INTERVAL_MS) {
    lastShot = millis();
    captureToSD();
  }
}
