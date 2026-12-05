/*
 * Arduino.h (test mock) - just enough of the Arduino core to build the
 * sketch's modules on a PC.
 *
 * - Pins are simulated: every pinMode / digitalWrite / analogWrite is stored
 *   in mock::pins and logged in mock::events with a timestamp.
 * - Time is simulated: delay() and delayMicroseconds() advance mock::nowUs
 *   instantly, so a 2-second claw move takes no real time.
 * - Serial output is captured in Serial.output.
 */

#ifndef MOCK_ARDUINO_H
#define MOCK_ARDUINO_H

#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <functional>
#include <string>
#include <vector>

typedef bool boolean;
typedef uint8_t byte;

#define HIGH 0x1
#define LOW  0x0

#define INPUT        0x0
#define OUTPUT       0x1
#define INPUT_PULLUP 0x2

static const uint8_t A0 = 54;
static const uint8_t A1 = 55;

class __FlashStringHelper;
#define F(string_literal) (reinterpret_cast<const __FlashStringHelper *>(string_literal))

void pinMode(uint8_t pin, uint8_t mode);
void digitalWrite(uint8_t pin, uint8_t value);
int  digitalRead(uint8_t pin);
void analogWrite(uint8_t pin, int value);
unsigned long millis();
unsigned long micros();
void delay(unsigned long ms);
void delayMicroseconds(unsigned int us);
char *utoa(unsigned int value, char *str, int base);

// Arduino's Print base class (used by Serial and SD File)
class Print {
public:
    virtual ~Print() {}
    virtual size_t write(uint8_t b) = 0;
    virtual size_t write(const uint8_t *buf, size_t n) {
        for (size_t i = 0; i < n; i++) write(buf[i]);
        return n;
    }

    size_t print(const char *s) { return write(reinterpret_cast<const uint8_t *>(s), strlen(s)); }
    size_t print(const __FlashStringHelper *s) { return print(reinterpret_cast<const char *>(s)); }
    size_t print(char c) { return write(static_cast<uint8_t>(c)); }
    size_t print(int v) { return print(static_cast<long>(v)); }
    size_t print(unsigned int v) { return print(static_cast<unsigned long>(v)); }
    size_t print(long v) {
        char b[24];
        snprintf(b, sizeof b, "%ld", v);
        return print(b);
    }
    size_t print(unsigned long v) {
        char b[24];
        snprintf(b, sizeof b, "%lu", v);
        return print(b);
    }

    size_t println() { return print("\r\n"); }
    template <typename T>
    size_t println(const T &v) {
        size_t n = print(v);
        return n + println();
    }
};

class MockSerial : public Print {
public:
    std::string output;
    unsigned long baud = 0;
    void begin(unsigned long b) { baud = b; }
    size_t write(uint8_t c) override {
        output += static_cast<char>(c);
        return 1;
    }
    using Print::write;
};
extern MockSerial Serial;

namespace mock {

constexpr int NUM_PINS = 70;
constexpr int UNSET = -1;

enum EventKind { PIN_MODE, DIGITAL_WRITE, ANALOG_WRITE };

struct Event {
    unsigned long long us;
    EventKind kind;
    uint8_t pin;
    int value;
};

struct Pins {
    int mode[NUM_PINS];    // UNSET until pinMode() is called
    int level[NUM_PINS];   // last digitalWrite() value
    int input[NUM_PINS];   // what digitalRead() returns on a non-OUTPUT pin (default HIGH)
    int pwm[NUM_PINS];     // last analogWrite() value
};

extern Pins pins;
extern std::vector<Event> events;
extern unsigned long long nowUs;

// Optional hooks a test can install
extern std::function<int(uint8_t pin)> readHook;                       // overrides digitalRead
extern std::function<void(uint8_t pin, int oldV, int newV)> writeHook; // after each digitalWrite
extern std::function<void()> delayHook;                                // after each delay()

// Clear pins, events, hooks and Serial output. The clock keeps running
// (it jumps forward 1 s) so code with static timestamps still behaves.
void reset();

std::vector<Event> eventsFor(uint8_t pin, EventKind kind);
int  levelAt(uint8_t pin, unsigned long long us);   // digital level at a moment in time
bool everWrote(uint8_t pin, int value);              // was digitalWrite(pin, value) ever called?
std::vector<int> snapshotModes();
std::vector<int> snapshotLevels();

}  // namespace mock

#endif  // MOCK_ARDUINO_H
