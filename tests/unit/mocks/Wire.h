// Wire.h (test mock)
#ifndef MOCK_WIRE_H
#define MOCK_WIRE_H

#include <cstdint>

class TwoWire {
public:
    int beginCalls = 0;
    uint32_t timeoutUs = 0;          // 0 = no timeout (the AVR default)
    bool resetOnTimeout = false;
    void begin() { beginCalls++; }
    void setWireTimeout(uint32_t timeout = 25000, bool reset_with_timeout = false) {
        timeoutUs = timeout;
        resetOnTimeout = reset_with_timeout;
    }
};

extern TwoWire Wire;

#endif  // MOCK_WIRE_H
