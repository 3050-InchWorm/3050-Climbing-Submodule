/*
 * hw_tests.h - one on-robot test per component.
 * Each runs the real module code from src/ on the real hardware.
 */

#ifndef HW_TESTS_H
#define HW_TESTS_H

void hwTestButton();            // hw_button.cpp
void hwTestDistanceSensors();   // hw_distance_sensors.cpp
void hwLiveSensorView();        // hw_distance_sensors.cpp
void hwTestClaws();             // hw_claw.cpp
void hwClawTimedJog();          // hw_claw.cpp (manual: u/l <speed> <ms> over Serial)
void hwTestRod();               // hw_rod.cpp
void hwRodTimedJog();           // hw_rod.cpp (manual: u/d <ms> over Serial)
void hwTestCameraLogger();      // hw_camera_logger.cpp

// Start the sensors once and remember the result (shared by several tests).
bool hwEnsureDistanceSensors();

#endif  // HW_TESTS_H
