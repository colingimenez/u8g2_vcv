#include <catch2/catch_test_macros.hpp>
#include "test_helpers.h"

// ---- drawXBMP ----

TEST_CASE("drawXBMP 8x1 LSB-first ordering", "[xbmp]") {
    TestableDisplay d;
    // 0x01 = bit 0 set -> pixel at x=0
    // 0x80 = bit 7 set -> pixel at x=7
    constexpr uint8_t bmp[] = {0x01};
    d.display.drawXBMP(0, 0, 8, 1, bmp);
    REQUIRE(d.getTempBit(0, 0));
    REQUIRE_FALSE(d.getTempBit(1, 0));
    REQUIRE_FALSE(d.getTempBit(7, 0));
}

TEST_CASE("drawXBMP 8x1 all bits set", "[xbmp]") {
    TestableDisplay d;
    constexpr uint8_t bmp[] = {0xFF};
    d.display.drawXBMP(0, 0, 8, 1, bmp);
    for (int x = 0; x < 8; x++)
        REQUIRE(d.getTempBit(x, 0));
    REQUIRE(d.countSetPixels() == 8);
}

TEST_CASE("drawXBMP 16x2 multi-row", "[xbmp]") {
    TestableDisplay d;
    // Row 0: 0xFF 0x00 -> pixels 0-7 on, 8-15 off
    // Row 1: 0x00 0xFF -> pixels 0-7 off, 8-15 on
    constexpr uint8_t bmp[] = {0xFF, 0x00, 0x00, 0xFF};
    d.display.drawXBMP(0, 0, 16, 2, bmp);
    for (int x = 0; x < 8; x++) {
        REQUIRE(d.getTempBit(x, 0));
        REQUIRE_FALSE(d.getTempBit(x, 1));
    }
    for (int x = 8; x < 16; x++) {
        REQUIRE_FALSE(d.getTempBit(x, 0));
        REQUIRE(d.getTempBit(x, 1));
    }
}

TEST_CASE("drawXBMP non-byte-aligned width 12x1", "[xbmp]") {
    TestableDisplay d;
    // 12 pixels wide = 2 bytes per row, last 4 bits of byte 2 unused
    // byte 0 = 0xFF (pixels 0-7), byte 1 = 0x0F (pixels 8-11 set, bits 4-7 ignored)
    constexpr uint8_t bmp[] = {0xFF, 0x0F};
    d.display.drawXBMP(0, 0, 12, 1, bmp);
    for (int x = 0; x < 12; x++)
        REQUIRE(d.getTempBit(x, 0));
    REQUIRE(d.countSetPixels() == 12);
}

TEST_CASE("drawXBMP transparent mode skips clear pixels", "[xbmp]") {
    TestableDisplay d;
    // Fill background
    d.display.drawBox(0, 0, 8, 1);
    // Draw bitmap in transparent mode (mode 1)
    d.display.setBitmapMode(1);
    // 0xAA = 10101010 LSB-first: pixels 1,3,5,7 set; 0,2,4,6 clear
    constexpr uint8_t bmp[] = {0xAA};
    d.display.drawXBMP(0, 0, 8, 1, bmp);
    // In transparent mode, clear bits in bitmap should NOT clear background
    // All pixels should still be set (background kept where bitmap has 0)
    for (int x = 0; x < 8; x++)
        REQUIRE(d.getTempBit(x, 0));
}

TEST_CASE("drawXBMP opaque mode clears background pixels", "[xbmp]") {
    TestableDisplay d;
    // Fill background
    d.display.drawBox(0, 0, 8, 1);
    // Draw bitmap in opaque mode (mode 0, default)
    d.display.setBitmapMode(0);
    constexpr uint8_t bmp[] = {0xAA};
    d.display.drawXBMP(0, 0, 8, 1, bmp);
    // 0xAA LSB-first: bit 0=0, bit 1=1, bit 2=0, bit 3=1, ...
    REQUIRE_FALSE(d.getTempBit(0, 0));
    REQUIRE(d.getTempBit(1, 0));
    REQUIRE_FALSE(d.getTempBit(2, 0));
    REQUIRE(d.getTempBit(3, 0));
}

TEST_CASE("drawXBMP with offset position", "[xbmp]") {
    TestableDisplay d;
    constexpr uint8_t bmp[] = {0x01};
    d.display.drawXBMP(10, 20, 8, 1, bmp);
    REQUIRE(d.getTempBit(10, 20));
    REQUIRE_FALSE(d.getTempBit(11, 20));
    REQUIRE(d.countSetPixels() == 1);
}

// ---- drawBitmap ----

TEST_CASE("drawBitmap MSB-first ordering", "[bitmap]") {
    TestableDisplay d;
    // 0x80 MSB-first: bit 7 = leftmost pixel -> pixel at x=0
    constexpr uint8_t bmp[] = {0x80};
    d.display.drawBitmap(0, 0, 1, 1, bmp);
    REQUIRE(d.getTempBit(0, 0));
    REQUIRE_FALSE(d.getTempBit(7, 0));
}

TEST_CASE("drawBitmap 0x01 sets rightmost pixel", "[bitmap]") {
    TestableDisplay d;
    // 0x01 MSB-first: bit 0 = rightmost pixel -> pixel at x=7
    constexpr uint8_t bmp[] = {0x01};
    d.display.drawBitmap(0, 0, 1, 1, bmp);
    REQUIRE_FALSE(d.getTempBit(0, 0));
    REQUIRE(d.getTempBit(7, 0));
}

TEST_CASE("drawBitmap 2 bytes wide", "[bitmap]") {
    TestableDisplay d;
    // 2 bytes per row = 16 pixels. First byte all on, second all off.
    constexpr uint8_t bmp[] = {0xFF, 0x00};
    d.display.drawBitmap(0, 0, 2, 1, bmp);
    for (int x = 0; x < 8; x++)
        REQUIRE(d.getTempBit(x, 0));
    for (int x = 8; x < 16; x++)
        REQUIRE_FALSE(d.getTempBit(x, 0));
}
