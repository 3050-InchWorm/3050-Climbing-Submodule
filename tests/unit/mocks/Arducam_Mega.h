/*
 * Arducam_Mega.h (test mock) - streams fake_cam::s.image as the "photo".
 */

#ifndef MOCK_ARDUCAM_MEGA_H
#define MOCK_ARDUCAM_MEGA_H

#include <Arduino.h>
#include <vector>

typedef enum {
    CAM_IMAGE_MODE_QQVGA = 0x00,
    CAM_IMAGE_MODE_QVGA  = 0x01,
    CAM_IMAGE_MODE_VGA   = 0x02,
} CAM_IMAGE_MODE;

typedef enum {
    CAM_IMAGE_PIX_FMT_JPG    = 0x01,
    CAM_IMAGE_PIX_FMT_RGB565 = 0x02,
} CAM_IMAGE_PIX_FMT;

typedef enum { CAM_ERR_SUCCESS = 0 } CamStatus;

class Arducam_Mega {
public:
    explicit Arducam_Mega(int csPin);
    CamStatus begin();
    CamStatus takePicture(CAM_IMAGE_MODE mode, CAM_IMAGE_PIX_FMT format);
    uint32_t getReceivedLength();
    uint8_t readByte();
};

namespace fake_cam {
// Set by the Arducam_Mega constructor. A plain int (constant-initialized) so
// it is valid even when the camera is a global constructed before State.
extern int constructedCsPin;
struct State {
    int beginCalls = 0;
    std::vector<int> modesAtBegin;    // pin modes when begin() was called
    std::vector<int> levelsAtBegin;   // pin levels when begin() was called
    int pictures = 0;
    int lastMode = -1;
    int lastFormat = -1;
    std::vector<uint8_t> image;       // bytes the camera will "send"
    size_t pos = 0;
};
extern State s;
void reset();
}  // namespace fake_cam

#endif  // MOCK_ARDUCAM_MEGA_H
