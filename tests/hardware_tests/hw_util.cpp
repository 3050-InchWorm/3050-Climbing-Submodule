#include "hw_util.h"

static int passCount = 0;
static int failCount = 0;

void hwResetTally() {
    passCount = 0;
    failCount = 0;
}

int hwPassCount() { return passCount; }
int hwFailCount() { return failCount; }

bool hwCheck(const __FlashStringHelper *name, bool ok) {
    Serial.print(ok ? F("  PASS  ") : F("  FAIL  "));
    Serial.println(name);
    if (ok) passCount++;
    else failCount++;
    return ok;
}

void hwHeader(const __FlashStringHelper *title) {
    Serial.println();
    Serial.print(F("=== "));
    Serial.print(title);
    Serial.println(F(" ==="));
}

char hwReadKey() {
    while (true) {
        if (Serial.available()) {
            char c = Serial.read();
            if (c != '\n' && c != '\r' && c != ' ') {
                if (c >= 'A' && c <= 'Z') c += 'a' - 'A';
                return c;
            }
        }
    }
}

void hwReadLine(char *buf, uint8_t len) {
    uint8_t n = 0;
    while (!Serial.available()) {}
    unsigned long last = millis();
    while (millis() - last < 50) {
        if (Serial.available()) {
            char c = Serial.read();
            last = millis();
            if (c == '\n' || c == '\r') {
                if (n > 0) break;
                continue;
            }
            if (n < len - 1) buf[n++] = c;
        }
    }
    buf[n] = '\0';
}

bool hwKeyPressed() {
    bool any = false;
    while (Serial.available()) {
        char c = Serial.read();
        if (c != '\n' && c != '\r') any = true;
    }
    return any;
}

bool hwAskYesNo(const __FlashStringHelper *question) {
    while (Serial.available()) Serial.read();   // drop stale input
    Serial.print(F("  ? "));
    Serial.print(question);
    Serial.print(F(" [y/n] "));
    char c;
    do {
        c = hwReadKey();
    } while (c != 'y' && c != 'n');
    Serial.println(c);
    return c == 'y';
}

bool hwCheckByEye(const __FlashStringHelper *question) {
    return hwCheck(question, hwAskYesNo(question));
}

bool hwConfirmSafe(const __FlashStringHelper *warning) {
    Serial.print(F("  !! "));
    Serial.println(warning);
    bool go = hwAskYesNo(F("Continue?"));
    if (!go) Serial.println(F("  Skipped."));
    return go;
}
