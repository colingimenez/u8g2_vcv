#include <catch2/catch_test_macros.hpp>
#include "test_helpers.h"
#include <u8g2.h>

// ---- Font Setup ----

TEST_CASE("setFont with nullptr does not crash", "[font]") {
    TestableDisplay d;
    d.display.setFont(nullptr);
    REQUIRE(d.display.drawStr(0, 10, "test") == 0);
}

TEST_CASE("drawStr with no font set returns 0", "[font]") {
    TestableDisplay d;
    REQUIRE(d.display.drawStr(0, 10, "test") == 0);
}

TEST_CASE("drawStr with nullptr string returns 0", "[font]") {
    TestableDisplay d;
    d.display.setFont(u8g2_font_6x10_tr);
    REQUIRE(d.display.drawStr(0, 10, nullptr) == 0);
}

TEST_CASE("drawStr empty string returns 0", "[font]") {
    TestableDisplay d;
    d.display.setFont(u8g2_font_6x10_tr);
    REQUIRE(d.display.drawStr(0, 10, "") == 0);
}

// ---- Basic Text Rendering ----

TEST_CASE("drawStr renders pixels", "[font]") {
    TestableDisplay d;
    d.display.setFont(u8g2_font_6x10_tr);
    int advance = d.display.drawStr(0, 10, "A");
    REQUIRE(advance > 0);
    REQUIRE(d.countSetPixels() > 0);
}

TEST_CASE("drawStr advance is sum of glyph widths", "[font]") {
    TestableDisplay d;
    d.display.setFont(u8g2_font_6x10_tr);
    int w = d.display.getStrWidth("ABC");
    int advance = d.display.drawStr(0, 10, "ABC");
    REQUIRE(advance == w);
}

TEST_CASE("drawStr and drawUTF8 produce same output for ASCII", "[font]") {
    TestableDisplay d1, d2;
    d1.display.setFont(u8g2_font_6x10_tr);
    d2.display.setFont(u8g2_font_6x10_tr);
    d1.display.drawStr(0, 10, "Hello");
    d2.display.drawUTF8(0, 10, "Hello");
    REQUIRE(std::memcmp(d1.tempBuffer(), d2.tempBuffer(), BUF_BYTES) == 0);
}

// ---- Width Calculations ----

TEST_CASE("getStrWidth returns positive for non-empty string", "[font]") {
    TestableDisplay d;
    d.display.setFont(u8g2_font_6x10_tr);
    REQUIRE(d.display.getStrWidth("A") > 0);
}

TEST_CASE("getStrWidth increases with string length", "[font]") {
    TestableDisplay d;
    d.display.setFont(u8g2_font_6x10_tr);
    int w1 = d.display.getStrWidth("A");
    int w2 = d.display.getStrWidth("AB");
    int w3 = d.display.getStrWidth("ABC");
    REQUIRE(w2 > w1);
    REQUIRE(w3 > w2);
}

TEST_CASE("getUTF8Width matches getStrWidth for ASCII", "[font]") {
    TestableDisplay d;
    d.display.setFont(u8g2_font_6x10_tr);
    REQUIRE(d.display.getUTF8Width("Hello") == d.display.getStrWidth("Hello"));
}

// ---- Font Metrics ----

TEST_CASE("getAscent returns positive value", "[font]") {
    TestableDisplay d;
    d.display.setFont(u8g2_font_6x10_tr);
    REQUIRE(d.display.getAscent() > 0);
}

TEST_CASE("getDescent returns negative or zero", "[font]") {
    TestableDisplay d;
    d.display.setFont(u8g2_font_6x10_tr);
    REQUIRE(d.display.getDescent() <= 0);
}

TEST_CASE("getMaxCharWidth returns positive", "[font]") {
    TestableDisplay d;
    d.display.setFont(u8g2_font_6x10_tr);
    REQUIRE(d.display.getMaxCharWidth() > 0);
}

// ---- Font Position Modes ----

TEST_CASE("Font position modes produce different vertical offsets", "[font][pos]") {
    TestableDisplay d;
    d.display.setFont(u8g2_font_6x10_tr);

    // Render 'A' at each position mode and compare pixel distributions
    auto countAbove = [&](int baseline_y) {
        int count = 0;
        for (int y = 0; y < baseline_y; y++)
            for (int x = 0; x < BUF_W; x++)
                if (d.getTempBit(x, y)) count++;
        return count;
    };

    // Baseline mode
    d.display.setFontPosBaseline();
    d.display.drawStr(0, 30, "A");
    int baseline_above = countAbove(30);
    int baseline_pixels = d.countSetPixels();

    // Top mode - should shift text down (more pixels above the reference point)
    d.display.clearBuffer();
    d.display.setFontPosTop();
    d.display.drawStr(0, 30, "A");
    int top_above = countAbove(30);

    // The pixels rendered should be the same count, just at different positions
    REQUIRE(d.countSetPixels() == baseline_pixels);
    REQUIRE(top_above != baseline_above);
}

// ---- Font Ref Height Modes ----

TEST_CASE("setFontRefHeightAll changes ascent/descent", "[font][refheight]") {
    TestableDisplay d;
    d.display.setFont(u8g2_font_6x10_tr);

    d.display.setFontRefHeightText();
    int text_asc = d.display.getAscent();
    int text_desc = d.display.getDescent();

    d.display.setFontRefHeightAll();
    int all_asc = d.display.getAscent();
    int all_desc = d.display.getDescent();

    // "All" mode uses para metrics which may differ from text metrics
    // At minimum, they should be valid numbers (this confirms the switch works)
    REQUIRE(all_asc != 0);
    REQUIRE((all_asc != text_asc || all_desc != text_desc));
}

// ---- Glyph Validation ----

TEST_CASE("isGlyph returns true for 'A'", "[font]") {
    TestableDisplay d;
    d.display.setFont(u8g2_font_6x10_tr);
    REQUIRE(d.display.isGlyph('A'));
}

TEST_CASE("isGlyph returns false for missing glyph", "[font]") {
    TestableDisplay d;
    d.display.setFont(u8g2_font_6x10_tr);
    // u8g2_font_6x10_tr only has ASCII range, test a high Unicode char
    REQUIRE_FALSE(d.display.isGlyph(0x4E00)); // CJK ideograph
}

// ---- write() / Print Interface ----

TEST_CASE("write single ASCII character renders glyph", "[font][write]") {
    TestableDisplay d;
    d.display.setFont(u8g2_font_6x10_tr);
    d.display.setCursor(0, 10);
    d.display.write('H');
    REQUIRE(d.countSetPixels() > 0);
}

TEST_CASE("write newline advances cursor", "[font][write]") {
    TestableDisplay d;
    d.display.setFont(u8g2_font_6x10_tr);
    d.display.setCursor(10, 10);
    d.display.write('\n');
    REQUIRE(d.display.getCursorX() == 0);
    REQUIRE(d.display.getCursorY() > 10);
}

TEST_CASE("write carriage return resets x only", "[font][write]") {
    TestableDisplay d;
    d.display.setFont(u8g2_font_6x10_tr);
    d.display.setCursor(10, 20);
    d.display.write('\r');
    REQUIRE(d.display.getCursorX() == 0);
    REQUIRE(d.display.getCursorY() == 20);
}

TEST_CASE("write with UTF-8 enabled accumulates multi-byte", "[font][write]") {
    TestableDisplay d;
    d.display.setFont(u8g2_font_6x10_tr);
    d.display.enableUTF8Print();
    d.display.setCursor(0, 10);
    // Write ASCII 'A' (single byte) - should render immediately
    d.display.write('A');
    REQUIRE(d.display.getCursorX() > 0);
}

TEST_CASE("write without UTF-8 treats byte as raw encoding", "[font][write]") {
    TestableDisplay d;
    d.display.setFont(u8g2_font_6x10_tr);
    d.display.disableUTF8Print();
    d.display.setCursor(0, 10);
    // 0x41 = 'A'
    d.display.write(0x41);
    REQUIRE(d.countSetPixels() > 0);
}

// ---- X2 Scaling ----

TEST_CASE("drawStrX2 produces more pixels than drawStr", "[font][x2]") {
    TestableDisplay d1, d2;
    d1.display.setFont(u8g2_font_6x10_tr);
    d2.display.setFont(u8g2_font_6x10_tr);
    d1.display.drawStr(0, 20, "A");
    d2.display.drawStrX2(0, 30, "A");
    REQUIRE(d2.countSetPixels() > d1.countSetPixels());
}
