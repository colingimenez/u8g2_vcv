#ifndef U8G2_VCV_TEST_HELPERS_H
#define U8G2_VCV_TEST_HELPERS_H

#include <U8G2Widget.h>
#include <string>
#include <sstream>

// Buffer size constants
static constexpr int BUF_W = DISPLAY_WIDTH_PX;
static constexpr int BUF_H = DISPLAY_HEIGHT_PX;
static constexpr int BUF_BYTES = BUF_W * BUF_H / 8;

// Test fixture: constructs a U8G2Display ready for buffer-level testing.
struct TestableDisplay {
    U8G2Display display;

    TestableDisplay() {
        display.begin();
        display.setDrawColor(1);
        display.clearBuffer();
    }

    // Read a pixel from the drawing buffer (before sendBuffer).
    bool getTempBit(const int x, const int y) {
        const uint8_t *buf = display.getBufferPtr();
        const int idx = y * BUF_W + x;
        return (buf[idx / 8] >> (idx % 8)) & 1;
    }

    // Get the raw drawing buffer pointer.
    uint8_t *tempBuffer() { return display.getBufferPtr(); }

    // Count set pixels in the drawing buffer.
    int countSetPixels() {
        const uint8_t *buf = display.getBufferPtr();
        int count = 0;
        for (int i = 0; i < BUF_BYTES; i++) {
            uint8_t b = buf[i];
            while (b) { count += b & 1; b >>= 1; }
        }
        return count;
    }

    // Check if the drawing buffer is entirely zero.
    bool isBufferClear() {
        const uint8_t *buf = display.getBufferPtr();
        for (int i = 0; i < BUF_BYTES; i++) {
            if (buf[i] != 0) return false;
        }
        return true;
    }

    // Check if the drawing buffer is entirely filled (all bits set).
    bool isBufferFull() {
        const uint8_t *buf = display.getBufferPtr();
        for (int i = 0; i < BUF_BYTES; i++) {
            if (buf[i] != 0xFF) return false;
        }
        return true;
    }

    // Dump the drawing buffer as ASCII art for debugging.
    std::string dumpBuffer() {
        std::ostringstream os;
        for (int y = 0; y < BUF_H; y++) {
            for (int x = 0; x < BUF_W; x++) {
                os << (getTempBit(x, y) ? '#' : '.');
            }
            os << '\n';
        }
        return os.str();
    }
};

#endif // U8G2_VCV_TEST_HELPERS_H
