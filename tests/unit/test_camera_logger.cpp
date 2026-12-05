/*
 * test_camera_logger.cpp - Arducam capture to SD + climb.csv (camera_logger.cpp)
 *
 * camera_logger.cpp is #included (not linked) so the tests can reset its
 * private imageCount between tests.
 */

#include "camera_logger.cpp"   // found through -I on the sketch folder

#include "test_framework.h"

static void setUp() {
    mock::reset();
    fake_sd::reset();
    fake_cam::reset();
    imageCount = 0;
    imageName[0] = '\0';
}

// A fake JPEG: FF D8, n body bytes (never 0xFF), FF D9
static std::vector<uint8_t> makeJpeg(size_t n) {
    std::vector<uint8_t> v = {0xFF, 0xD8};
    for (size_t i = 0; i < n; i++) v.push_back(static_cast<uint8_t>(i % 200));
    v.push_back(0xFF);
    v.push_back(0xD9);
    return v;
}

static std::string asString(const std::vector<uint8_t> &v) { return std::string(v.begin(), v.end()); }

TEST(camera_object_uses_cam_cs_pin) { CHECK_EQ(fake_cam::constructedCsPin, (int)CAM_CS); }

TEST(init_deselects_spi_devices_before_camera_starts) {
    CHECK(cameraLoggerInit());
    REQUIRE(fake_cam::s.beginCalls == 1);
    CHECK_EQ(fake_cam::s.modesAtBegin[SPI_HW_SS], OUTPUT);
    CHECK_EQ(fake_cam::s.modesAtBegin[SD_CS], OUTPUT);
    CHECK_EQ(fake_cam::s.modesAtBegin[CAM_CS], OUTPUT);
    CHECK_EQ(fake_cam::s.levelsAtBegin[SD_CS], HIGH);
    CHECK_EQ(fake_cam::s.levelsAtBegin[CAM_CS], HIGH);
}

TEST(init_mounts_sd_on_sd_cs) {
    CHECK(cameraLoggerInit());
    CHECK_EQ(fake_sd::s.beginCsPin, (int)SD_CS);
}

TEST(init_fails_without_sd_card) {
    fake_sd::s.beginResult = false;
    CHECK(!cameraLoggerInit());
    CHECK_CONTAINS(Serial.output, "SD card error");
}

TEST(capture_saves_exact_jpeg_and_logs_it) {
    fake_cam::s.image = makeJpeg(20);
    CHECK(captureImage(500, 120, true));
    CHECK_EQ(fake_cam::s.lastMode, (int)CAM_IMAGE_MODE_QVGA);
    CHECK_EQ(fake_cam::s.lastFormat, (int)CAM_IMAGE_PIX_FMT_JPG);
    REQUIRE(fake_sd::s.files.count("0.jpg"));
    CHECK(fake_sd::s.files["0.jpg"] == asString(fake_cam::s.image));
    CHECK_EQ(fake_sd::s.files["climb.csv"], std::string("0.jpg,500,120,up\r\n"));
    CHECK_EQ(fake_sd::s.openHandles, 0);
}

TEST(capture_larger_than_buffer_is_written_intact) {
    fake_cam::s.image = makeJpeg(10 * IMAGE_BUFFER_SIZE + 7);
    CHECK(captureImage(1, 2, true));
    CHECK(fake_sd::s.files["0.jpg"] == asString(fake_cam::s.image));
}

TEST(bytes_before_and_after_the_jpeg_are_dropped) {
    std::vector<uint8_t> jpeg = makeJpeg(30);
    std::vector<uint8_t> stream = {0x00, 0x12, 0x34};
    stream.insert(stream.end(), jpeg.begin(), jpeg.end());
    stream.push_back(0xAA);
    stream.push_back(0xBB);
    fake_cam::s.image = stream;
    CHECK(captureImage(1, 2, true));
    CHECK(fake_sd::s.files["0.jpg"] == asString(jpeg));
}

TEST(descending_is_logged_as_down) {
    fake_cam::s.image = makeJpeg(5);
    CHECK(captureImage(300, 40, false));
    CHECK_EQ(fake_sd::s.files["climb.csv"], std::string("0.jpg,300,40,down\r\n"));
}

TEST(skips_existing_file_names) {
    fake_sd::s.files["0.jpg"] = "old";
    fake_sd::s.files["1.jpg"] = "old";
    fake_cam::s.image = makeJpeg(5);
    CHECK(captureImage(1, 2, true));
    CHECK(fake_sd::s.files.count("2.jpg"));
    CHECK_EQ(fake_sd::s.files["0.jpg"], std::string("old"));   // not overwritten
    CHECK_EQ(fake_sd::s.files["1.jpg"], std::string("old"));
}

TEST(successive_captures_append_to_the_log) {
    fake_cam::s.image = makeJpeg(5);
    CHECK(captureImage(100, 40, true));
    CHECK(captureImage(200, 40, true));
    CHECK(fake_sd::s.files.count("0.jpg"));
    CHECK(fake_sd::s.files.count("1.jpg"));
    CHECK_EQ(fake_sd::s.files["climb.csv"], std::string("0.jpg,100,40,up\r\n1.jpg,200,40,up\r\n"));
}

TEST(fails_when_no_file_names_left) {
    imageCount = 65535;
    fake_cam::s.image = makeJpeg(5);
    CHECK(!captureImage(1, 2, true));
    CHECK_CONTAINS(Serial.output, "No free file names");
}

TEST(fails_when_image_file_cannot_open) {
    fake_sd::s.failOpen.insert("0.jpg");
    fake_cam::s.image = makeJpeg(5);
    CHECK(!captureImage(1, 2, true));
    CHECK_CONTAINS(Serial.output, "File open failed");
    CHECK(!fake_sd::s.files.count("climb.csv"));
}

TEST(fails_when_jpeg_end_never_arrives) {
    std::vector<uint8_t> partial = makeJpeg(50);
    partial.resize(partial.size() - 2);   // drop FF D9
    fake_cam::s.image = partial;
    CHECK(!captureImage(1, 2, true));
    CHECK(!fake_sd::s.files.count("climb.csv"));   // nothing logged
    CHECK_EQ(fake_sd::s.openHandles, 0);            // file was closed
}

TEST(fails_when_no_jpeg_in_stream) {
    fake_cam::s.image = {0x01, 0x02, 0x03, 0x04};
    CHECK(!captureImage(1, 2, true));
    CHECK(fake_sd::s.files.empty());
}

TEST(log_failure_does_not_fail_the_capture) {
    fake_sd::s.failOpen.insert("climb.csv");
    fake_cam::s.image = makeJpeg(5);
    CHECK(captureImage(1, 2, true));
    CHECK(fake_sd::s.files.count("0.jpg"));
    CHECK_CONTAINS(Serial.output, "Log open failed");
}

TEST_MAIN("camera_logger", setUp)
