#include <catch2/catch_test_macros.hpp>
#include "test_helpers.h"

// ---- Color Index ----

TEST_CASE("Default draw color is 0", "[color]") {
    TestableDisplay d;
    // We set it to 1 in the fixture but test the raw default
    U8G2Display raw;
    REQUIRE(raw.getDrawColor() == 0);
}

TEST_CASE("setDrawColor and getDrawColor round-trip", "[color]") {
    TestableDisplay d;
    d.display.setDrawColor(1);
    REQUIRE(d.display.getDrawColor() == 1);
    d.display.setDrawColor(0);
    REQUIRE(d.display.getDrawColor() == 0);
    d.display.setDrawColor(2);
    REQUIRE(d.display.getDrawColor() == 2);
}

TEST_CASE("setColorIndex is alias for setDrawColor", "[color]") {
    TestableDisplay d;
    d.display.setColorIndex(2);
    REQUIRE(d.display.getDrawColor() == 2);
}

// ---- Clip Window ----

TEST_CASE("Default clip window is full display", "[clip]") {
    TestableDisplay d;
    REQUIRE(d.display.isIntersection(0, 0, 128, 64));
}

TEST_CASE("setClipWindow restricts drawing", "[clip]") {
    TestableDisplay d;
    d.display.setClipWindow(10, 10, 20, 20);
    d.display.drawBox(0, 0, 128, 64);
    // Only the clip area should be filled
    REQUIRE_FALSE(d.getTempBit(5, 5));
    REQUIRE(d.getTempBit(10, 10));
    REQUIRE(d.getTempBit(19, 19));
    REQUIRE_FALSE(d.getTempBit(20, 20));
}

TEST_CASE("setMaxClipWindow restores full display", "[clip]") {
    TestableDisplay d;
    d.display.setClipWindow(10, 10, 20, 20);
    d.display.setMaxClipWindow();
    d.display.drawBox(0, 0, 128, 64);
    REQUIRE(d.isBufferFull());
}

TEST_CASE("Clip window clamps to display bounds", "[clip]") {
    TestableDisplay d;
    d.display.setClipWindow(-10, -10, 200, 200);
    d.display.drawBox(0, 0, 128, 64);
    REQUIRE(d.isBufferFull());
}

TEST_CASE("isIntersection true when overlapping clip", "[clip]") {
    TestableDisplay d;
    d.display.setClipWindow(10, 10, 50, 50);
    REQUIRE(d.display.isIntersection(20, 20, 30, 30));
}

TEST_CASE("isIntersection false when outside clip", "[clip]") {
    TestableDisplay d;
    d.display.setClipWindow(10, 10, 50, 50);
    REQUIRE_FALSE(d.display.isIntersection(0, 0, 5, 5));
    REQUIRE_FALSE(d.display.isIntersection(60, 60, 70, 70));
}

// ---- Rotation ----

TEST_CASE("R0 logical dimensions 128x64", "[rotation]") {
    TestableDisplay d;
    d.display.setDisplayRotation(U8G2_R0);
    REQUIRE(d.display.getDisplayWidth() == 128);
    REQUIRE(d.display.getDisplayHeight() == 64);
}

TEST_CASE("R1 logical dimensions 64x128", "[rotation]") {
    TestableDisplay d;
    d.display.setDisplayRotation(U8G2_R1);
    REQUIRE(d.display.getDisplayWidth() == 64);
    REQUIRE(d.display.getDisplayHeight() == 128);
}

TEST_CASE("R2 logical dimensions 128x64", "[rotation]") {
    TestableDisplay d;
    d.display.setDisplayRotation(U8G2_R2);
    REQUIRE(d.display.getDisplayWidth() == 128);
    REQUIRE(d.display.getDisplayHeight() == 64);
}

TEST_CASE("R3 logical dimensions 64x128", "[rotation]") {
    TestableDisplay d;
    d.display.setDisplayRotation(U8G2_R3);
    REQUIRE(d.display.getDisplayWidth() == 64);
    REQUIRE(d.display.getDisplayHeight() == 128);
}

TEST_CASE("setFlipMode 1 sets R2", "[rotation]") {
    TestableDisplay d;
    d.display.setFlipMode(1);
    // Verify by drawing at logical (0,0) and checking physical (127,63)
    d.display.drawPixel(0, 0);
    const uint8_t *buf = d.tempBuffer();
    constexpr int idx = 63 * BUF_W + 127;
    REQUIRE(((buf[idx / 8] >> (idx % 8)) & 1) == 1);
}

TEST_CASE("setFlipMode 0 sets R0", "[rotation]") {
    TestableDisplay d;
    d.display.setFlipMode(0);
    d.display.drawPixel(0, 0);
    const uint8_t *buf = d.tempBuffer();
    REQUIRE((buf[0] & 1) == 1);
}

// ---- Buffer Management ----

TEST_CASE("clearBuffer zeros drawing buffer", "[buffer]") {
    TestableDisplay d;
    d.display.drawBox(0, 0, 128, 64);
    REQUIRE(d.isBufferFull());
    d.display.clearBuffer();
    REQUIRE(d.isBufferClear());
}

TEST_CASE("sendBuffer swaps buffers and clears temp", "[buffer]") {
    TestableDisplay d;
    d.display.drawPixel(10, 10);
    REQUIRE(d.getTempBit(10, 10));
    d.display.sendBuffer();
    // After sendBuffer, drawing buffer should be clear
    REQUIRE(d.isBufferClear());
}

TEST_CASE("Double sendBuffer without drawing gives blank frame", "[buffer]") {
    TestableDisplay d;
    d.display.drawBox(0, 0, 128, 64);
    d.display.sendBuffer();
    d.display.sendBuffer();
    // After second send, the front buffer should be the cleared temp from first send
    REQUIRE(d.isBufferClear());
}

TEST_CASE("getBufferSize returns 1024", "[buffer]") {
    TestableDisplay d;
    REQUIRE(d.display.getBufferSize() == 1024);
}

TEST_CASE("firstPage clears buffer when autoPageClear", "[buffer]") {
    TestableDisplay d;
    d.display.drawBox(0, 0, 128, 64);
    d.display.firstPage();
    REQUIRE(d.isBufferClear());
}

TEST_CASE("firstPage does not clear when autoPageClear is off", "[buffer]") {
    TestableDisplay d;
    d.display.setAutoPageClear(0);
    d.display.drawBox(0, 0, 128, 64);
    d.display.firstPage();
    REQUIRE(d.isBufferFull());
}

TEST_CASE("nextPage calls sendBuffer", "[buffer]") {
    TestableDisplay d;
    d.display.firstPage();
    d.display.drawPixel(5, 5);
    bool result = d.display.nextPage();
    REQUIRE_FALSE(result);
    // After nextPage, drawing buffer should be clear (sendBuffer was called)
    REQUIRE(d.isBufferClear());
}

TEST_CASE("clearDisplay zeros both buffers", "[buffer]") {
    TestableDisplay d;
    d.display.drawBox(0, 0, 128, 64);
    d.display.sendBuffer();
    d.display.drawBox(0, 0, 128, 64);
    d.display.clearDisplay();
    REQUIRE(d.isBufferClear());
}

// ---- Cursor ----

TEST_CASE("setCursor and getCursor round-trip", "[cursor]") {
    TestableDisplay d;
    d.display.setCursor(42, 17);
    REQUIRE(d.display.getCursorX() == 42);
    REQUIRE(d.display.getCursorY() == 17);
}

// ---- markDirty callback ----

TEST_CASE("sendBuffer calls markDirty on framebuffer owner", "[dirty]") {
    TestableDisplay d;
    rack::FramebufferWidget fb;
    d.display.setFramebufferOwner(&fb);
    fb.dirty = false;
    d.display.sendBuffer();
    REQUIRE(fb.dirty);
}

TEST_CASE("setContrast calls markDirty", "[dirty]") {
    TestableDisplay d;
    rack::FramebufferWidget fb;
    d.display.setFramebufferOwner(&fb);
    fb.dirty = false;
    d.display.setContrast(128);
    REQUIRE(fb.dirty);
}
