/*
 * hardware_tests - on-robot tests for each component of Final_Climbing_Code
 *
 * BEFORE EVERY UPLOAD run sync_modules.bat (Windows) or sync_modules.sh
 * (Mac/Linux) in this folder. It copies the current modules from
 * ../../Final_Climbing_Code into src/, so these tests always exercise the
 * same code the robot runs. (The Arduino IDE can't compile files from
 * another sketch folder directly.)
 *
 * Then upload to the Mega and open the Serial Monitor at 115200 baud.
 * Type a menu key to run a test. Tests that move hardware ask first.
 */

#if !__has_include("src/config.h")
#error "Module files missing: run sync_modules.bat (or sync_modules.sh) in this folder first."
#endif

#include <Wire.h>

#include "hw_tests.h"
#include "hw_util.h"
#include "src/button.h"
#include "src/claw.h"
#include "src/config.h"
#include "src/rod.h"

static void stopEverything() {
    clawsStopAll();
    rodStop();
}

static void printMenu() {
    Serial.println();
    Serial.println(F("===== Inchworm hardware tests ====="));
    Serial.println(F("  1  start button"));
    Serial.println(F("  2  distance sensors"));
    Serial.println(F("  3  claws            (moves claws)"));
    Serial.println(F("  4  rod / stepper    (moves rod)"));
    Serial.println(F("  5  camera + SD card"));
    Serial.println(F("  a  run all of the above"));
    Serial.println(F("  r  rod timed jog    (moves rod: u/d <ms>)"));
    Serial.println(F("  c  claw timed jog   (moves claws: u/l <speed> <ms>)"));
    Serial.println(F("  l  live sensor readings"));
    Serial.println(F("  m  show this menu"));
}

static void printSummary() {
    Serial.println();
    Serial.print(F("Result: "));
    Serial.print(hwPassCount());
    Serial.print(F(" passed, "));
    Serial.print(hwFailCount());
    Serial.println(F(" failed"));
}

void setup() {
    Serial.begin(115200);

    // Same safe start-up as the climbing program
    rodInit();
    clawInit();
    buttonInit();
    stopEverything();
    Wire.begin();

    Serial.println();
    Serial.print(F("Built "));
    Serial.print(F(__DATE__));
    Serial.print(' ');
    Serial.println(F(__TIME__));
    Serial.println(F("Testing the module copies in src/ (re-run sync_modules after code changes)."));
    printMenu();
}

void loop() {
    char key = hwReadKey();
    hwResetTally();

    switch (key) {
        case '1': hwTestButton(); break;
        case '2': hwTestDistanceSensors(); break;
        case '3': hwTestClaws(); break;
        case '4': hwTestRod(); break;
        case '5': hwTestCameraLogger(); break;
        case 'a':
            hwTestButton();
            hwTestDistanceSensors();
            hwTestClaws();
            hwTestRod();
            hwTestCameraLogger();
            break;
        case 'l': hwLiveSensorView(); break;
        case 'r': hwRodTimedJog(); break;
        case 'c': hwClawTimedJog(); break;
        default: printMenu(); return;
    }

    stopEverything();
    if (key != 'l' && key != 'r' && key != 'c') printSummary();
    printMenu();
}
