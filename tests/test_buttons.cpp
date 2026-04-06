#include <catch2/catch_test_macros.hpp>
#include "test_helpers.h"
#include <u8g2.h>

// ---- drawButtonUTF8 ----

TEST_CASE("drawButtonUTF8 basic renders pixels", "[button]") {
    TestableDisplay d;
    d.display.setFont(u8g2_font_6x10_tr);
    d.display.drawButtonUTF8(30, 30, U8G2_BTN_BW1, 0, 2, 2, "OK");
    REQUIRE(d.countSetPixels() > 0);
}

TEST_CASE("drawButtonUTF8 INV fills background", "[button]") {
    TestableDisplay d;
    d.display.setFont(u8g2_font_6x10_tr);
    d.display.drawButtonUTF8(30, 30, U8G2_BTN_BW1 | U8G2_BTN_INV, 0, 2, 2, "OK");
    int inv_pixels = d.countSetPixels();

    TestableDisplay d2;
    d2.display.setFont(u8g2_font_6x10_tr);
    d2.display.drawButtonUTF8(30, 30, U8G2_BTN_BW1, 0, 2, 2, "OK");
    int normal_pixels = d2.countSetPixels();

    // Inverted button should have more pixels (background filled)
    REQUIRE(inv_pixels > normal_pixels);
}

TEST_CASE("drawButtonUTF8 increasing border width increases pixels", "[button]") {
    int prev_pixels = 0;
    for (int bw = 0; bw <= 3; bw++) {
        TestableDisplay d;
        d.display.setFont(u8g2_font_6x10_tr);
        d.display.drawButtonUTF8(40, 40, static_cast<uint8_t>(bw), 0, 2, 2, "OK");
        int pixels = d.countSetPixels();
        if (bw > 0) {
            REQUIRE(pixels >= prev_pixels);
        }
        prev_pixels = pixels;
    }
}

TEST_CASE("drawButtonUTF8 shadow adds pixels", "[button]") {
    TestableDisplay d1, d2;
    d1.display.setFont(u8g2_font_6x10_tr);
    d2.display.setFont(u8g2_font_6x10_tr);
    d1.display.drawButtonUTF8(40, 40, U8G2_BTN_BW1, 0, 2, 2, "OK");
    d2.display.drawButtonUTF8(40, 40, U8G2_BTN_BW1 | U8G2_BTN_SHADOW1, 0, 2, 2, "OK");
    REQUIRE(d2.countSetPixels() > d1.countSetPixels());
}

TEST_CASE("drawButtonUTF8 HCENTER centers text", "[button]") {
    TestableDisplay d1, d2;
    d1.display.setFont(u8g2_font_6x10_tr);
    d2.display.setFont(u8g2_font_6x10_tr);
    // With a wide button width, HCENTER should shift text position
    d1.display.drawButtonUTF8(20, 30, U8G2_BTN_BW1, 60, 2, 2, "A");
    d2.display.drawButtonUTF8(20, 30, U8G2_BTN_BW1 | U8G2_BTN_HCENTER, 60, 2, 2, "A");
    // Buffers should differ (text at different x positions)
    REQUIRE(std::memcmp(d1.tempBuffer(), d2.tempBuffer(), BUF_BYTES) != 0);
}

// ---- drawButtonFrame ----

TEST_CASE("drawButtonFrame renders a frame", "[button]") {
    TestableDisplay d;
    d.display.setFont(u8g2_font_6x10_tr);
    int w = d.display.getUTF8Width("OK");
    d.display.drawButtonFrame(30, 30, U8G2_BTN_BW1, w, 2, 2);
    REQUIRE(d.countSetPixels() > 0);
}

TEST_CASE("drawButtonFrame XFRAME draws extended frame", "[button]") {
    TestableDisplay d1, d2;
    d1.display.setFont(u8g2_font_6x10_tr);
    d2.display.setFont(u8g2_font_6x10_tr);
    int w = d1.display.getUTF8Width("OK");
    d1.display.drawButtonFrame(30, 30, U8G2_BTN_BW1, w, 2, 2);
    d2.display.drawButtonFrame(30, 30, U8G2_BTN_BW1 | U8G2_BTN_XFRAME, w, 2, 2);
    // XFRAME should produce more pixels (extended border)
    REQUIRE(d2.countSetPixels() > d1.countSetPixels());
}

TEST_CASE("drawButtonFrame INV uses XOR fill", "[button]") {
    TestableDisplay d;
    d.display.setFont(u8g2_font_6x10_tr);
    int w = d.display.getUTF8Width("OK");
    d.display.drawButtonFrame(30, 30, U8G2_BTN_BW1 | U8G2_BTN_INV, w, 2, 2);
    REQUIRE(d.countSetPixels() > 0);
}
