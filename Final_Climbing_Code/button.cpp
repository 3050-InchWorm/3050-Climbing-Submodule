#include "button.h"
#include "config.h"

#if USE_START_BUTTON

void buttonInit() {
    pinMode(START_BUTTON, INPUT_PULLUP);
}

bool buttonPressed() {
    static int lastReading = HIGH;
    static unsigned long lastChange = 0;
    int reading = digitalRead(START_BUTTON);
    bool pressed = false;
    if (reading != lastReading && millis() - lastChange > 30) {
        lastChange = millis();
        if (reading == LOW) pressed = true;
        lastReading = reading;
    }
    return pressed;
}

#else  // no button wired

void buttonInit() {}

bool buttonPressed() { return false; }

#endif
