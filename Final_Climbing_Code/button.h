/*
 * button.h - optional start/pause button (to GND, internal pull-up)
 *
 * With USE_START_BUTTON 0 in config.h, buttonInit() does nothing and
 * buttonPressed() always returns false.
 */

#ifndef BUTTON_H
#define BUTTON_H

void buttonInit();

// Returns true once per press (falling edge), with simple debounce.
bool buttonPressed();

#endif // BUTTON_H
