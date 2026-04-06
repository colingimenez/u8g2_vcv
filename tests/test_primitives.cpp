#include <catch2/catch_test_macros.hpp>
#include "test_helpers.h"

// ---- drawPixel ----

TEST_CASE("drawPixel sets correct bit at (0,0)", "[pixel]") {
    TestableDisplay d;
    d.display.drawPixel(0, 0);
    REQUIRE(d.getTempBit(0, 0));
    REQUIRE(d.countSetPixels() == 1);
}

TEST_CASE("drawPixel sets correct bit at (127,63)", "[pixel]") {
    TestableDisplay d;
    d.display.drawPixel(127, 63);
    REQUIRE(d.getTempBit(127, 63));
    REQUIRE(d.countSetPixels() == 1);
}

TEST_CASE("drawPixel mid-byte position", "[pixel]") {
    TestableDisplay d;
    d.display.drawPixel(5, 3);
    REQUIRE(d.getTempBit(5, 3));
    REQUIRE(d.countSetPixels() == 1);
}

TEST_CASE("drawPixel color 0 clears a set pixel", "[pixel]") {
    TestableDisplay d;
    d.display.drawPixel(10, 10);
    REQUIRE(d.getTempBit(10, 10));
    d.display.setDrawColor(0);
    d.display.drawPixel(10, 10);
    REQUIRE_FALSE(d.getTempBit(10, 10));
}

TEST_CASE("drawPixel color 2 XOR toggles pixel", "[pixel]") {
    TestableDisplay d;
    d.display.setDrawColor(2);
    d.display.drawPixel(20, 20);
    REQUIRE(d.getTempBit(20, 20));
    d.display.drawPixel(20, 20);
    REQUIRE_FALSE(d.getTempBit(20, 20));
}

TEST_CASE("drawPixel clipped outside clip window", "[pixel]") {
    TestableDisplay d;
    d.display.setClipWindow(10, 10, 20, 20);
    d.display.drawPixel(5, 5);
    REQUIRE(d.isBufferClear());
}

TEST_CASE("drawPixel inside clip window", "[pixel]") {
    TestableDisplay d;
    d.display.setClipWindow(10, 10, 20, 20);
    d.display.drawPixel(15, 15);
    REQUIRE(d.getTempBit(15, 15));
}

TEST_CASE("drawPixel with R2 rotation", "[pixel][rotation]") {
    TestableDisplay d;
    d.display.setDisplayRotation(U8G2_R2);
    d.display.drawPixel(0, 0);
    // R2: logical (0,0) -> physical (127, 63)
    const uint8_t *buf = d.tempBuffer();
    constexpr int idx = 63 * BUF_W + 127;
    REQUIRE(((buf[idx / 8] >> (idx % 8)) & 1) == 1);
}

TEST_CASE("drawPixel with MIRROR rotation", "[pixel][rotation]") {
    TestableDisplay d;
    d.display.setDisplayRotation(U8G2_MIRROR);
    d.display.drawPixel(0, 0);
    // MIRROR: logical (0,0) -> physical (127, 0)
    const uint8_t *buf = d.tempBuffer();
    constexpr int idx = 0 * BUF_W + 127;
    REQUIRE(((buf[idx / 8] >> (idx % 8)) & 1) == 1);
}

TEST_CASE("drawPixel negative coords are clipped", "[pixel]") {
    TestableDisplay d;
    d.display.drawPixel(-1, -1);
    REQUIRE(d.isBufferClear());
}

TEST_CASE("drawPixel beyond display bounds are clipped", "[pixel]") {
    TestableDisplay d;
    d.display.drawPixel(128, 64);
    REQUIRE(d.isBufferClear());
}

// ---- drawHLine ----

TEST_CASE("drawHLine full row", "[hline]") {
    TestableDisplay d;
    d.display.drawHLine(0, 0, 128);
    for (int x = 0; x < 128; x++) {
        REQUIRE(d.getTempBit(x, 0));
    }
    // Row 1 should be empty
    for (int x = 0; x < 128; x++) {
        REQUIRE_FALSE(d.getTempBit(x, 1));
    }
}

TEST_CASE("drawHLine byte-aligned 8 pixels", "[hline]") {
    TestableDisplay d;
    d.display.drawHLine(8, 0, 8);
    const uint8_t *buf = d.tempBuffer();
    REQUIRE(buf[1] == 0xFF);  // byte 1 = pixels 8-15
    REQUIRE(buf[0] == 0x00);  // byte 0 untouched
    REQUIRE(buf[2] == 0x00);  // byte 2 untouched
}

TEST_CASE("drawHLine unaligned spanning 3 bytes", "[hline]") {
    TestableDisplay d;
    d.display.drawHLine(3, 0, 13);
    for (int x = 0; x < 128; x++) {
        if (x >= 3 && x < 16)
            REQUIRE(d.getTempBit(x, 0));
        else
            REQUIRE_FALSE(d.getTempBit(x, 0));
    }
}

TEST_CASE("drawHLine single pixel", "[hline]") {
    TestableDisplay d;
    d.display.drawHLine(50, 30, 1);
    REQUIRE(d.getTempBit(50, 30));
    REQUIRE(d.countSetPixels() == 1);
}

TEST_CASE("drawHLine zero length draws nothing", "[hline]") {
    TestableDisplay d;
    d.display.drawHLine(0, 0, 0);
    REQUIRE(d.isBufferClear());
}

TEST_CASE("drawHLine negative length draws nothing", "[hline]") {
    TestableDisplay d;
    d.display.drawHLine(0, 0, -5);
    REQUIRE(d.isBufferClear());
}

TEST_CASE("drawHLine clipped left", "[hline]") {
    TestableDisplay d;
    d.display.setClipWindow(10, 0, 128, 64);
    d.display.drawHLine(5, 0, 20);
    for (int x = 0; x < 10; x++)
        REQUIRE_FALSE(d.getTempBit(x, 0));
    for (int x = 10; x < 25; x++)
        REQUIRE(d.getTempBit(x, 0));
}

TEST_CASE("drawHLine clipped right", "[hline]") {
    TestableDisplay d;
    d.display.setClipWindow(0, 0, 50, 64);
    d.display.drawHLine(40, 0, 20);
    for (int x = 40; x < 50; x++)
        REQUIRE(d.getTempBit(x, 0));
    for (int x = 50; x < 60; x++)
        REQUIRE_FALSE(d.getTempBit(x, 0));
}

TEST_CASE("drawHLine fully clipped", "[hline]") {
    TestableDisplay d;
    d.display.setClipWindow(50, 50, 60, 60);
    d.display.drawHLine(0, 0, 10);
    REQUIRE(d.isBufferClear());
}

TEST_CASE("drawHLine color 0 clears pixels", "[hline]") {
    TestableDisplay d;
    d.display.drawHLine(0, 0, 128);  // fill row
    d.display.setDrawColor(0);
    d.display.drawHLine(10, 0, 10);  // clear 10 pixels
    for (int x = 10; x < 20; x++)
        REQUIRE_FALSE(d.getTempBit(x, 0));
    REQUIRE(d.getTempBit(0, 0));
    REQUIRE(d.getTempBit(25, 0));
}

TEST_CASE("drawHLine XOR mode", "[hline]") {
    TestableDisplay d;
    d.display.drawHLine(0, 0, 128);
    d.display.setDrawColor(2);
    d.display.drawHLine(0, 0, 128);
    // XOR: all pixels should be cleared
    for (int x = 0; x < 128; x++)
        REQUIRE_FALSE(d.getTempBit(x, 0));
}

TEST_CASE("drawHLine all rotations produce correct pixel count", "[hline][rotation]") {
    const uint8_t rotations[] = {U8G2_R0, U8G2_R1, U8G2_R2, U8G2_R3, U8G2_MIRROR, U8G2_MIRROR_VERTICAL};
    for (auto rot : rotations) {
        TestableDisplay d;
        d.display.setDisplayRotation(rot);
        d.display.drawHLine(0, 0, 10);
        REQUIRE(d.countSetPixels() == 10);
    }
}

// ---- drawVLine ----

TEST_CASE("drawVLine full column", "[vline]") {
    TestableDisplay d;
    d.display.drawVLine(0, 0, 64);
    for (int y = 0; y < 64; y++)
        REQUIRE(d.getTempBit(0, y));
    REQUIRE(d.countSetPixels() == 64);
}

TEST_CASE("drawVLine single pixel", "[vline]") {
    TestableDisplay d;
    d.display.drawVLine(10, 10, 1);
    REQUIRE(d.getTempBit(10, 10));
    REQUIRE(d.countSetPixels() == 1);
}

TEST_CASE("drawVLine zero length draws nothing", "[vline]") {
    TestableDisplay d;
    d.display.drawVLine(0, 0, 0);
    REQUIRE(d.isBufferClear());
}

TEST_CASE("drawVLine clipped top", "[vline]") {
    TestableDisplay d;
    d.display.setClipWindow(0, 10, 128, 64);
    d.display.drawVLine(0, 5, 20);
    for (int y = 0; y < 10; y++)
        REQUIRE_FALSE(d.getTempBit(0, y));
    for (int y = 10; y < 25; y++)
        REQUIRE(d.getTempBit(0, y));
}

TEST_CASE("drawVLine all rotations produce correct pixel count", "[vline][rotation]") {
    const uint8_t rotations[] = {U8G2_R0, U8G2_R1, U8G2_R2, U8G2_R3, U8G2_MIRROR, U8G2_MIRROR_VERTICAL};
    for (auto rot : rotations) {
        TestableDisplay d;
        d.display.setDisplayRotation(rot);
        d.display.drawVLine(0, 0, 10);
        REQUIRE(d.countSetPixels() == 10);
    }
}

// ---- drawLine ----

TEST_CASE("drawLine horizontal", "[line]") {
    TestableDisplay d;
    d.display.drawLine(0, 0, 10, 0);
    REQUIRE(d.countSetPixels() == 11);
    for (int x = 0; x <= 10; x++)
        REQUIRE(d.getTempBit(x, 0));
}

TEST_CASE("drawLine vertical", "[line]") {
    TestableDisplay d;
    d.display.drawLine(0, 0, 0, 10);
    REQUIRE(d.countSetPixels() == 11);
    for (int y = 0; y <= 10; y++)
        REQUIRE(d.getTempBit(0, y));
}

TEST_CASE("drawLine diagonal", "[line]") {
    TestableDisplay d;
    d.display.drawLine(0, 0, 10, 10);
    REQUIRE(d.countSetPixels() == 11);
    for (int i = 0; i <= 10; i++)
        REQUIRE(d.getTempBit(i, i));
}

TEST_CASE("drawLine single point", "[line]") {
    TestableDisplay d;
    d.display.drawLine(5, 5, 5, 5);
    REQUIRE(d.countSetPixels() == 1);
    REQUIRE(d.getTempBit(5, 5));
}

TEST_CASE("drawLine reverse direction same pixels", "[line]") {
    TestableDisplay d;
    d.display.drawLine(10, 10, 0, 0);
    int count1 = d.countSetPixels();
    uint8_t buf1[BUF_BYTES];
    std::memcpy(buf1, d.tempBuffer(), BUF_BYTES);

    d.display.clearBuffer();
    d.display.drawLine(0, 0, 10, 10);
    REQUIRE(d.countSetPixels() == count1);
    REQUIRE(std::memcmp(buf1, d.tempBuffer(), BUF_BYTES) == 0);
}

// ---- drawBox ----

TEST_CASE("drawBox full screen", "[box]") {
    TestableDisplay d;
    d.display.drawBox(0, 0, 128, 64);
    REQUIRE(d.isBufferFull());
}

TEST_CASE("drawBox 1x1", "[box]") {
    TestableDisplay d;
    d.display.drawBox(10, 10, 1, 1);
    REQUIRE(d.getTempBit(10, 10));
    REQUIRE(d.countSetPixels() == 1);
}

TEST_CASE("drawBox zero width draws nothing", "[box]") {
    TestableDisplay d;
    d.display.drawBox(0, 0, 0, 5);
    REQUIRE(d.isBufferClear());
}

TEST_CASE("drawBox zero height draws nothing", "[box]") {
    TestableDisplay d;
    d.display.drawBox(0, 0, 5, 0);
    REQUIRE(d.isBufferClear());
}

TEST_CASE("drawBox 10x10 pixel count", "[box]") {
    TestableDisplay d;
    d.display.drawBox(5, 5, 10, 10);
    REQUIRE(d.countSetPixels() == 100);
}

// ---- drawFrame ----

TEST_CASE("drawFrame 10x10 draws border only", "[frame]") {
    TestableDisplay d;
    d.display.drawFrame(10, 10, 10, 10);
    // Border pixels
    for (int x = 10; x < 20; x++) {
        REQUIRE(d.getTempBit(x, 10));
        REQUIRE(d.getTempBit(x, 19));
    }
    for (int y = 11; y < 19; y++) {
        REQUIRE(d.getTempBit(10, y));
        REQUIRE(d.getTempBit(19, y));
    }
    // Interior should be empty
    for (int y = 11; y < 19; y++)
        for (int x = 11; x < 19; x++)
            REQUIRE_FALSE(d.getTempBit(x, y));
}

TEST_CASE("drawFrame 1x1 draws single pixel", "[frame]") {
    TestableDisplay d;
    d.display.drawFrame(5, 5, 1, 1);
    REQUIRE(d.countSetPixels() == 1);
    REQUIRE(d.getTempBit(5, 5));
}

TEST_CASE("drawFrame 2x2 draws 4 pixels", "[frame]") {
    TestableDisplay d;
    d.display.drawFrame(5, 5, 2, 2);
    REQUIRE(d.countSetPixels() == 4);
}

TEST_CASE("drawFrame zero size draws nothing", "[frame]") {
    TestableDisplay d;
    d.display.drawFrame(0, 0, 0, 0);
    REQUIRE(d.isBufferClear());
}
