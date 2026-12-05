// Wire.h (test mock)
#ifndef MOCK_WIRE_H
#define MOCK_WIRE_H

class TwoWire {
public:
    int beginCalls = 0;
    void begin() { beginCalls++; }
};

extern TwoWire Wire;

#endif  // MOCK_WIRE_H
