/*
 * camera_logger.h - Arducam Mega SPI camera -> SD card, plus climb.csv
 *
 * Each photo is saved as N.jpg and gets one line in climb.csv:
 *   file name, height above ground (mm), body length (mm), up/down
 */

#ifndef CAMERA_LOGGER_H
#define CAMERA_LOGGER_H

// Deselect both SPI devices, start the camera and mount the SD card.
// Returns false (after printing why) if the camera doesn't answer within
// CAMERA_START_TIMEOUT_MS or the SD card can't be opened.
bool cameraLoggerInit();

// Take one JPEG, save it to the SD card and log the given readings.
// Returns false instead of hanging if the capture or file write fails.
bool captureImage(int heightMm, int bodyMm, bool climbingUp);

#endif // CAMERA_LOGGER_H
