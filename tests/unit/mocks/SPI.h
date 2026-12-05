/*
 * SPI.h (test mock). transfer() returns fake_spi::s.response, so a test can
 * make the camera look present (status register idle = 0x02) or missing
 * (MISO floating high = 0xFF).
 */
#ifndef MOCK_SPI_H
#define MOCK_SPI_H

#include <cstdint>

class SPIClass {
public:
    void begin();
    uint8_t transfer(uint8_t data);
};

extern SPIClass SPI;

namespace fake_spi {
struct State {
    int beginCalls = 0;
    int transfers = 0;
    uint8_t response = 0x02;   // camera idle
};
extern State s;
void reset();
}  // namespace fake_spi

#endif  // MOCK_SPI_H
