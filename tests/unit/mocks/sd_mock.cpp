#include <SD.h>

SDClass SD;

namespace fake_sd {
State s;
void reset() { s = State(); }
}  // namespace fake_sd

size_t File::write(uint8_t b) {
    if (!open_) return 0;
    fake_sd::s.files[name_] += static_cast<char>(b);
    return 1;
}

size_t File::write(const uint8_t *buf, size_t n) {
    if (!open_) return 0;
    fake_sd::s.files[name_].append(reinterpret_cast<const char *>(buf), n);
    return n;
}

void File::close() {
    if (open_) {
        open_ = false;
        fake_sd::s.openHandles--;
    }
}

bool SDClass::begin(uint8_t csPin) {
    fake_sd::s.beginCalls++;
    fake_sd::s.beginCsPin = csPin;
    return fake_sd::s.beginResult;
}

bool SDClass::exists(const char *path) { return fake_sd::s.files.count(path) > 0; }

File SDClass::open(const char *path, uint8_t mode) {
    if (fake_sd::s.failOpen.count(path)) return File();
    if (mode == FILE_READ && !fake_sd::s.files.count(path)) return File();
    fake_sd::s.files[path];   // create if missing (append mode keeps contents)
    fake_sd::s.openHandles++;
    return File(path);
}
