/*
 * button.h - start/pause button (to GND, internal pull-up)
 */

#ifndef BUTTON_H
#define BUTTON_H

void buttonInit();

// Returns true once per press (falling edge), with simple debounce.
bool buttonPressed();

#endif // BUTTON_H
