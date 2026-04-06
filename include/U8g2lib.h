//
// Created by Colin Gimenez on 9/18/24.
//

#ifndef ABXY_VCV_U8G2LIB_H
#define ABXY_VCV_U8G2LIB_H

#include "Print.h"
#include "u8g2.h"

#define U8G2_R0 0
#define U8G2_R1 1
#define U8G2_R2 2
#define U8G2_R3 3
#define U8G2_MIRROR 4
#define U8G2_MIRROR_VERTICAL 5
#define U8X8_PIN_NONE 0

#define U8G2_DRAW_UPPER_RIGHT 1
#define U8G2_DRAW_UPPER_LEFT  2
#define U8G2_DRAW_LOWER_LEFT  4
#define U8G2_DRAW_LOWER_RIGHT 8
#define U8G2_DRAW_ALL        15

#define U8G2_BTN_BW0      0x00
#define U8G2_BTN_BW1      0x01
#define U8G2_BTN_BW2      0x02
#define U8G2_BTN_BW3      0x03
#define U8G2_BTN_SHADOW0   0x00
#define U8G2_BTN_SHADOW1   0x08
#define U8G2_BTN_SHADOW2   0x10
#define U8G2_BTN_HCENTER   0x20
#define U8G2_BTN_INV       0x40
#define U8G2_BTN_XFRAME    0x80
#define U8G2_BTN_BW_MASK   0x07
#define U8G2_BTN_SHADOW_MASK 0x18
#define U8G2_BTN_SHADOW_POS  3

class U8G2 : public Print {
public:
    ~U8G2() override = default;
    U8G2() = default;
    U8G2(int a, int b) { }
    size_t write(uint8_t) override { return 0; };
    virtual void begin() {};
    virtual void initDisplay() {};
    virtual void initInterface() {};
    virtual void setFlipMode(uint8_t mode) {};
    virtual void setPowerSave(uint8_t mode) {};
    virtual void setContrast(uint8_t value) {};
    virtual void setDisplayRotation(uint8_t rotation) {};
    virtual void setI2CAddress(uint8_t addr) {};
    virtual void setBusClock(uint32_t clock_speed) {};
    virtual void setFont(const uint8_t *font) {};
    virtual void enableUTF8Print() {};
    virtual void disableUTF8Print() {};
    virtual void clearBuffer() {};
    virtual void clearDisplay() {};
    virtual void setAutoPageClear(uint8_t mode) {};
    virtual void setCursor(uint16_t x, uint16_t y) {};
    virtual void setColorIndex(uint8_t color_index) {};
    virtual void setDrawColor(uint8_t color) {};
    virtual void drawPixel(int x, int y) {};
    virtual void drawXBMP(int x, int y, int w, int h, const uint8_t *bitmap) {};
    virtual void drawXBM(int x, int y, int w, int h, const uint8_t *bitmap) {};
    virtual void drawBitmap(int x, int y, int cnt, int h, const uint8_t *bitmap) {};
    virtual void setBitmapMode(uint8_t mode) {};
    virtual void drawLine(int x1, int y1, int x2, int y2) {};
    virtual void drawHLine(int x, int y, int len) {};
    virtual void drawVLine(int x, int y, int len) {};
    virtual void drawFrame(int x, int y, int w, int h) {};
    virtual void drawBox(int x, int y, int w, int h) {};
    virtual void drawRFrame(int x, int y, int w, int h, int r) {};
    virtual void drawRBox(int x, int y, int w, int h, int r) {};
    virtual void drawCircle(int x, int y, int r, uint8_t opt) {};
    virtual void drawDisc(int x, int y, int r, uint8_t opt) {};
    virtual void drawEllipse(int x, int y, int rx, int ry, uint8_t opt) {};
    virtual void drawFilledEllipse(int x, int y, int rx, int ry, uint8_t opt) {};
    virtual void drawTriangle(int x0, int y0, int x1, int y1, int x2, int y2) {};
    virtual int drawStr(int x, int y, const char *str) { return 0; };
    virtual int drawStrX2(int x, int y, const char *str) { return 0; };
    virtual int drawUTF8(int x, int y, const char *str) { return 0; };
    virtual int drawUTF8X2(int x, int y, const char *str) { return 0; };
    virtual int drawGlyph(int x, int y, uint16_t encoding) { return 0; };
    virtual int drawGlyphX2(int x, int y, uint16_t encoding) { return 0; };
    virtual void drawButtonUTF8(int x, int y, uint8_t flags, int w, int padding_h, int padding_v, const char *text) {};
    virtual void drawButtonFrame(int x, int y, uint8_t flags, int text_width, int padding_h, int padding_v) {};
    virtual void drawHVLine(int x, int y, int len, uint8_t dir) {};
    virtual void drawHorizontalBitmap(int x, int y, int len, const uint8_t *b) {};
    virtual int drawExtUTF8(int x, int y, uint8_t to_left, const uint16_t *kerning_table, const char *str) { return 0; };
    virtual void drawUTF8Line(int x, int y, int w, const char *s, uint8_t border_size, uint8_t is_invert) {};
    virtual int drawUTF8Lines(int x, int y, int w, int line_height, const char *s) { return 0; };
    virtual void clearPolygonXY() {};
    virtual void addPolygonXY(int16_t x, int16_t y) {};
    virtual void drawPolygon() {};
    virtual int getStrWidth(const char *str) { return 0; };
    virtual int getUTF8Width(const char *str) { return 0; };
    virtual int getAscent() { return 0; };
    virtual int getDescent() { return 0; };
    virtual int getMaxCharWidth() { return 0; };
    virtual int getMaxCharHeight() { return 0; };
    virtual int getGlyphWidth(uint16_t encoding) { return 0; };
    virtual int getXOffsetGlyph(uint16_t encoding) { return 0; };
    virtual int getXOffsetUTF8(const char *str) { return 0; };
    virtual bool isGlyph(uint16_t encoding) { return false; };
    virtual bool isAllValidUTF8(const char *str) { return false; };
    virtual int getStrX(const char *str) { return 0; };
    virtual uint8_t getDrawColor() { return 0; };
    virtual uint8_t getI2CAddress() { return 0; };
    virtual bool isIntersection(int x0, int y0, int x1, int y1) { return false; };
    virtual void setFontMode(uint8_t mode) {};
    virtual void setFontDirection(uint8_t dir) {};
    virtual void setFontPosBaseline() {};
    virtual void setFontPosTop() {};
    virtual void setFontPosCenter() {};
    virtual void setFontPosBottom() {};
    virtual void setFontRefHeightAll() {};
    virtual void setFontRefHeightText() {};
    virtual void setFontRefHeightExtendedText() {};
    virtual void setClipWindow(int x0, int y0, int x1, int y1) {};
    virtual void setMaxClipWindow() {};
    virtual void updateDisplay() {};
    virtual void updateDisplayArea(int tx, int ty, int tw, int th) {};
    virtual uint8_t* getBufferPtr() { return nullptr; };
    virtual void setBufferPtr(uint8_t *buf) {};
    virtual int getBufferTileWidth() { return 0; };
    virtual int getBufferTileHeight() { return 0; };
    virtual int getBufferCurrTileRow() { return 0; };
    virtual void setBufferCurrTileRow(int row) {};
    virtual int getBufferSize() { return 0; };
    virtual int getDisplayWidth() { return 0; };
    virtual int getDisplayHeight() { return 0; };
    virtual void firstPage() {};
    virtual bool nextPage() { return false; };
    virtual void sendBuffer() {};

    // Low-level / internal (no-ops in VCV Rack — no hardware to command)
    virtual void sendF(const char *fmt, ...) {};
    virtual void setupBuffer(uint8_t *buf, uint8_t tile_buf_height) {};
    virtual void setupDisplay(uint8_t rotation) {};

    // State queries that need virtual dispatch to access private members
    virtual uint16_t getCursorX() { return 0; };
    virtual uint16_t getCursorY() { return 0; };
    virtual uint32_t getBusClock() { return 0; };
    virtual void setUserPtr(void *p) {};
    virtual void *getUserPtr() { return nullptr; };

    // Convenience aliases (non-virtual, delegate to existing virtuals)
    void home() { setCursor(0, 0); };
    void clear() { home(); clearDisplay(); clearBuffer(); };
    void beginSimple() { initDisplay(); initInterface(); };
    void noDisplay() { setPowerSave(1); };
    void sleepOn() { setPowerSave(1); };
    void display() { setPowerSave(0); };
    void sleepOff() { setPowerSave(0); };
    int getWidth() { return getDisplayWidth(); };
    int getHeight() { return getDisplayHeight(); };
    int getCols() { return getDisplayWidth() / 8; };
    int getRows() { return getDisplayHeight() / 8; };
    uint8_t getColorIndex() { return getDrawColor(); };
    int getFontAscent() { return getAscent(); };
    int getFontDescent() { return getDescent(); };
    static void refreshDisplay() {};
    static void drawTile(uint8_t x, uint8_t y, uint8_t cnt, uint8_t *tile_ptr) {};

    // User interface
    virtual uint8_t userInterfaceMessage(const char *title1, const char *title2, const char *title3, const char *buttons) { return 0; };
    virtual uint8_t userInterfaceSelectionList(const char *title, const uint8_t start_pos, const char *sl) { return start_pos; };
    virtual uint8_t userInterfaceInputValue(const char *title, const char *pre, uint8_t *value, uint8_t lo, uint8_t hi, uint8_t digits, const char *post) { return 0; };
    virtual uint8_t getMenuEvent() { return 0; };

    // Menu pins (hardware button configuration)
    virtual void setMenuSelectPin(uint8_t pin) {};
    virtual void setMenuNextPin(uint8_t pin) {};
    virtual void setMenuPrevPin(uint8_t pin) {};
    virtual void setMenuHomePin(uint8_t pin) {};
    virtual void setMenuUpPin(uint8_t pin) {};
    virtual void setMenuDownPin(uint8_t pin) {};
};

// Display constructor classes
// All are identical — they accept hardware pin arguments (ignored in VCV Rack)
// and inherit the full U8G2 virtual interface. Firmware can instantiate any of
// these, and the code will compile and run against the VCV OLED widget.

// SH1106 128x64
class U8G2_SH1106_128X64_NONAME_F_HW_I2C final : public U8G2 { using U8G2::U8G2; };
class U8G2_SH1106_128X64_NONAME_F_SW_I2C final : public U8G2 { using U8G2::U8G2; };
class U8G2_SH1106_128X64_NONAME_F_2ND_HW_I2C final : public U8G2 { using U8G2::U8G2; };
class U8G2_SH1106_128X64_NONAME_1_HW_I2C final : public U8G2 { using U8G2::U8G2; };
class U8G2_SH1106_128X64_NONAME_2_HW_I2C final : public U8G2 { using U8G2::U8G2; };
class U8G2_SH1106_128X64_WINSTAR_F_HW_I2C final : public U8G2 { using U8G2::U8G2; };
class U8G2_SH1106_128X64_NONAME_F_4W_HW_SPI final : public U8G2 { using U8G2::U8G2; };

// SSD1306 128x64
class U8G2_SSD1306_128X64_NONAME_F_HW_I2C final : public U8G2 { using U8G2::U8G2; };
class U8G2_SSD1306_128X64_NONAME_F_SW_I2C final : public U8G2 { using U8G2::U8G2; };
class U8G2_SSD1306_128X64_NONAME_F_2ND_HW_I2C final : public U8G2 { using U8G2::U8G2; };
class U8G2_SSD1306_128X64_NONAME_1_HW_I2C final : public U8G2 { using U8G2::U8G2; };
class U8G2_SSD1306_128X64_NONAME_2_HW_I2C final : public U8G2 { using U8G2::U8G2; };
class U8G2_SSD1306_128X64_VCOMH0_F_HW_I2C final : public U8G2 { using U8G2::U8G2; };
class U8G2_SSD1306_128X64_ALT0_F_HW_I2C final : public U8G2 { using U8G2::U8G2; };
class U8G2_SSD1306_128X64_NONAME_F_4W_HW_SPI final : public U8G2 { using U8G2::U8G2; };

// SSD1306 128x32
class U8G2_SSD1306_128X32_UNIVISION_F_HW_I2C final : public U8G2 { using U8G2::U8G2; };
class U8G2_SSD1306_128X32_UNIVISION_F_SW_I2C final : public U8G2 { using U8G2::U8G2; };
class U8G2_SSD1306_128X32_WINSTAR_F_HW_I2C final : public U8G2 { using U8G2::U8G2; };
class U8G2_SSD1306_128X32_UNIVISION_1_HW_I2C final : public U8G2 { using U8G2::U8G2; };
class U8G2_SSD1306_128X32_UNIVISION_2_HW_I2C final : public U8G2 { using U8G2::U8G2; };

// SSD1305 128x32 / 128x64
class U8G2_SSD1305_128X32_NONAME_F_HW_I2C final : public U8G2 { using U8G2::U8G2; };
class U8G2_SSD1305_128X32_ADAFRUIT_F_HW_I2C final : public U8G2 { using U8G2::U8G2; };
class U8G2_SSD1305_128X64_ADAFRUIT_F_HW_I2C final : public U8G2 { using U8G2::U8G2; };
class U8G2_SSD1305_128X64_RAYSTAR_F_HW_I2C final : public U8G2 { using U8G2::U8G2; };

// SSD1309 128x64
class U8G2_SSD1309_128X64_NONAME0_F_HW_I2C final : public U8G2 { using U8G2::U8G2; };
class U8G2_SSD1309_128X64_NONAME2_F_HW_I2C final : public U8G2 { using U8G2::U8G2; };

// SSD1312 128x64
class U8G2_SSD1312_128X64_NONAME_F_HW_I2C final : public U8G2 { using U8G2::U8G2; };

// SH1107 (various sizes)
class U8G2_SH1107_64X128_F_HW_I2C final : public U8G2 { using U8G2::U8G2; };
class U8G2_SH1107_128X128_F_HW_I2C final : public U8G2 { using U8G2::U8G2; };
class U8G2_SH1107_128X80_F_HW_I2C final : public U8G2 { using U8G2::U8G2; };
class U8G2_SH1107_SEEED_96X96_F_HW_I2C final : public U8G2 { using U8G2::U8G2; };
class U8G2_SH1107_SEEED_128X128_F_HW_I2C final : public U8G2 { using U8G2::U8G2; };
class U8G2_SH1107_PIMORONI_128X128_F_HW_I2C final : public U8G2 { using U8G2::U8G2; };
class U8G2_SH1107_TK078F288_80X128_F_HW_I2C final : public U8G2 { using U8G2::U8G2; };

// SH1108 256x128
class U8G2_SH1108_128X160_F_HW_I2C final : public U8G2 { using U8G2::U8G2; };
class U8G2_SH1108_160X160_F_HW_I2C final : public U8G2 { using U8G2::U8G2; };

// SSD1327 128x128
class U8G2_SSD1327_MIDAS_128X128_F_HW_I2C final : public U8G2 { using U8G2::U8G2; };
class U8G2_SSD1327_EA_W128128_F_HW_I2C final : public U8G2 { using U8G2::U8G2; };

// ST7920 128x64
class U8G2_ST7920_128X64_F_HW_SPI final : public U8G2 { using U8G2::U8G2; };
class U8G2_ST7920_128X64_F_SW_SPI final : public U8G2 { using U8G2::U8G2; };

// ST7567 128x64
class U8G2_ST7567_ENH_DG128064I_F_HW_I2C final : public U8G2 { using U8G2::U8G2; };

// UC1701 128x64
class U8G2_UC1701_MINI12864_F_4W_HW_SPI final : public U8G2 { using U8G2::U8G2; };

#endif //ABXY_VCV_U8G2LIB_H
