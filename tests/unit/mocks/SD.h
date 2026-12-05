/*
 * SD.h (test mock) - an in-memory SD card.
 * fake_sd::s.files maps file name -> contents.
 */

#ifndef MOCK_SD_H
#define MOCK_SD_H

#include <Arduino.h>
#include <map>
#include <set>
#include <string>

#define FILE_READ  0x01
#define FILE_WRITE 0x13   // like the real library: create + append

class File : public Print {
public:
    File() {}
    explicit File(const std::string &name) : name_(name), open_(true) {}
    size_t write(uint8_t b) override;
    size_t write(const uint8_t *buf, size_t n) override;
    using Print::write;
    void close();
    operator bool() const { return open_; }
    const char *name() const { return name_.c_str(); }

private:
    std::string name_;
    bool open_ = false;
};

class SDClass {
public:
    bool begin(uint8_t csPin);
    bool exists(const char *path);
    File open(const char *path, uint8_t mode = FILE_READ);
};

extern SDClass SD;

namespace fake_sd {
struct State {
    bool beginResult = true;
    int beginCalls = 0;
    int beginCsPin = -1;
    std::map<std::string, std::string> files;
    std::set<std::string> failOpen;   // names that SD.open() refuses
    int openHandles = 0;              // files opened and not yet closed
};
extern State s;
void reset();
}  // namespace fake_sd

#endif  // MOCK_SD_H
