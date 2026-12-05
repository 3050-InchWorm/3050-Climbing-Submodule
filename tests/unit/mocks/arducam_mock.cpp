#include "Arducam_Mega.h"

#include <SPI.h>

SPIClass SPI;

namespace fake_spi {
State s;
void reset() { s = State(); }
}  // namespace fake_spi

void SPIClass::begin() { fake_spi::s.beginCalls++; }

uint8_t SPIClass::transfer(uint8_t) {
    fake_spi::s.transfers++;
    return fake_spi::s.response;
}

namespace fake_cam {
int constructedCsPin = -1;
State s;
void reset() { s = State(); }
}  // namespace fake_cam

Arducam_Mega::Arducam_Mega(int csPin) { fake_cam::constructedCsPin = csPin; }

CamStatus Arducam_Mega::begin() {
    fake_cam::s.beginCalls++;
    fake_cam::s.modesAtBegin = mock::snapshotModes();
    fake_cam::s.levelsAtBegin = mock::snapshotLevels();
    return CAM_ERR_SUCCESS;
}

CamStatus Arducam_Mega::takePicture(CAM_IMAGE_MODE mode, CAM_IMAGE_PIX_FMT format) {
    fake_cam::s.pictures++;
    fake_cam::s.lastMode = mode;
    fake_cam::s.lastFormat = format;
    fake_cam::s.pos = 0;
    return CAM_ERR_SUCCESS;
}

uint32_t Arducam_Mega::getReceivedLength() {
    return static_cast<uint32_t>(fake_cam::s.image.size() - fake_cam::s.pos);
}

uint8_t Arducam_Mega::readByte() {
    if (fake_cam::s.pos >= fake_cam::s.image.size()) return 0;
    return fake_cam::s.image[fake_cam::s.pos++];
}
