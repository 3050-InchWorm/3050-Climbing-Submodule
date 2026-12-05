#include <Arduino.h>
#include <Wire.h>

MockSerial Serial;
TwoWire Wire;

namespace mock {

Pins pins;
std::vector<Event> events;
unsigned long long nowUs = 0;
std::function<int(uint8_t)> readHook;
std::function<void(uint8_t, int, int)> writeHook;
std::function<void()> delayHook;

void reset() {
    for (int i = 0; i < NUM_PINS; i++) {
        pins.mode[i] = UNSET;
        pins.level[i] = LOW;
        pins.input[i] = HIGH;
        pins.pwm[i] = 0;
    }
    events.clear();
    readHook = nullptr;
    writeHook = nullptr;
    delayHook = nullptr;
    Serial.output.clear();
    Serial.baud = 0;
    Wire.beginCalls = 0;
    nowUs += 1000000ULL;
}

std::vector<Event> eventsFor(uint8_t pin, EventKind kind) {
    std::vector<Event> out;
    for (const Event &e : events) {
        if (e.pin == pin && e.kind == kind) out.push_back(e);
    }
    return out;
}

int levelAt(uint8_t pin, unsigned long long us) {
    int level = LOW;
    for (const Event &e : events) {
        if (e.us > us) break;
        if (e.pin == pin && e.kind == DIGITAL_WRITE) level = e.value;
    }
    return level;
}

bool everWrote(uint8_t pin, int value) {
    for (const Event &e : events) {
        if (e.pin == pin && e.kind == DIGITAL_WRITE && e.value == value) return true;
    }
    return false;
}

std::vector<int> snapshotModes() { return std::vector<int>(pins.mode, pins.mode + NUM_PINS); }
std::vector<int> snapshotLevels() { return std::vector<int>(pins.level, pins.level + NUM_PINS); }

}  // namespace mock

void pinMode(uint8_t pin, uint8_t mode) {
    mock::pins.mode[pin] = mode;
    mock::events.push_back({mock::nowUs, mock::PIN_MODE, pin, mode});
}

void digitalWrite(uint8_t pin, uint8_t value) {
    int oldV = mock::pins.level[pin];
    int newV = value ? HIGH : LOW;
    mock::pins.level[pin] = newV;
    mock::events.push_back({mock::nowUs, mock::DIGITAL_WRITE, pin, newV});
    if (mock::writeHook) mock::writeHook(pin, oldV, newV);
}

int digitalRead(uint8_t pin) {
    if (mock::readHook) return mock::readHook(pin);
    if (mock::pins.mode[pin] == OUTPUT) return mock::pins.level[pin];
    return mock::pins.input[pin];
}

void analogWrite(uint8_t pin, int value) {
    mock::pins.pwm[pin] = value;
    mock::events.push_back({mock::nowUs, mock::ANALOG_WRITE, pin, value});
}

unsigned long millis() { return static_cast<unsigned long>(mock::nowUs / 1000ULL); }
unsigned long micros() { return static_cast<unsigned long>(mock::nowUs); }

void delay(unsigned long ms) {
    mock::nowUs += 1000ULL * ms;
    if (mock::delayHook) mock::delayHook();
}

void delayMicroseconds(unsigned int us) { mock::nowUs += us; }

char *utoa(unsigned int value, char *str, int base) {
    char tmp[34];
    int i = 0;
    do {
        unsigned int d = value % base;
        tmp[i++] = static_cast<char>(d < 10 ? '0' + d : 'a' + d - 10);
        value /= base;
    } while (value);
    int j = 0;
    while (i) str[j++] = tmp[--i];
    str[j] = '\0';
    return str;
}
