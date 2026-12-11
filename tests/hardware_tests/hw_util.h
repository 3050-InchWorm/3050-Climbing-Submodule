/*
 * hw_util.h - pass/fail tally and Serial Monitor prompts for the
 * on-robot tests.
 *
 * Serial Monitor: 115200 baud. Any line ending works.
 */

#ifndef HW_UTIL_H
#define HW_UTIL_H

#include <Arduino.h>

void hwResetTally();
int  hwPassCount();
int  hwFailCount();

// Print PASS/FAIL for one check and add it to the tally.
bool hwCheck(const __FlashStringHelper *name, bool ok);

void hwHeader(const __FlashStringHelper *title);

// Block until a key is typed (newlines are skipped). Returns it in lower case.
char hwReadKey();

// Block until a line is typed and copy it into buf (at most len-1 chars).
// Ends at a newline, or after 50 ms of silence so it also works with
// "No line ending" in the Serial Monitor.
void hwReadLine(char *buf, uint8_t len);

// Non-blocking: true if a key was typed (the key is consumed).
bool hwKeyPressed();

// Ask the operator a yes/no question.
bool hwAskYesNo(const __FlashStringHelper *question);

// Ask the operator to confirm the check passed, and tally the answer.
bool hwCheckByEye(const __FlashStringHelper *question);

// Print a safety warning and ask whether to go ahead.
bool hwConfirmSafe(const __FlashStringHelper *warning);

#endif  // HW_UTIL_H
