// On-robot test: start button (src/button.cpp)

#include "hw_tests.h"
#include "hw_util.h"
#include "src/button.h"
#include "src/config.h"

// Wait up to timeoutMs for a press. Typing a key gives up early.
static bool waitForPress(unsigned long timeoutMs) {
    unsigned long start = millis();
    while (millis() - start < timeoutMs) {
        if (buttonPressed()) return true;
        if (hwKeyPressed()) return false;
        delay(5);
    }
    return false;
}

void hwTestButton() {
    hwHeader(F("Start button"));

#if !USE_START_BUTTON
    Serial.println(F("  Skipped: USE_START_BUTTON is 0 in config.h (no button wired)."));
    return;
#endif

    hwCheck(F("button reads released (HIGH) when not pressed"),
            digitalRead(START_BUTTON) == HIGH);

    Serial.println(F("  Press the start button once (10 s)..."));
    hwCheck(F("single press detected"), waitForPress(10000));

    Serial.println(F("  Now press it exactly 3 times, at a normal pace (8 s)..."));
    int presses = 0;
    unsigned long start = millis();
    while (millis() - start < 8000) {
        if (buttonPressed()) {
            presses++;
            Serial.print(F("    press "));
            Serial.println(presses);
        }
        delay(5);
    }
    hwCheck(F("3 presses counted as 3 (debounce works)"), presses == 3);
}
