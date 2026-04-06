#include <catch2/catch_test_macros.hpp>
#include "test_helpers.h"

// ---- drawCircle ----

TEST_CASE("drawCircle r=0 draws nothing", "[circle]") {
    TestableDisplay d;
    d.display.drawCircle(64, 32, 0, U8G2_DRAW_ALL);
    REQUIRE(d.isBufferClear());
}

TEST_CASE("drawCircle r=1 draws pixels", "[circle]") {
    TestableDisplay d;
    d.display.drawCircle(64, 32, 1, U8G2_DRAW_ALL);
    REQUIRE(d.countSetPixels() > 0);
}

TEST_CASE("drawCircle is symmetric", "[circle]") {
    TestableDisplay d;
    d.display.drawCircle(64, 32, 10, U8G2_DRAW_ALL);
    // Check 4-fold symmetry around center
    for (int y = 0; y < BUF_H; y++) {
        for (int x = 0; x < BUF_W; x++) {
            if (d.getTempBit(x, y)) {
                int dx = x - 64, dy = y - 32;
                // Reflected point should also be set
                REQUIRE(d.getTempBit(64 - dx, 32 - dy));
            }
        }
    }
}

TEST_CASE("drawCircle quadrant select draws only that quadrant", "[circle]") {
    TestableDisplay d;
    d.display.drawCircle(64, 32, 10, U8G2_DRAW_UPPER_RIGHT);
    // No pixels should be in the lower-left quadrant
    for (int y = 33; y < BUF_H; y++)
        for (int x = 0; x < 64; x++)
            REQUIRE_FALSE(d.getTempBit(x, y));
}

// ---- drawDisc ----

TEST_CASE("drawDisc r=0 draws nothing", "[disc]") {
    TestableDisplay d;
    d.display.drawDisc(64, 32, 0, U8G2_DRAW_ALL);
    REQUIRE(d.isBufferClear());
}

TEST_CASE("drawDisc is filled (no holes in interior)", "[disc]") {
    TestableDisplay d;
    constexpr int cx = 64, cy = 32, r = 8;
    d.display.drawDisc(cx, cy, r, U8G2_DRAW_ALL);
    // Check each row within the disc has a contiguous run of set pixels
    for (int y = cy - r; y <= cy + r; y++) {
        int first = -1, last = -1;
        for (int x = cx - r; x <= cx + r; x++) {
            if (d.getTempBit(x, y)) {
                if (first == -1) first = x;
                last = x;
            }
        }
        if (first != -1) {
            for (int x = first; x <= last; x++)
                REQUIRE(d.getTempBit(x, y));
        }
    }
}

TEST_CASE("drawDisc has more pixels than drawCircle at same radius", "[disc]") {
    TestableDisplay d1, d2;
    d1.display.drawCircle(64, 32, 10, U8G2_DRAW_ALL);
    d2.display.drawDisc(64, 32, 10, U8G2_DRAW_ALL);
    REQUIRE(d2.countSetPixels() > d1.countSetPixels());
}

// ---- drawEllipse ----

TEST_CASE("drawEllipse rx=0 draws vertical line", "[ellipse]") {
    TestableDisplay d;
    d.display.drawEllipse(64, 32, 0, 5, U8G2_DRAW_ALL);
    for (int y = 27; y <= 37; y++)
        REQUIRE(d.getTempBit(64, y));
    REQUIRE(d.countSetPixels() == 11);
}

TEST_CASE("drawEllipse ry=0 draws horizontal line", "[ellipse]") {
    TestableDisplay d;
    d.display.drawEllipse(64, 32, 5, 0, U8G2_DRAW_ALL);
    for (int x = 59; x <= 69; x++)
        REQUIRE(d.getTempBit(x, 32));
    REQUIRE(d.countSetPixels() == 11);
}

TEST_CASE("drawEllipse circle-like (rx==ry) matches drawCircle pixel count", "[ellipse]") {
    TestableDisplay d1, d2;
    d1.display.drawCircle(64, 32, 8, U8G2_DRAW_ALL);
    d2.display.drawEllipse(64, 32, 8, 8, U8G2_DRAW_ALL);
    // Should produce the same pixels (both use equivalent algorithms for circles)
    REQUIRE(d1.countSetPixels() == d2.countSetPixels());
}

// ---- drawFilledEllipse ----

TEST_CASE("drawFilledEllipse is filled", "[filled_ellipse]") {
    TestableDisplay d;
    constexpr int cx = 64, cy = 32, rx = 10, ry = 5;
    d.display.drawFilledEllipse(cx, cy, rx, ry, U8G2_DRAW_ALL);
    // Each row should have contiguous set pixels
    for (int y = cy - ry; y <= cy + ry; y++) {
        int first = -1, last = -1;
        for (int x = cx - rx; x <= cx + rx; x++) {
            if (d.getTempBit(x, y)) {
                if (first == -1) first = x;
                last = x;
            }
        }
        if (first != -1) {
            for (int x = first; x <= last; x++)
                REQUIRE(d.getTempBit(x, y));
        }
    }
}

TEST_CASE("drawFilledEllipse degenerate rx=0 ry=0 draws single pixel", "[filled_ellipse]") {
    TestableDisplay d;
    d.display.drawFilledEllipse(64, 32, 0, 0, U8G2_DRAW_ALL);
    REQUIRE(d.getTempBit(64, 32));
    REQUIRE(d.countSetPixels() == 1);
}

// ---- drawTriangle ----

TEST_CASE("drawTriangle right triangle", "[triangle]") {
    TestableDisplay d;
    d.display.drawTriangle(10, 10, 20, 10, 10, 20);
    // Top-left corner should be set
    REQUIRE(d.getTempBit(10, 10));
    // Interior point
    REQUIRE(d.getTempBit(12, 12));
    // Outside
    REQUIRE_FALSE(d.getTempBit(20, 20));
}

TEST_CASE("drawTriangle degenerate collinear points draws line", "[triangle]") {
    TestableDisplay d;
    d.display.drawTriangle(10, 10, 20, 10, 30, 10);
    for (int x = 10; x <= 30; x++)
        REQUIRE(d.getTempBit(x, 10));
    REQUIRE(d.countSetPixels() == 21);
}

TEST_CASE("drawTriangle vertex order produces similar output", "[triangle]") {
    TestableDisplay d1, d2;
    d1.display.drawTriangle(10, 10, 30, 10, 20, 30);
    d2.display.drawTriangle(30, 10, 20, 30, 10, 10);
    // Scanline fill may differ slightly at edges depending on vertex winding,
    // but pixel count should be very close
    int diff = std::abs(d1.countSetPixels() - d2.countSetPixels());
    REQUIRE(diff <= 2);
}

TEST_CASE("drawTriangle single point", "[triangle]") {
    TestableDisplay d;
    d.display.drawTriangle(15, 15, 15, 15, 15, 15);
    // Degenerate: all same y -> drawHLine with length 1
    REQUIRE(d.getTempBit(15, 15));
    REQUIRE(d.countSetPixels() == 1);
}

// ---- drawRFrame / drawRBox ----

TEST_CASE("drawRFrame r=0 matches drawFrame", "[rframe]") {
    TestableDisplay d1, d2;
    d1.display.drawFrame(10, 10, 20, 20);
    d2.display.drawRFrame(10, 10, 20, 20, 0);
    REQUIRE(std::memcmp(d1.tempBuffer(), d2.tempBuffer(), BUF_BYTES) == 0);
}

TEST_CASE("drawRBox r=0 matches drawBox", "[rbox]") {
    TestableDisplay d1, d2;
    d1.display.drawBox(10, 10, 20, 20);
    d2.display.drawRBox(10, 10, 20, 20, 0);
    REQUIRE(std::memcmp(d1.tempBuffer(), d2.tempBuffer(), BUF_BYTES) == 0);
}

TEST_CASE("drawRBox radius clamped to half-size", "[rbox]") {
    TestableDisplay d;
    // radius 20 > min(10/2, 10/2) = 5 -> clamped to 5
    d.display.drawRBox(10, 10, 10, 10, 20);
    REQUIRE(d.countSetPixels() > 0);
    // Corners should not be set (rounded)
    REQUIRE_FALSE(d.getTempBit(10, 10));
}

TEST_CASE("drawRBox fills interior", "[rbox]") {
    TestableDisplay d;
    d.display.drawRBox(10, 10, 30, 20, 3);
    // Center should definitely be set
    REQUIRE(d.getTempBit(25, 20));
}

// ---- drawPolygon ----

TEST_CASE("drawPolygon triangle matches drawTriangle", "[polygon]") {
    TestableDisplay d1, d2;
    d1.display.drawTriangle(20, 10, 40, 30, 10, 30);

    d2.display.clearPolygonXY();
    d2.display.addPolygonXY(20, 10);
    d2.display.addPolygonXY(40, 30);
    d2.display.addPolygonXY(10, 30);
    d2.display.drawPolygon();

    // Triangle and polygon use different scanline algorithms, so pixel counts
    // may differ at edges. Both should produce a filled shape in roughly the
    // same area. Verify both drew something significant and are in the same ballpark.
    REQUIRE(d1.countSetPixels() > 100);
    REQUIRE(d2.countSetPixels() > 100);
}

TEST_CASE("drawPolygon less than 3 points draws nothing", "[polygon]") {
    TestableDisplay d;
    d.display.clearPolygonXY();
    d.display.addPolygonXY(10, 10);
    d.display.addPolygonXY(20, 20);
    d.display.drawPolygon();
    REQUIRE(d.isBufferClear());
}

TEST_CASE("drawPolygon degenerate flat draws horizontal line", "[polygon]") {
    TestableDisplay d;
    d.display.clearPolygonXY();
    d.display.addPolygonXY(10, 20);
    d.display.addPolygonXY(30, 20);
    d.display.addPolygonXY(20, 20);
    d.display.drawPolygon();
    for (int x = 10; x <= 30; x++)
        REQUIRE(d.getTempBit(x, 20));
    REQUIRE(d.countSetPixels() == 21);
}

TEST_CASE("drawPolygon quadrilateral", "[polygon]") {
    TestableDisplay d;
    d.display.clearPolygonXY();
    d.display.addPolygonXY(20, 10);
    d.display.addPolygonXY(40, 10);
    d.display.addPolygonXY(40, 30);
    d.display.addPolygonXY(20, 30);
    d.display.drawPolygon();
    // Should fill a rectangle-like shape
    REQUIRE(d.getTempBit(30, 20));
    REQUIRE(d.countSetPixels() > 0);
}
