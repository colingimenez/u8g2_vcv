//
// Created by Colin Gimenez on 9/7/24.
//

#ifndef U8G2_VCV_U8G2WIDGET_H
#define U8G2_VCV_U8G2WIDGET_H

#include <atomic>
#include <algorithm>
#include <rack.hpp>
#include <U8g2lib.h>
#include <stb_image_write.h>

#define DISPLAY_COLOR_BLUE 1
#define DISPLAY_COLOR_WHITE 2

#ifndef DISPLAY_COLOR
#define DISPLAY_COLOR DISPLAY_COLOR_WHITE
#endif

#if DISPLAY_COLOR == DISPLAY_COLOR_BLUE
#define DISPLAY_COLOR_R 0x00
#define DISPLAY_COLOR_G 0xff
#define DISPLAY_COLOR_B 0xff
#elif DISPLAY_COLOR == DISPLAY_COLOR_WHITE
#define DISPLAY_COLOR_R 0xbf
#define DISPLAY_COLOR_G 0xff
#define DISPLAY_COLOR_B 0xff
#else
#error Display color not valid
#endif
#define DISPLAY_COLOR_SET DISPLAY_COLOR_R, DISPLAY_COLOR_G, DISPLAY_COLOR_B

#define DISPLAY_WIDTH_MM 31.685
#define DISPLAY_HEIGHT_MM 16.965
#define DISPLAY_ACTIVE_AREA_WIDTH_MM 30.685
#define DISPLAY_ACTIVE_AREA_HEIGHT_MM 15.965
#define DISPLAY_WIDTH_PX 128
#define DISPLAY_HEIGHT_PX 64
#define DISPLAY_DEFAULT_CORNER_RADIUS 5.0f
#define DISPLAY_GLOW_MAX_RADIUS 35
#define DISPLAY_GLOW_DEFAULT_RADIUS 20
#define DISPLAY_GLOW_DEFAULT_STRENGTH 1.f
#define DISPLAY_GLOW_MAX_KERNEL (2 * DISPLAY_GLOW_MAX_RADIUS + 1)
#define DISPLAY_GLOW_TEX_W (DISPLAY_WIDTH_PX + 2 * DISPLAY_GLOW_MAX_RADIUS)
#define DISPLAY_GLOW_TEX_H (DISPLAY_HEIGHT_PX + 2 * DISPLAY_GLOW_MAX_RADIUS)
#define DEBUG_SCALE 1
#define PG_MAX_POINTS 6

enum FontPosMode : uint8_t {
    FONT_POS_BASELINE = 0,
    FONT_POS_TOP      = 1,
    FONT_POS_CENTER   = 2,
    FONT_POS_BOTTOM   = 3,
};

enum FontRefHeightMode : uint8_t {
    FONT_REF_HEIGHT_TEXT     = 0,
    FONT_REF_HEIGHT_ALL      = 1,
    FONT_REF_HEIGHT_EXTENDED = 2,
};

class U8G2Display : public rack::Widget, public U8G2 {
    rack::FramebufferWidget *_framebuffer_owner{nullptr};
    uint8_t _bufferA[DISPLAY_WIDTH_PX * DISPLAY_HEIGHT_PX / 8]{};
    uint8_t _bufferB[DISPLAY_WIDTH_PX * DISPLAY_HEIGHT_PX / 8]{};
    std::atomic<uint8_t *> _buffer{_bufferA};
    uint8_t *_temp_buffer = _bufferB;

    static void setBit(uint8_t *buf, const int idx, const bool val) {
        if (val) buf[idx / 8] |= 1 << (idx % 8);
        else buf[idx / 8] &= ~(1 << (idx % 8));
    }
    static bool getBit(const uint8_t *buf, const int idx) {
        return buf[idx / 8] >> (idx % 8) & 1;
    }
    void applyMask(uint8_t *byte_ptr, const uint8_t mask) const {
        if (_color_index == 1) *byte_ptr |= mask;
        else if (_color_index == 0) *byte_ptr &= ~mask;
        else *byte_ptr ^= mask;
    }
    void setHRunPhysical(int px, int py, int len) const;
    void setVRunPhysical(int px, int py, int len) const;
    const uint8_t *_u8g2_font{};
    bool _power_save{};
    uint8_t _i2c_address{};
    uint32_t _bus_clock{};
    void *_user_ptr{nullptr};
    uint8_t _rotation{U8G2_R0};
    uint8_t _contrast{255};
    uint8_t _color_index{};
    uint8_t _font_mode{};
    uint8_t _font_direction{};
    FontPosMode _font_pos_mode{FONT_POS_BASELINE};
    uint8_t _bitmap_mode{};
    uint8_t _draw_scale{1};
    FontRefHeightMode _font_ref_height_mode{FONT_REF_HEIGHT_TEXT};
    int _clip_x0{0};
    int _clip_y0{0};
    int _clip_x1{DISPLAY_WIDTH_PX};
    int _clip_y1{DISPLAY_HEIGHT_PX};
    bool _displayAreaSet{false};
    bool _pageActive{false};
    bool _autoPageClear{true};
    bool _utf8_enabled{};
    uint8_t _utf8_state{};
    uint16_t _utf8_encoding{};
    uint16_t _cursor_x{}, _cursor_y{};

    struct PgPoint { int16_t x; int16_t y; };
    PgPoint _pg_list[PG_MAX_POINTS]{};
    uint8_t _pg_cnt{0};

    struct FontInfo {
        uint8_t glyph_cnt{}, bbx_mode{};
        uint8_t bits_per_0{}, bits_per_1{};
        uint8_t bits_per_char_width{}, bits_per_char_height{};
        uint8_t bits_per_char_x{}, bits_per_char_y{};
        uint8_t bits_per_delta_x{};
        int8_t max_char_width{}, max_char_height{};
        int8_t x_offset{}, y_offset{};
        int8_t ascent_A{}, descent_g{};
        int8_t ascent_para{}, descent_para{};
        uint16_t start_pos_upper_A{}, start_pos_lower_a{};
        uint16_t start_pos_unicode{};
    } _font_info{};

    struct FontDecode {
        const uint8_t *decode_ptr{};
        uint8_t decode_bit_pos{};
        uint8_t glyph_width{}, glyph_height{};
        uint8_t x{}, y{};
    };

    void parseFontHeader();
    const uint8_t* findGlyphData(uint16_t encoding) const;
    static uint8_t decodeGetUnsignedBits(FontDecode &fd, uint8_t cnt);
    static int8_t decodeGetSignedBits(FontDecode &fd, uint8_t cnt);
    int8_t decodeAndDrawGlyph(const uint8_t *glyph_data, int target_x, int target_y);
    void decodeLine(FontDecode &fd, uint8_t len, bool is_foreground, const int &target_x, const int &target_y);
    uint16_t utf8Next(uint8_t b);
    int getGlyphAdvance(uint16_t encoding) const;
    int fontCalcVRef() const;

    int logicalWidth() const {
        return (_rotation == U8G2_R1 || _rotation == U8G2_R3)
            ? DISPLAY_HEIGHT_PX : DISPLAY_WIDTH_PX;
    }
    int logicalHeight() const {
        return (_rotation == U8G2_R1 || _rotation == U8G2_R3)
            ? DISPLAY_WIDTH_PX : DISPLAY_HEIGHT_PX;
    }
    void toPhysical(const int lx, const int ly, int &px, int &py) const {
        switch (_rotation) {
            case U8G2_R1:
                px = DISPLAY_WIDTH_PX - 1 - ly;
                py = lx;
                break;
            case U8G2_R2:
                px = DISPLAY_WIDTH_PX - 1 - lx;
                py = DISPLAY_HEIGHT_PX - 1 - ly;
                break;
            case U8G2_R3:
                px = ly;
                py = DISPLAY_HEIGHT_PX - 1 - lx;
                break;
            case U8G2_MIRROR:
                px = DISPLAY_WIDTH_PX - 1 - lx;
                py = ly;
                break;
            case U8G2_MIRROR_VERTICAL:
                px = lx;
                py = DISPLAY_HEIGHT_PX - 1 - ly;
                break;
            default:
                px = lx;
                py = ly;
                break;
        }
    }
    bool isClipped(const int x, const int y) const {
        return x < _clip_x0 || x >= _clip_x1 || y < _clip_y0 || y >= _clip_y1;
    }

    void markDirty() const {
        if (_framebuffer_owner) _framebuffer_owner->setDirty();
    }

    rack::Rect _bbox;
    float _pixel_width{}, _pixel_height{};

    // Display appearance parameters
    bool _render_flip{false};
    float _corner_radius{DISPLAY_DEFAULT_CORNER_RADIUS};

    // Glow parameters
    int _glow_radius{DISPLAY_GLOW_DEFAULT_RADIUS};
    float _glow_strength{DISPLAY_GLOW_DEFAULT_STRENGTH};

    // Texture-based rendering state (mutable: render cache, not logical state)
    mutable int _texId{-1};
    mutable int _glowTexId{-1};
    mutable int _kernel_radius{-1};
    mutable float _kernel[DISPLAY_GLOW_MAX_KERNEL]{};
    mutable uint8_t _rgba[DISPLAY_WIDTH_PX * DISPLAY_HEIGHT_PX * 4]{};
    mutable uint8_t _glowRgba[DISPLAY_GLOW_TEX_W * DISPLAY_GLOW_TEX_H * 4]{};

public:
    U8G2Display() = default;

    void draw(const DrawArgs &args) final;

    void drawActiveArea(const DrawArgs &args) const;

    void drawLayer(const DrawArgs &args, int layer) final;

    // Display appearance (VCV-specific, not part of u8g2 API)

    void setCornerRadius(float radius);

    float getCornerRadius() const;

    void setGlowRadius(int radius);

    int getGlowRadius() const;

    void setGlowStrength(float strength);

    float getGlowStrength() const;

    void setRenderFlip(bool flip);

    bool getRenderFlip() const;

    void setDisplayArea(float display_w_mm, float display_h_mm,
                        float active_x_mm, float active_y_mm,
                        float active_w_mm, float active_h_mm);

    // U8g2-like interface methods

    void begin() final;

    void initDisplay() final;

    void initInterface() final;

    void setFlipMode(uint8_t mode) final;

    void setPowerSave(uint8_t mode) final;

    void setI2CAddress(uint8_t addr) final;

    void setBusClock(uint32_t clock_speed) final;

    void setContrast(uint8_t value) final;

    void setDisplayRotation(uint8_t rotation) final;

    void setFont(const uint8_t *font) final;

    void enableUTF8Print() final;

    void disableUTF8Print() final;

    void clearBuffer() final;

    void clearDisplay() final;

    void setAutoPageClear(uint8_t mode) final;

    void setCursor(uint16_t x, uint16_t y) final;

    void setColorIndex(uint8_t color_index) final;

    void setDrawColor(uint8_t color) final;

    size_t write(uint8_t c) final;

    void drawPixel(int x, int y) final;

    void drawXBMP(int x, int y, int w, int h, const uint8_t *bitmap) final;

    void drawXBM(int x, int y, int w, int h, const uint8_t *bitmap) final;

    void drawBitmap(int x, int y, int cnt, int h, const uint8_t *bitmap) final;

    void setBitmapMode(uint8_t mode) final;

    void drawLine(int x1, int y1, int x2, int y2) final;

    void drawHLine(int x, int y, int len) final;

    void drawVLine(int x, int y, int len) final;

    void drawFrame(int x, int y, int w, int h) final;

    void drawBox(int x, int y, int w, int h) final;

    void drawRFrame(int x, int y, int w, int h, int r) final;

    void drawRBox(int x, int y, int w, int h, int r) final;

    void drawCircle(int x, int y, int r, uint8_t opt) final;

    void drawDisc(int x, int y, int r, uint8_t opt) final;

    void drawEllipse(int x, int y, int rx, int ry, uint8_t opt) final;

    void drawFilledEllipse(int x, int y, int rx, int ry, uint8_t opt) final;

    void drawTriangle(int x0, int y0, int x1, int y1, int x2, int y2) final;

    int drawStr(int x, int y, const char *str) final;

    int drawStrX2(int x, int y, const char *str) final;

    int drawUTF8(int x, int y, const char *str) final;

    int drawUTF8X2(int x, int y, const char *str) final;

    int drawGlyph(int x, int y, uint16_t encoding) final;

    int drawGlyphX2(int x, int y, uint16_t encoding) final;

    void drawButtonUTF8(int x, int y, uint8_t flags, int w, int padding_h, int padding_v, const char *text) final;

    void drawButtonFrame(int x, int y, uint8_t flags, int text_width, int padding_h, int padding_v) final;

    void drawHVLine(int x, int y, int len, uint8_t dir) final;

    void drawHorizontalBitmap(int x, int y, int len, const uint8_t *b) final;

    int drawExtUTF8(int x, int y, uint8_t to_left, const uint16_t *kerning_table, const char *str) final;

    void drawUTF8Line(int x, int y, int w, const char *s, uint8_t border_size, uint8_t is_invert) final;

    int drawUTF8Lines(int x, int y, int w, int line_height, const char *s) final;

    void clearPolygonXY() final;

    void addPolygonXY(int16_t x, int16_t y) final;

    void drawPolygon() final;

    int getStrWidth(const char *str) final;

    int getUTF8Width(const char *str) final;

    int getAscent() final;

    int getDescent() final;

    int getMaxCharWidth() final;

    int getMaxCharHeight() final;

    int getGlyphWidth(uint16_t encoding) final;

    int getXOffsetGlyph(uint16_t encoding) final;

    int getXOffsetUTF8(const char *str) final;

    bool isGlyph(uint16_t encoding) final;

    bool isAllValidUTF8(const char *str) final;

    int getStrX(const char *str) final;

    uint8_t getDrawColor() final;

    uint8_t getI2CAddress() final;

    bool isIntersection(int x0, int y0, int x1, int y1) final;

    uint16_t getCursorX() final;

    uint16_t getCursorY() final;

    uint32_t getBusClock() final;

    void setUserPtr(void *p) final;

    void *getUserPtr() final;

    void setFontMode(uint8_t mode) final;

    void setFontDirection(uint8_t dir) final;

    void setFontPosBaseline() final;

    void setFontPosTop() final;

    void setFontPosCenter() final;

    void setFontPosBottom() final;

    void setFontRefHeightAll() final;

    void setFontRefHeightText() final;

    void setFontRefHeightExtendedText() final;

    void setClipWindow(int x0, int y0, int x1, int y1) final;

    void setMaxClipWindow() final;

    void updateDisplay() final;

    void updateDisplayArea(int tx, int ty, int tw, int th) final;

    uint8_t* getBufferPtr() final;

    void setBufferPtr(uint8_t *buf) final;

    int getBufferTileWidth() final;

    int getBufferTileHeight() final;

    int getBufferCurrTileRow() final;

    void setBufferCurrTileRow(int row) final;

    int getBufferSize() final;

    int getDisplayWidth() final;

    int getDisplayHeight() final;

    void firstPage() final;

    bool nextPage() final;

    void sendBuffer() final;

    void setFramebufferOwner(rack::FramebufferWidget *owner);

    /** Save the current display contents as a PNG file.
     *  Writes an RGBA image at DISPLAY_WIDTH_PX x DISPLAY_HEIGHT_PX.
     *  Returns true on success. */
    bool savePNG(const char *path) const;
};

class U8G2DisplayBuffered : public rack::FramebufferWidget {
    U8G2Display *display;

public:
    U8G2DisplayBuffered();

    U8G2Display *getDisplay() const { return display; }

    // Display appearance (VCV-specific, not part of u8g2 API)

    void setCornerRadius(float radius) const;

    float getCornerRadius() const;

    void setGlowRadius(int radius) const;

    int getGlowRadius() const;

    void setGlowStrength(float strength) const;

    float getGlowStrength() const;
};


#endif //U8G2_VCV_U8G2WIDGET_H
