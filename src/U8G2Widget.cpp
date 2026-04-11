//
// Created by Colin Gimenez on 9/7/24.
//

#include <U8G2Widget.h>


void U8G2Display::draw(const Widget::DrawArgs &args) {
    nvgBeginPath(args.vg);
    nvgRoundedRect(args.vg, box.zeroPos().pos.x, box.zeroPos().pos.y, box.getWidth(), box.getHeight(), _corner_radius);
    nvgFillColor(args.vg, nvgRGBA(0x00, 0x00, 0x00, 0xff));
    nvgFill(args.vg);
    nvgClosePath(args.vg);

    nvgBeginPath(args.vg);
    nvgRect(args.vg, _bbox.pos.x, _bbox.pos.y, _bbox.getWidth(), _bbox.getHeight());
    nvgFillColor(args.vg, nvgRGBA(0x00, 0x74, 0xff, 0x0e));
    nvgFill(args.vg);
    nvgClosePath(args.vg);
}

void U8G2Display::drawActiveArea(const Widget::DrawArgs &args) const {
    if (_power_save) return;

    const uint8_t *buf = _buffer.load(std::memory_order_acquire);

    // Build sharp RGBA texture from 1-bit buffer
    for (int y = 0; y < DISPLAY_HEIGHT_PX; y++) {
        for (int x = 0; x < DISPLAY_WIDTH_PX; x++) {
            const int i = (y * DISPLAY_WIDTH_PX + x) * 4;
            const int srcX = _render_flip ? (DISPLAY_WIDTH_PX - 1 - x) : x;
            if (const int srcY = _render_flip ? (DISPLAY_HEIGHT_PX - 1 - y) : y; getBit(buf, srcY * DISPLAY_WIDTH_PX + srcX)) {
                _rgba[i + 0] = DISPLAY_COLOR_R;
                _rgba[i + 1] = DISPLAY_COLOR_G;
                _rgba[i + 2] = DISPLAY_COLOR_B;
                _rgba[i + 3] = _contrast;
            } else {
                _rgba[i + 0] = 0;
                _rgba[i + 1] = 0;
                _rgba[i + 2] = 0;
                _rgba[i + 3] = 0;
            }
        }
    }

    // Build glow RGBA at padded resolution (extra border for edge bleed),
    // scaled by the global Light Bloom setting (View -> Light Bloom)
    const int R = _glow_radius;
    const float bloom = rack::settings::haloBrightness;
    const bool glowEnabled = bloom > 0.0f && R > 0 && _glow_strength > 0.0f;

    if (glowEnabled) {
        // Separable gaussian blur: O(W*H*R) -- two 1D convolution passes.
        // Static buffers sized for max radius; safe since only called from UI thread.
        constexpr int GW = DISPLAY_GLOW_TEX_W;
        constexpr int GH = DISPLAY_GLOW_TEX_H;
        static float blur_src[GW * GH];
        static float blur_tmp[GW * GH];

        // Recompute 1D gaussian kernel when radius changes
        if (_kernel_radius != R) {
            const int K = 2 * R + 1;
            const float sigma = static_cast<float>(R) / 2.5f;
            const float s2 = 2.0f * sigma * sigma;
            float sum = 0.0f;
            for (int i = 0; i < K; i++) {
                const auto d = static_cast<float>(i - R);
                _kernel[i] = std::exp(-(d * d) / s2);
                sum += _kernel[i];
            }
            for (int i = 0; i < K; i++)
                _kernel[i] /= sum;
            _kernel_radius = R;
        }

        // Seed padded buffer from 1-bit display buffer
        std::memset(blur_src, 0, sizeof(blur_src));
        for (int y = 0; y < DISPLAY_HEIGHT_PX; y++)
            for (int x = 0; x < DISPLAY_WIDTH_PX; x++) {
                const int srcX = _render_flip ? (DISPLAY_WIDTH_PX - 1 - x) : x;
                if (const int srcY = _render_flip ? (DISPLAY_HEIGHT_PX - 1 - y) : y; getBit(buf, srcY * DISPLAY_WIDTH_PX + srcX))
                    blur_src[(y + R) * GW + (x + R)] = 1.0f;
            }

        // Horizontal gaussian pass
        std::memset(blur_tmp, 0, sizeof(blur_tmp));
        for (int y = 0; y < GH; y++) {
            for (int x = 0; x < GW; x++) {
                float val = 0.0f;
                for (int k = -R; k <= R; k++) {
                    if (const int sx = x + k; sx >= 0 && sx < GW)
                        val += blur_src[y * GW + sx] * _kernel[k + R];
                }
                blur_tmp[y * GW + x] = val;
            }
        }

        // Vertical gaussian pass
        for (int x = 0; x < GW; x++) {
            for (int y = 0; y < GH; y++) {
                float val = 0.0f;
                for (int k = -R; k <= R; k++) {
                    if (const int sy = y + k; sy >= 0 && sy < GH)
                        val += blur_tmp[sy * GW + x] * _kernel[k + R];
                }
                blur_src[y * GW + x] = val;
            }
        }

        // Convert to RGBA glow texture
        const float scale = _glow_strength * bloom;
        for (int i = 0; i < GW * GH; i++) {
            const float alpha = std::min(blur_src[i] * scale, 1.0f);
            _glowRgba[i * 4 + 0] = DISPLAY_COLOR_R;
            _glowRgba[i * 4 + 1] = DISPLAY_COLOR_G;
            _glowRgba[i * 4 + 2] = DISPLAY_COLOR_B;
            _glowRgba[i * 4 + 3] = static_cast<uint8_t>(alpha * static_cast<float>(_contrast));
        }
    }

    // Create textures on first use, update on later frames
    if (_texId == -1) {
        _texId = nvgCreateImageRGBA(args.vg,
            DISPLAY_WIDTH_PX, DISPLAY_HEIGHT_PX,
            NVG_IMAGE_NEAREST, _rgba);
        if (glowEnabled)
            _glowTexId = nvgCreateImageRGBA(args.vg,
                DISPLAY_GLOW_TEX_W, DISPLAY_GLOW_TEX_H,
                0, _glowRgba);
    } else {
        nvgUpdateImage(args.vg, _texId, _rgba);
        if (glowEnabled && _glowTexId != -1)
            nvgUpdateImage(args.vg, _glowTexId, _glowRgba);
    }

    // Draw glow layer -- padded texture maps so center aligns with sharp layer
    if (glowEnabled) {
        if (_glowTexId == -1)
            _glowTexId = nvgCreateImageRGBA(args.vg,
                DISPLAY_GLOW_TEX_W, DISPLAY_GLOW_TEX_H,
                0, _glowRgba);
        // Map texture so texel (R, R) aligns with _bbox origin.
        // Texture is DISPLAY_GLOW_TEX_W x DISPLAY_GLOW_TEX_H but content
        // is seeded at offset R, so use full texture dims for the pattern.
        const float tex_w = DISPLAY_GLOW_TEX_W * _pixel_width;
        const float tex_h = DISPLAY_GLOW_TEX_H * _pixel_height;
        const float ox = _bbox.pos.x - static_cast<float>(R) * _pixel_width;
        const float oy = _bbox.pos.y - static_cast<float>(R) * _pixel_height;
        const NVGpaint glowPaint = nvgImagePattern(args.vg,
            ox, oy, tex_w, tex_h,
            0.0f, _glowTexId, 1.0f);
        nvgBeginPath(args.vg);
        nvgRect(args.vg, ox, oy, tex_w, tex_h);
        nvgFillPaint(args.vg, glowPaint);
        nvgFill(args.vg);
    }

    // Draw sharp pixel layer on top
    const NVGpaint sharpPaint = nvgImagePattern(args.vg,
        _bbox.pos.x, _bbox.pos.y,
        _bbox.getWidth(), _bbox.getHeight(),
        0.0f, _texId, 1.0f);
    nvgBeginPath(args.vg);
    nvgRect(args.vg, _bbox.pos.x, _bbox.pos.y,
        _bbox.getWidth(), _bbox.getHeight());
    nvgFillPaint(args.vg, sharpPaint);
    nvgFill(args.vg);
}

void U8G2Display::setCornerRadius(const float radius) {
    _corner_radius = std::max(0.0f, radius);
}

float U8G2Display::getCornerRadius() const {
    return _corner_radius;
}

void U8G2Display::setGlowRadius(const int radius) {
    _glow_radius = std::max(0, std::min(radius, DISPLAY_GLOW_MAX_RADIUS));
}

int U8G2Display::getGlowRadius() const {
    return _glow_radius;
}

void U8G2Display::setGlowStrength(const float strength) {
    _glow_strength = std::max(0.0f, strength);
}

float U8G2Display::getGlowStrength() const {
    return _glow_strength;
}

void U8G2Display::setRenderFlip(const bool flip) {
    _render_flip = flip;
    markDirty();
}

bool U8G2Display::getRenderFlip() const {
    return _render_flip;
}

void U8G2Display::drawLayer(const Widget::DrawArgs &args, const int layer) {
    if (layer == 1) { // Self-illuminating layer
        drawActiveArea(args);
    } else {
        Widget::drawLayer(args, layer);
    }
}

void U8G2Display::begin() {
    if (!_displayAreaSet) {
        constexpr float margin_x = (DISPLAY_WIDTH_MM - DISPLAY_ACTIVE_AREA_WIDTH_MM) / 2.0f;
        constexpr float margin_y = (DISPLAY_HEIGHT_MM - DISPLAY_ACTIVE_AREA_HEIGHT_MM) / 2.0f;
        setDisplayArea(DISPLAY_WIDTH_MM, DISPLAY_HEIGHT_MM,
                       margin_x, margin_y,
                       DISPLAY_ACTIVE_AREA_WIDTH_MM, DISPLAY_ACTIVE_AREA_HEIGHT_MM);
    }
}

void U8G2Display::setDisplayArea(const float display_w_mm, const float display_h_mm,
                                  const float active_x_mm, const float active_y_mm,
                                  const float active_w_mm, const float active_h_mm) {
    box.size = rack::mm2px(rack::Vec(display_w_mm, display_h_mm));
    _bbox.pos = rack::mm2px(rack::Vec(active_x_mm, active_y_mm));
    _bbox.size = rack::mm2px(rack::Vec(active_w_mm, active_h_mm));
    _pixel_width = _bbox.getWidth() / DISPLAY_WIDTH_PX;
    _pixel_height = _bbox.getHeight() / DISPLAY_HEIGHT_PX;
    _displayAreaSet = true;
}

void U8G2Display::initDisplay() {
    clearDisplay();
}

void U8G2Display::initInterface() {
    // No-op: no hardware interface in VCV Rack
}

void U8G2Display::setI2CAddress(const uint8_t addr) {
    _i2c_address = addr;
}

void U8G2Display::setBusClock(const uint32_t clock_speed) {
    _bus_clock = clock_speed;
}

void U8G2Display::setFlipMode(const uint8_t mode) {
    _rotation = mode != 0 ? U8G2_R2 : U8G2_R0;
    setMaxClipWindow();
    markDirty();
}

void U8G2Display::setPowerSave(const uint8_t mode) {
    _power_save = mode != 0;
    markDirty();
}

void U8G2Display::setContrast(const uint8_t value) {
    _contrast = value;
    markDirty();
}

void U8G2Display::setDisplayRotation(const uint8_t rotation) {
    _rotation = rotation;
    setMaxClipWindow();
    markDirty();
}

void U8G2Display::setFont(const uint8_t *font) {
    _u8g2_font = font;
    if (font != nullptr) parseFontHeader();
}

void U8G2Display::enableUTF8Print() {
    _utf8_enabled = true;
}

void U8G2Display::disableUTF8Print() {
    _utf8_enabled = false;
}

void U8G2Display::clearBuffer() {
    std::memset(_temp_buffer, 0, DISPLAY_WIDTH_PX * DISPLAY_HEIGHT_PX / 8);
}

void U8G2Display::clearDisplay() {
    std::memset(_bufferA, 0, DISPLAY_WIDTH_PX * DISPLAY_HEIGHT_PX / 8);
    std::memset(_bufferB, 0, DISPLAY_WIDTH_PX * DISPLAY_HEIGHT_PX / 8);
    markDirty();
}

void U8G2Display::setAutoPageClear(const uint8_t mode) {
    _autoPageClear = mode != 0;
}

void U8G2Display::setCursor(const uint16_t x, const uint16_t y) {
    _cursor_x = x;
    _cursor_y = y;
}

void U8G2Display::setColorIndex(const uint8_t color_index) {
    _color_index = color_index;
}

void U8G2Display::setDrawColor(const uint8_t color) {
    _color_index = color;
}

// --- Font decoder ---

void U8G2Display::parseFontHeader() {
    const uint8_t *f = _u8g2_font;
    _font_info.glyph_cnt = f[0];
    _font_info.bbx_mode = f[1];
    _font_info.bits_per_0 = f[2];
    _font_info.bits_per_1 = f[3];
    _font_info.bits_per_char_width = f[4];
    _font_info.bits_per_char_height = f[5];
    _font_info.bits_per_char_x = f[6];
    _font_info.bits_per_char_y = f[7];
    _font_info.bits_per_delta_x = f[8];
    _font_info.max_char_width = static_cast<int8_t>(f[9]);
    _font_info.max_char_height = static_cast<int8_t>(f[10]);
    _font_info.x_offset = static_cast<int8_t>(f[11]);
    _font_info.y_offset = static_cast<int8_t>(f[12]);
    _font_info.ascent_A = static_cast<int8_t>(f[13]);
    _font_info.descent_g = static_cast<int8_t>(f[14]);
    _font_info.ascent_para = static_cast<int8_t>(f[15]);
    _font_info.descent_para = static_cast<int8_t>(f[16]);
    _font_info.start_pos_upper_A = static_cast<uint16_t>(f[17] << 8 | f[18]);
    _font_info.start_pos_lower_a = static_cast<uint16_t>(f[19] << 8 | f[20]);
    _font_info.start_pos_unicode = static_cast<uint16_t>(f[21] << 8 | f[22]);
}

const uint8_t* U8G2Display::findGlyphData(const uint16_t encoding) const {
    const uint8_t *font = _u8g2_font + 23; // skip header

    if (encoding <= 255) {
        if (encoding >= 'a')
            font += _font_info.start_pos_lower_a;
        else if (encoding >= 'A')
            font += _font_info.start_pos_upper_A;

        while (font[1] != 0) {
            if (font[0] == encoding) return font + 2;
            font += font[1];
        }
    } else {
        font += _font_info.start_pos_unicode;
        const uint8_t *lookup = font;

        // Walk the Unicode index table
        uint16_t max_enc;
        do {
            font += static_cast<uint16_t>(lookup[0] << 8 | lookup[1]);
            max_enc = static_cast<uint16_t>(lookup[2] << 8 | lookup[3]);
            lookup += 4;
        } while (max_enc < encoding);

        for (;;) {
            const auto e = static_cast<uint16_t>(font[0] << 8 | font[1]);
            if (e == 0) break;
            if (e == encoding) return font + 3;
            font += font[2];
        }
    }

    return nullptr;
}

uint8_t U8G2Display::decodeGetUnsignedBits(FontDecode &fd, const uint8_t cnt) {
    uint8_t val = fd.decode_ptr[0];
    val >>= fd.decode_bit_pos;
    const uint8_t bit_pos_plus_cnt = fd.decode_bit_pos + cnt;
    if (bit_pos_plus_cnt >= 8) {
        fd.decode_ptr++;
        val |= fd.decode_ptr[0] << (8 - fd.decode_bit_pos);
    }
    val &= (1U << cnt) - 1;
    fd.decode_bit_pos = bit_pos_plus_cnt >= 8 ? bit_pos_plus_cnt - 8 : bit_pos_plus_cnt;
    return val;
}

int8_t U8G2Display::decodeGetSignedBits(FontDecode &fd, const uint8_t cnt) {
    auto v = static_cast<int8_t>(decodeGetUnsignedBits(fd, cnt));
    v -= static_cast<int8_t>(1 << (cnt - 1));
    return v;
}

void U8G2Display::decodeLine(FontDecode &fd, const uint8_t len, const bool is_foreground, const int &target_x, const int &target_y) {
    uint8_t cnt = len;
    uint8_t lx = fd.x;
    uint8_t ly = fd.y;

    for (;;) {
        uint8_t rem = fd.glyph_width - lx;
        const uint8_t current = cnt < rem ? cnt : rem;

        if (is_foreground || _font_mode == 0) {
            const uint8_t saved_color = _color_index;
            if (!is_foreground) _color_index = (_color_index == 0) ? 1 : 0;

            for (uint8_t i = 0; i < current; i++) {
                const int s = _draw_scale;
                for (int sy_off = 0; sy_off < s; sy_off++) {
                    for (int sx_off = 0; sx_off < s; sx_off++) {
                        int sx, sy;
                        switch (_font_direction) {
                            case 1:  sx = target_x - (ly * s + sy_off); sy = target_y + (lx + i) * s + sx_off; break;
                            case 2:  sx = target_x - ((lx + i) * s + sx_off); sy = target_y - (ly * s + sy_off); break;
                            case 3:  sx = target_x + ly * s + sy_off; sy = target_y - ((lx + i) * s + sx_off); break;
                            default: sx = target_x + (lx + i) * s + sx_off; sy = target_y + ly * s + sy_off; break;
                        }
                        drawPixel(sx, sy);
                    }
                }
            }

            if (!is_foreground) _color_index = saved_color;
        }

        if (cnt < rem) break;
        cnt -= rem;
        lx = 0;
        ly++;
    }
    lx += cnt;

    fd.x = lx;
    fd.y = ly;
}

int8_t U8G2Display::decodeAndDrawGlyph(const uint8_t *glyph_data, int target_x, int target_y) {
    FontDecode fd{};
    fd.decode_ptr = glyph_data;
    fd.decode_bit_pos = 0;

    fd.glyph_width = decodeGetUnsignedBits(fd, _font_info.bits_per_char_width);
    fd.glyph_height = decodeGetUnsignedBits(fd, _font_info.bits_per_char_height);

    const int8_t x_off = decodeGetSignedBits(fd, _font_info.bits_per_char_x);
    const int8_t y_off = decodeGetSignedBits(fd, _font_info.bits_per_char_y);
    const int8_t delta_x = decodeGetSignedBits(fd, _font_info.bits_per_delta_x);

    if (fd.glyph_width > 0) {
        const int s = _draw_scale;
        switch (_font_direction) {
            case 1:  target_x += (fd.glyph_height + y_off) * s; target_y += x_off * s; break;
            case 2:  target_x -= x_off * s; target_y += (fd.glyph_height + y_off) * s; break;
            case 3:  target_x -= (fd.glyph_height - y_off) * s; target_y -= x_off * s; break;
            default: target_x += x_off * s; target_y -= (fd.glyph_height + y_off) * s; break;
        }

        fd.x = 0;
        fd.y = 0;
        const uint8_t h = fd.glyph_height;

        for (;;) {
            const uint8_t a = decodeGetUnsignedBits(fd, _font_info.bits_per_0);
            const uint8_t b = decodeGetUnsignedBits(fd, _font_info.bits_per_1);
            do {
                decodeLine(fd, a, false, target_x, target_y);
                decodeLine(fd, b, true, target_x, target_y);
            } while (decodeGetUnsignedBits(fd, 1) != 0);

            if (fd.y >= h) break;
        }
    }

    return delta_x * _draw_scale;
}

int U8G2Display::getGlyphAdvance(const uint16_t encoding) const {
    const uint8_t *glyph_data = findGlyphData(encoding);
    if (glyph_data == nullptr) return 0;

    FontDecode fd{};
    fd.decode_ptr = glyph_data;
    fd.decode_bit_pos = 0;

    decodeGetUnsignedBits(fd, _font_info.bits_per_char_width);
    decodeGetUnsignedBits(fd, _font_info.bits_per_char_height);
    decodeGetSignedBits(fd, _font_info.bits_per_char_x);
    decodeGetSignedBits(fd, _font_info.bits_per_char_y);
    return decodeGetSignedBits(fd, _font_info.bits_per_delta_x);
}

uint16_t U8G2Display::utf8Next(const uint8_t b) {
    if (b == 0) return 0xffff;
    if (_utf8_state == 0) {
        if (b >= 0xfc) { _utf8_state = 5; _utf8_encoding = b & 1; return 0xfffe; }
        if (b >= 0xf8) { _utf8_state = 4; _utf8_encoding = b & 3; return 0xfffe; }
        if (b >= 0xf0) { _utf8_state = 3; _utf8_encoding = b & 7; return 0xfffe; }
        if (b >= 0xe0) { _utf8_state = 2; _utf8_encoding = b & 15; return 0xfffe; }
        if (b >= 0xc0) { _utf8_state = 1; _utf8_encoding = b & 0x1f; return 0xfffe; }
        return b;
    }
    _utf8_state--;
    _utf8_encoding = _utf8_encoding << 6 | (b & 0x3f);
    if (_utf8_state != 0) return 0xfffe;
    return _utf8_encoding;
}

// --- Text rendering ---

int U8G2Display::fontCalcVRef() const {
    int ref;
    switch (_font_pos_mode) {
        case FONT_POS_TOP:      ref = _font_info.ascent_A; break;
        case FONT_POS_CENTER:   ref = (_font_info.ascent_A + _font_info.descent_g) / 2; break;
        case FONT_POS_BOTTOM:   ref = _font_info.descent_g; break;
        case FONT_POS_BASELINE:
        default:                ref = 0; break;
    }
    return ref * _draw_scale;
}

size_t U8G2Display::write(const uint8_t c) {
    if (c == '\n') {
        _cursor_y += static_cast<uint16_t>(_font_info.ascent_A - _font_info.descent_g + 2);
        _cursor_x = 0;
        return 1;
    }
    if (c == '\r') {
        _cursor_x = 0;
        return 1;
    }
    uint16_t encoding;
    if (_utf8_enabled) {
        encoding = utf8Next(c);
        if (encoding == 0xfffe) return 1;
        if (encoding == 0xffff) return 1;
    } else {
        encoding = c;
    }
    const int dx = drawGlyph(_cursor_x, _cursor_y, encoding);
    _cursor_x += static_cast<uint16_t>(dx);
    return 1;
}

int U8G2Display::drawGlyph(const int x, const int y, const uint16_t encoding) {
    if (_u8g2_font == nullptr) return 0;
    const int y_adj = y + fontCalcVRef();
    const uint8_t *glyph_data = findGlyphData(encoding);
    if (glyph_data == nullptr) return 0;
    return decodeAndDrawGlyph(glyph_data, x, y_adj);
}

int U8G2Display::drawStr(const int x, const int y, const char *str) {
    if (str == nullptr || _u8g2_font == nullptr) return 0;

    const int y_adj = y + fontCalcVRef();
    int cx = x;
    int cy = y_adj;
    int sum = 0;

    for (const char *p = str; *p != '\0'; p++) {
        const auto encoding = static_cast<uint16_t>(static_cast<unsigned char>(*p));
        if (const uint8_t *glyph_data = findGlyphData(encoding); glyph_data != nullptr) {
            const int delta = static_cast<unsigned char>(decodeAndDrawGlyph(glyph_data, cx, cy));
            switch (_font_direction) {
                case 1:  cy += delta; break;
                case 2:  cx -= delta; break;
                case 3:  cy -= delta; break;
                default: cx += delta; break;
            }
            sum += delta;
        }
    }

    return sum;
}

int U8G2Display::drawUTF8(const int x, const int y, const char *str) {
    if (str == nullptr || _u8g2_font == nullptr) return 0;

    const int y_adj = y + fontCalcVRef();
    int cx = x;
    int cy = y_adj;
    int sum = 0;
    _utf8_state = 0;

    for (const char *p = str; ; p++) {
        const uint16_t e = utf8Next(static_cast<uint8_t>(*p));
        if (e == 0xffff) break;
        if (e == 0xfffe) continue;

        if (const uint8_t *glyph_data = findGlyphData(e); glyph_data != nullptr) {
            const int delta = static_cast<unsigned char>(decodeAndDrawGlyph(glyph_data, cx, cy));
            switch (_font_direction) {
                case 1:  cy += delta; break;
                case 2:  cx -= delta; break;
                case 3:  cy -= delta; break;
                default: cx += delta; break;
            }
            sum += delta;
        }
    }

    return sum;
}

int U8G2Display::getStrWidth(const char *str) {
    if (str == nullptr || _u8g2_font == nullptr) return 0;
    int sum = 0;
    for (const char *p = str; *p != '\0'; p++) {
        sum += getGlyphAdvance(static_cast<unsigned char>(*p));
    }
    return sum;
}

int U8G2Display::getUTF8Width(const char *str) {
    if (str == nullptr || _u8g2_font == nullptr) return 0;
    int sum = 0;
    _utf8_state = 0;
    for (const char *p = str; ; p++) {
        const uint16_t e = utf8Next(static_cast<uint8_t>(*p));
        if (e == 0xffff) break;
        if (e == 0xfffe) continue;
        sum += getGlyphAdvance(e);
    }
    return sum;
}

int U8G2Display::getAscent() {
    switch (_font_ref_height_mode) {
        case FONT_REF_HEIGHT_ALL:      return _font_info.ascent_para;
        case FONT_REF_HEIGHT_EXTENDED: return std::max<int8_t>(_font_info.ascent_A, _font_info.ascent_para);
        case FONT_REF_HEIGHT_TEXT:
        default:                       return _font_info.ascent_A;
    }
}

int U8G2Display::getDescent() {
    switch (_font_ref_height_mode) {
        case FONT_REF_HEIGHT_ALL:      return _font_info.descent_para;
        case FONT_REF_HEIGHT_EXTENDED: return std::min<int8_t>(_font_info.descent_g, _font_info.descent_para);
        case FONT_REF_HEIGHT_TEXT:
        default:                       return _font_info.descent_g;
    }
}

int U8G2Display::getMaxCharWidth() {
    return _font_info.max_char_width;
}

int U8G2Display::getMaxCharHeight() {
    return _font_info.max_char_height;
}

int U8G2Display::getGlyphWidth(const uint16_t encoding) {
    return getGlyphAdvance(encoding);
}

int U8G2Display::getXOffsetGlyph(const uint16_t encoding) {
    const uint8_t *glyph_data = findGlyphData(encoding);
    if (glyph_data == nullptr) return 0;

    FontDecode fd{};
    fd.decode_ptr = glyph_data;
    fd.decode_bit_pos = 0;

    decodeGetUnsignedBits(fd, _font_info.bits_per_char_width);
    decodeGetUnsignedBits(fd, _font_info.bits_per_char_height);
    return decodeGetSignedBits(fd, _font_info.bits_per_char_x);
}

int U8G2Display::getXOffsetUTF8(const char *str) {
    if (str == nullptr || _u8g2_font == nullptr) return 0;
    _utf8_state = 0;
    for (const char *p = str; ; p++) {
        const uint16_t e = utf8Next(static_cast<uint8_t>(*p));
        if (e == 0xffff) break;
        if (e == 0xfffe) continue;
        return getXOffsetGlyph(e);
    }
    return 0;
}

bool U8G2Display::isGlyph(const uint16_t encoding) {
    if (_u8g2_font == nullptr) return false;
    return findGlyphData(encoding) != nullptr;
}

bool U8G2Display::isAllValidUTF8(const char *str) {
    if (str == nullptr || _u8g2_font == nullptr) return false;
    _utf8_state = 0;
    for (const char *p = str; ; p++) {
        const uint16_t e = utf8Next(static_cast<uint8_t>(*p));
        if (e == 0xffff) break;
        if (e == 0xfffe) continue;
        if (findGlyphData(e) == nullptr) return false;
    }
    return true;
}

int U8G2Display::getStrX(const char *str) {
    return getXOffsetUTF8(str);
}

uint8_t U8G2Display::getDrawColor() {
    return _color_index;
}

uint8_t U8G2Display::getI2CAddress() {
    return _i2c_address;
}

bool U8G2Display::isIntersection(const int x0, const int y0, const int x1, const int y1) {
    if (x1 <= _clip_x0) return false;
    if (x0 >= _clip_x1) return false;
    if (y1 <= _clip_y0) return false;
    if (y0 >= _clip_y1) return false;
    return true;
}

uint16_t U8G2Display::getCursorX() {
    return _cursor_x;
}

uint16_t U8G2Display::getCursorY() {
    return _cursor_y;
}

uint32_t U8G2Display::getBusClock() {
    return _bus_clock;
}

void U8G2Display::setUserPtr(void *p) {
    _user_ptr = p;
}

void *U8G2Display::getUserPtr() {
    return _user_ptr;
}

int U8G2Display::drawStrX2(const int x, const int y, const char *str) {
    _draw_scale = 2;
    const int result = drawStr(x, y, str);
    _draw_scale = 1;
    return result;
}

int U8G2Display::drawUTF8X2(const int x, const int y, const char *str) {
    _draw_scale = 2;
    const int result = drawUTF8(x, y, str);
    _draw_scale = 1;
    return result;
}

int U8G2Display::drawGlyphX2(const int x, const int y, const uint16_t encoding) {
    _draw_scale = 2;
    const int result = drawGlyph(x, y, encoding);
    _draw_scale = 1;
    return result;
}

void U8G2Display::drawButtonUTF8(const int x, const int y, const uint8_t flags, const int w,
                                  const int padding_h, const int padding_v, const char *text) {
    const int text_width = getUTF8Width(text);
    const int asc = getAscent();
    const int desc = getDescent();
    const int text_h = asc - desc;
    const int border_width = flags & 0x07;
    const int shadow = (flags >> 3) & 0x03;

    const int actual_w = w > text_width ? w : text_width;
    int text_x = x;
    if (flags & U8G2_BTN_HCENTER) {
        text_x = x + (actual_w - text_width) / 2;
    }

    const int bx = x - padding_h - border_width;
    const int by = y - asc - padding_v - border_width;
    const int bw = actual_w + 2 * padding_h + 2 * border_width;
    const int bh = text_h + 2 * padding_v + 2 * border_width;

    for (int i = 0; i < border_width; i++) {
        drawFrame(bx + i, by + i, bw - 2 * i, bh - 2 * i);
    }

    if (shadow > 0) {
        for (int i = 0; i < shadow; i++) {
            drawHLine(bx + 1 + i, by + bh + i, bw);
            drawVLine(bx + bw + i, by + 1 + i, bh);
        }
    }

    if (flags & U8G2_BTN_INV) {
        drawBox(bx + border_width, by + border_width,
                bw - 2 * border_width, bh - 2 * border_width);
        const uint8_t saved = _color_index;
        _color_index = (saved == 0) ? 1 : 0;
        drawUTF8(text_x, y, text);
        _color_index = saved;
    } else if (!(flags & U8G2_BTN_XFRAME)) {
        drawUTF8(text_x, y, text);
    }
}

void U8G2Display::drawButtonFrame(const int x, const int y, const uint8_t flags, const int text_width,
                                   const int padding_h, const int padding_v) {
    const int asc = getAscent();
    const int desc = getDescent();
    const int text_h = asc - desc;
    int border_width = flags & 0x07;
    const int gap_frame = flags & U8G2_BTN_XFRAME ? border_width + 1 : 0x07 + 1;

    if (flags & U8G2_BTN_XFRAME) {
        border_width += 2;
    }

    const uint8_t saved_color = _color_index;

    while (border_width > 0) {
        const int bx = x - padding_h - border_width;
        const int by = y + fontCalcVRef() - asc - padding_v - border_width;
        const int bw = text_width + 2 * padding_h + 2 * border_width;
        const int bh = text_h + 2 * padding_v + 2 * border_width;

        if (border_width == gap_frame) {
            _color_index = (saved_color == 0) ? 1 : 0;
        }
        drawFrame(bx, by, bw, bh);
        _color_index = saved_color;

        if (flags & U8G2_BTN_SHADOW_MASK) {
            if (border_width == (flags & 0x07)) {
                const int shadow_gap = ((flags & U8G2_BTN_SHADOW_MASK) >> 3) - 1;
                for (int i = 0; i < border_width; i++) {
                    drawHLine(bx + border_width + shadow_gap, by + bh + i + shadow_gap, bw);
                    drawVLine(bx + bw + i + shadow_gap, by + border_width + shadow_gap, bh);
                }
            }
        }
        border_width--;
    }

    if (flags & U8G2_BTN_INV) {
        const int bx = x - padding_h;
        const int by = y + fontCalcVRef() - asc - padding_v;
        const int bw = text_width + 2 * padding_h;
        const int bh = text_h + 2 * padding_v;
        const uint8_t prev = _color_index;
        _color_index = 2; // XOR
        drawBox(bx, by, bw, bh);
        _color_index = prev;
    }
}

void U8G2Display::drawHVLine(const int x, const int y, const int len, const uint8_t dir) {
    if (len == 0) return;
    switch (dir) {
        case 0: drawHLine(x, y, len); break;             // right
        case 1: drawVLine(x, y, len); break;             // down
        case 2: drawHLine(x - len + 1, y, len); break;   // left
        case 3: drawVLine(x, y - len + 1, len); break;   // up
        default: break;
    }
}

void U8G2Display::drawHorizontalBitmap(const int x, const int y, const int len, const uint8_t *b) {
    const uint8_t saved_color = _color_index;
    const uint8_t ncolor = (_color_index == 0) ? 1 : 0;
    uint8_t mask = 128;
    for (int i = 0; i < len; i++) {
        if (*b & mask) {
            _color_index = saved_color;
            drawPixel(x + i, y);
        } else if (_bitmap_mode == 0) {
            _color_index = ncolor;
            drawPixel(x + i, y);
        }
        mask >>= 1;
        if (mask == 0) {
            mask = 128;
            b++;
        }
    }
    _color_index = saved_color;
}

int U8G2Display::drawExtUTF8(const int x, const int y, const uint8_t to_left,
                              const uint16_t *kerning_table, const char *str) {
    if (str == nullptr || _u8g2_font == nullptr) return 0;

    const int y_adj = y + fontCalcVRef();
    int cx = x;
    int sum = 0;
    uint16_t e_prev = 0xffff;
    _utf8_state = 0;

    for (const char *p = str; ; p++) {
        const uint16_t e = utf8Next(static_cast<uint8_t>(*p));
        if (e == 0xffff) break;
        if (e == 0xfffe) continue;

        int delta = getGlyphAdvance(e);
        int k = 0;

        // Kerning table lookup: triplets of {char1, char2, adjustment}
        if (kerning_table != nullptr) {
            const uint16_t k1 = to_left ? e : e_prev;
            const uint16_t k2 = to_left ? e_prev : e;
            for (int i = 0; kerning_table[i] != 0xffff; i += 3) {
                if (kerning_table[i] == k1 && kerning_table[i + 1] == k2) {
                    k = kerning_table[i + 2];
                    break;
                }
            }
        }

        delta -= k;

        if (to_left) {
            cx -= delta;
        }

        e_prev = e;

        if (const uint8_t *glyph_data = findGlyphData(e); glyph_data != nullptr) {
            if (!to_left) {
                cx += delta;
            }
            decodeAndDrawGlyph(glyph_data, cx, y_adj);
        }

        sum += delta;
    }

    return sum;
}

void U8G2Display::drawUTF8Line(const int x, const int y, const int w, const char *s,
                                const uint8_t border_size, const uint8_t is_invert) {
    if (s == nullptr) return;

    // Force horizontal direction
    const uint8_t saved_dir = _font_direction;
    _font_direction = 0;

    const int y_adj = y + fontCalcVRef();
    const int str_width = getUTF8Width(s);

    int actual_w = w;
    int d = 0;
    if (str_width < w) {
        d = (w - str_width) / 2;
    } else {
        actual_w = str_width;
    }

    const int asc = getAscent();
    const int desc = getDescent();
    int fx = x;
    int fy = y_adj - asc;
    int fw = actual_w;
    int fh = asc - desc;

    const uint8_t saved_color = _color_index;
    _color_index = 1;

    if (is_invert) {
        drawBox(fx, fy, fw, fh);
    }

    // Draw border frames expanding outwardly
    for (int i = 0; i < border_size; i++) {
        fx--;
        fy--;
        fw += 2;
        fh += 2;
        drawFrame(fx, fy, fw, fh);
    }

    _color_index = is_invert ? 0 : 1;
    drawUTF8(x + d, y, s);
    _color_index = saved_color;
    _font_direction = saved_dir;
}

int U8G2Display::drawUTF8Lines(const int x, int y, const int w, const int line_height, const char *s) {
    if (s == nullptr) return 0;

    int total_height = 0;
    const char *line_start = s;

    for (;;) {
        // Find end of current line
        const char *line_end = line_start;
        while (*line_end != '\0' && *line_end != '\n') {
            line_end++;
        }

        // Copy line to temp buffer for drawUTF8Line (needs null-terminated string)
        const int line_len = static_cast<int>(line_end - line_start);
        char line_buf[256];
        const int copy_len = line_len < 255 ? line_len : 255;
        std::memcpy(line_buf, line_start, copy_len);
        line_buf[copy_len] = '\0';

        drawUTF8Line(x, y, w, line_buf, 0, 0);
        y += line_height;
        total_height += line_height;

        if (*line_end == '\0') break;
        line_start = line_end + 1; // skip '\n'
    }

    return total_height;
}

void U8G2Display::clearPolygonXY() {
    _pg_cnt = 0;
}

void U8G2Display::addPolygonXY(const int16_t x, const int16_t y) {
    if (_pg_cnt < PG_MAX_POINTS) {
        _pg_list[_pg_cnt].x = x;
        _pg_list[_pg_cnt].y = y;
        _pg_cnt++;
    }
}

void U8G2Display::drawPolygon() {
    if (_pg_cnt < 3) return;

    // Find min and max y, and the index of the topmost point
    int16_t min_y = _pg_list[0].y;
    int16_t max_y = _pg_list[0].y;
    uint8_t min_idx = 0;
    for (uint8_t i = 1; i < _pg_cnt; i++) {
        if (_pg_list[i].y < min_y) {
            min_y = _pg_list[i].y;
            min_idx = i;
        }
        if (_pg_list[i].y > max_y) {
            max_y = _pg_list[i].y;
        }
    }

    const int16_t total_scan = max_y - min_y;
    if (total_scan == 0) {
        int16_t min_x = _pg_list[0].x, max_x = _pg_list[0].x;
        for (uint8_t i = 1; i < _pg_cnt; i++) {
            if (_pg_list[i].x < min_x) min_x = _pg_list[i].x;
            if (_pg_list[i].x > max_x) max_x = _pg_list[i].x;
        }
        drawHLine(min_x, min_y, max_x - min_x + 1);
        return;
    }

    // Left-edge walks decreasing indices, right-edge walks increasing indices
    uint8_t left_idx = min_idx;
    uint8_t right_idx = min_idx;

    // Expand past flat minimum on both sides
    auto inc = [this](const uint8_t i) -> uint8_t { return i + 1 >= _pg_cnt ? 0 : i + 1; };
    auto dec = [this](const uint8_t i) -> uint8_t { return i == 0 ? _pg_cnt - 1 : i - 1; };

    while (_pg_list[inc(right_idx)].y == min_y) right_idx = inc(right_idx);
    while (_pg_list[dec(left_idx)].y == min_y) left_idx = dec(left_idx);

    const bool is_min_flat = left_idx != right_idx || _pg_list[left_idx].x != _pg_list[right_idx].x;

    // Edge interpolation state
    struct Edge {
        int16_t x1, y1, x2, y2;
        int16_t current_x, current_y, max_y;
        int16_t x_direction, height;
        int16_t current_x_offset, error_offset, error;

        void init(const int16_t ax1, const int16_t ay1, const int16_t ax2, const int16_t ay2) {
            x1 = ax1; y1 = ay1; x2 = ax2; y2 = ay2;
            height = ay2 - ay1;
            max_y = ay2;
            current_y = ay1;
            current_x = ax1;
            const int16_t dx = ax2 - ax1;
            int16_t width;
            if (dx >= 0) {
                x_direction = 1;
                width = dx;
                error = 0;
            } else {
                x_direction = -1;
                width = -dx;
                error = 1 - height;
            }
            current_x_offset = height != 0 ? dx / height : 0;
            error_offset = height != 0 ? width % height : 0;
        }

        bool next() {
            if (current_y >= max_y) return false;
            current_x += current_x_offset;
            error += error_offset;
            if (error > 0) {
                current_x += x_direction;
                error -= height;
            }
            current_y++;
            return true;
        }
    };

    Edge left_edge{}, right_edge{};

    // Initialize first edges
    auto initLeftEdge = [&] {
        const uint8_t next = dec(left_idx);
        left_edge.init(_pg_list[left_idx].x, _pg_list[left_idx].y,
                       _pg_list[next].x, _pg_list[next].y);
        left_idx = next;
    };

    auto initRightEdge = [&] {
        const uint8_t next = inc(right_idx);
        right_edge.init(_pg_list[right_idx].x, _pg_list[right_idx].y,
                        _pg_list[next].x, _pg_list[next].y);
        right_idx = next;
    };

    initLeftEdge();
    initRightEdge();

    // Skip first scanline if min_y is not flat
    if (!is_min_flat) {
        left_edge.next();
        right_edge.next();
    }

    const int16_t remaining = is_min_flat ? total_scan : total_scan - 1;
    if (remaining <= 0) return;

    for (int16_t i = 0; i < remaining; i++) {
        // Draw horizontal line between left and right edges
        int16_t lx = left_edge.current_x;
        int16_t rx = right_edge.current_x;
        const int16_t sy = left_edge.current_y;

        if (lx > rx) std::swap(lx, rx);
        if (sy >= 0 && sy < logicalHeight() && rx >= 0 && lx < logicalWidth()) {
            if (lx < 0) lx = 0;
            if (rx >= logicalWidth()) rx = logicalWidth() - 1;
            drawHLine(lx, sy, rx - lx);
        }

        // Advance edges, switching to next segment when needed
        while (!left_edge.next()) {
            initLeftEdge();
        }
        while (!right_edge.next()) {
            initRightEdge();
        }
    }
}

void U8G2Display::setFontMode(const uint8_t mode) {
    _font_mode = mode;
}

void U8G2Display::setFontDirection(const uint8_t dir) {
    _font_direction = dir;
}

void U8G2Display::setFontPosBaseline() {
    _font_pos_mode = FONT_POS_BASELINE;
}

void U8G2Display::setFontPosTop() {
    _font_pos_mode = FONT_POS_TOP;
}

void U8G2Display::setFontPosCenter() {
    _font_pos_mode = FONT_POS_CENTER;
}

void U8G2Display::setFontPosBottom() {
    _font_pos_mode = FONT_POS_BOTTOM;
}

void U8G2Display::setFontRefHeightAll() {
    _font_ref_height_mode = FONT_REF_HEIGHT_ALL;
}

void U8G2Display::setFontRefHeightText() {
    _font_ref_height_mode = FONT_REF_HEIGHT_TEXT;
}

void U8G2Display::setFontRefHeightExtendedText() {
    _font_ref_height_mode = FONT_REF_HEIGHT_EXTENDED;
}

void U8G2Display::drawPixel(const int x, const int y) {
    if (!isClipped(x, y)) {
        int px, py;
        toPhysical(x, y, px, py);
        const int idx = py * DISPLAY_WIDTH_PX + px;
        if (_color_index == 2) {
            setBit(_temp_buffer, idx, !getBit(_temp_buffer, idx));
        } else {
            setBit(_temp_buffer, idx, _color_index != 0);
        }
    }
}

void U8G2Display::drawXBMP(const int x, const int y, const int w, const int h, const uint8_t *bitmap) {
    const uint8_t saved_color = _color_index;
    const uint8_t ncolor = (_color_index == 0) ? 1 : 0;
    const int blen = (w + 7) / 8;
    for (int row = 0; row < h; row++) {
        int px = 0;
        for (int byte_col = 0; byte_col < blen && px < w; byte_col++) {
            const uint8_t pixel_byte = bitmap[row * blen + byte_col];
            for (int bit = 0; bit < 8 && px < w; bit++, px++) {
                const bool pixel_set = (pixel_byte >> bit) & 0x01;
                if (pixel_set) {
                    _color_index = saved_color;
                    drawPixel(x + px, y + row);
                } else if (_bitmap_mode == 0) {
                    _color_index = ncolor;
                    drawPixel(x + px, y + row);
                }
            }
        }
    }
    _color_index = saved_color;
}

void U8G2Display::drawXBM(const int x, const int y, const int w, const int h, const uint8_t *bitmap) {
    drawXBMP(x, y, w, h, bitmap);
}

void U8G2Display::drawBitmap(const int x, const int y, const int cnt, const int h, const uint8_t *bitmap) {
    const uint8_t saved_color = _color_index;
    const uint8_t ncolor = (_color_index == 0) ? 1 : 0;
    for (int row = 0; row < h; row++) {
        for (int byte_col = 0; byte_col < cnt; byte_col++) {
            const uint8_t pixel_byte = bitmap[row * cnt + byte_col];
            for (int bit = 0; bit < 8; bit++) {
                const bool pixel_set = (pixel_byte >> (7 - bit)) & 0x01;
                if (pixel_set) {
                    _color_index = saved_color;
                    drawPixel(x + byte_col * 8 + bit, y + row);
                } else if (_bitmap_mode == 0) {
                    _color_index = ncolor;
                    drawPixel(x + byte_col * 8 + bit, y + row);
                }
            }
        }
    }
    _color_index = saved_color;
}

void U8G2Display::setBitmapMode(const uint8_t mode) {
    _bitmap_mode = mode;
}

void U8G2Display::setHRunPhysical(const int px, const int py, const int len) const {
    if (len <= 0) return;
    const int bit_start = py * DISPLAY_WIDTH_PX + px;
    const int bit_end = bit_start + len;

    int byte_idx = bit_start / 8;
    const int end_byte_idx = (bit_end - 1) / 8;
    const int start_bit = bit_start % 8;
    const int end_bit = (bit_end - 1) % 8;

    if (byte_idx == end_byte_idx) {
        const auto mask = static_cast<uint8_t>(((1 << (end_bit - start_bit + 1)) - 1) << start_bit);
        applyMask(_temp_buffer + byte_idx, mask);
        return;
    }

    // Head partial byte
    if (start_bit != 0) {
        applyMask(_temp_buffer + byte_idx, static_cast<uint8_t>(0xFF << start_bit));
        byte_idx++;
    }

    // Full bytes
    if (const int full_bytes = end_byte_idx - byte_idx; full_bytes > 0) {
        if (_color_index == 1)
            std::memset(_temp_buffer + byte_idx, 0xFF, full_bytes);
        else if (_color_index == 0)
            std::memset(_temp_buffer + byte_idx, 0x00, full_bytes);
        else
            for (int i = 0; i < full_bytes; i++)
                _temp_buffer[byte_idx + i] ^= 0xFF;
        byte_idx += full_bytes;
    }

    // Tail partial byte
    applyMask(_temp_buffer + byte_idx, static_cast<uint8_t>((1 << (end_bit + 1)) - 1));
}

void U8G2Display::setVRunPhysical(const int px, const int py, const int len) const {
    if (len <= 0) return;
    const int bit_pos = px % 8;
    const uint8_t set_mask = 1 << bit_pos;
    const uint8_t clr_mask = ~set_mask;
    int byte_idx = (py * DISPLAY_WIDTH_PX + px) / 8;
    constexpr int stride = DISPLAY_WIDTH_PX / 8;

    if (_color_index == 1) {
        for (int i = 0; i < len; i++, byte_idx += stride)
            _temp_buffer[byte_idx] |= set_mask;
    } else if (_color_index == 0) {
        for (int i = 0; i < len; i++, byte_idx += stride)
            _temp_buffer[byte_idx] &= clr_mask;
    } else {
        for (int i = 0; i < len; i++, byte_idx += stride)
            _temp_buffer[byte_idx] ^= set_mask;
    }
}

void U8G2Display::drawHLine(const int x, const int y, const int len) {
    if (len <= 0) return;
    const int x0 = std::max(x, _clip_x0);
    const int x1 = std::min(x + len, _clip_x1);
    if (x0 >= x1 || y < _clip_y0 || y >= _clip_y1) return;
    const int clen = x1 - x0;

    switch (_rotation) {
        case U8G2_R0:
        default:
            setHRunPhysical(x0, y, clen);
            break;
        case U8G2_R2:
            setHRunPhysical(DISPLAY_WIDTH_PX - x1, DISPLAY_HEIGHT_PX - 1 - y, clen);
            break;
        case U8G2_MIRROR:
            setHRunPhysical(DISPLAY_WIDTH_PX - x1, y, clen);
            break;
        case U8G2_MIRROR_VERTICAL:
            setHRunPhysical(x0, DISPLAY_HEIGHT_PX - 1 - y, clen);
            break;
        case U8G2_R1:
            setVRunPhysical(DISPLAY_WIDTH_PX - 1 - y, x0, clen);
            break;
        case U8G2_R3:
            setVRunPhysical(y, DISPLAY_HEIGHT_PX - x1, clen);
            break;
    }
}

void U8G2Display::drawVLine(const int x, const int y, const int len) {
    if (len <= 0) return;
    const int y0 = std::max(y, _clip_y0);
    const int y1 = std::min(y + len, _clip_y1);
    if (y0 >= y1 || x < _clip_x0 || x >= _clip_x1) return;
    const int clen = y1 - y0;

    switch (_rotation) {
        case U8G2_R0:
        default:
            setVRunPhysical(x, y0, clen);
            break;
        case U8G2_R2:
            setVRunPhysical(DISPLAY_WIDTH_PX - 1 - x, DISPLAY_HEIGHT_PX - y1, clen);
            break;
        case U8G2_MIRROR:
            setVRunPhysical(DISPLAY_WIDTH_PX - 1 - x, y0, clen);
            break;
        case U8G2_MIRROR_VERTICAL:
            setVRunPhysical(x, DISPLAY_HEIGHT_PX - y1, clen);
            break;
        case U8G2_R1:
            setHRunPhysical(DISPLAY_WIDTH_PX - y1, x, clen);
            break;
        case U8G2_R3:
            setHRunPhysical(y0, DISPLAY_HEIGHT_PX - 1 - x, clen);
            break;
    }
}

void U8G2Display::drawLine(const int x1, const int y1, const int x2, const int y2) {
    int cx = x1;
    int cy = y1;
    const int dx = std::abs(x2 - x1);
    const int dy = -std::abs(y2 - y1);
    const int sx = x1 < x2 ? 1 : -1;
    const int sy = y1 < y2 ? 1 : -1;
    int err = dx + dy;

    for (;;) {
        drawPixel(cx, cy);
        if (cx == x2 && cy == y2) break;
        const int e2 = 2 * err;
        if (e2 >= dy) { err += dy; cx += sx; }
        if (e2 <= dx) { err += dx; cy += sy; }
    }
}

void U8G2Display::drawFrame(const int x, const int y, const int w, const int h) {
    if (w <= 0 || h <= 0) return;
    drawHLine(x, y, w);
    drawHLine(x, y + h - 1, w);
    drawVLine(x, y + 1, h - 2);
    drawVLine(x + w - 1, y + 1, h - 2);
}

void U8G2Display::drawBox(const int x, const int y, const int w, const int h) {
    if (w <= 0 || h <= 0) return;
    for (int row = 0; row < h; row++) {
        drawHLine(x, y + row, w);
    }
}

void U8G2Display::drawCircle(const int x, const int y, const int r, const uint8_t opt) {
    if (r <= 0) return;
    int cx = r;
    int cy = 0;
    int err = -r;

    while (cx >= cy) {
        if (opt & U8G2_DRAW_UPPER_RIGHT) { drawPixel(x + cx, y - cy); drawPixel(x + cy, y - cx); }
        if (opt & U8G2_DRAW_UPPER_LEFT)  { drawPixel(x - cx, y - cy); drawPixel(x - cy, y - cx); }
        if (opt & U8G2_DRAW_LOWER_RIGHT) { drawPixel(x + cx, y + cy); drawPixel(x + cy, y + cx); }
        if (opt & U8G2_DRAW_LOWER_LEFT)  { drawPixel(x - cx, y + cy); drawPixel(x - cy, y + cx); }

        cy++;
        err += 2 * cy + 1;
        if (err > 0) {
            cx--;
            err -= 2 * cx + 1;
        }
    }
}

void U8G2Display::drawDisc(const int x, const int y, const int r, const uint8_t opt) {
    if (r <= 0) return;
    int cx = r;
    int cy = 0;
    int err = -r;

    while (cx >= cy) {
        if (opt & U8G2_DRAW_UPPER_RIGHT) { drawHLine(x, y - cy, cx + 1); drawHLine(x, y - cx, cy + 1); }
        if (opt & U8G2_DRAW_UPPER_LEFT)  { drawHLine(x - cx, y - cy, cx + 1); drawHLine(x - cy, y - cx, cy + 1); }
        if (opt & U8G2_DRAW_LOWER_RIGHT) { drawHLine(x, y + cy, cx + 1); drawHLine(x, y + cx, cy + 1); }
        if (opt & U8G2_DRAW_LOWER_LEFT)  { drawHLine(x - cx, y + cy, cx + 1); drawHLine(x - cy, y + cx, cy + 1); }

        cy++;
        err += 2 * cy + 1;
        if (err > 0) {
            cx--;
            err -= 2 * cx + 1;
        }
    }
}

void U8G2Display::drawRFrame(const int x, const int y, const int w, const int h, const int r) {
    if (w <= 0 || h <= 0) return;
    const int radius = std::min(r, std::min(w / 2, h / 2));
    if (radius <= 0) { drawFrame(x, y, w, h); return; }

    // Straight edges
    drawHLine(x + radius, y, w - 2 * radius);
    drawHLine(x + radius, y + h - 1, w - 2 * radius);
    drawVLine(x, y + radius, h - 2 * radius);
    drawVLine(x + w - 1, y + radius, h - 2 * radius);

    // Corner arcs
    drawCircle(x + radius, y + radius, radius, U8G2_DRAW_UPPER_LEFT);
    drawCircle(x + w - 1 - radius, y + radius, radius, U8G2_DRAW_UPPER_RIGHT);
    drawCircle(x + radius, y + h - 1 - radius, radius, U8G2_DRAW_LOWER_LEFT);
    drawCircle(x + w - 1 - radius, y + h - 1 - radius, radius, U8G2_DRAW_LOWER_RIGHT);
}

void U8G2Display::drawRBox(const int x, const int y, const int w, const int h, const int r) {
    if (w <= 0 || h <= 0) return;
    const int radius = std::min(r, std::min(w / 2, h / 2));
    if (radius <= 0) { drawBox(x, y, w, h); return; }

    // Filled corner arcs
    drawDisc(x + radius, y + radius, radius, U8G2_DRAW_UPPER_LEFT);
    drawDisc(x + w - 1 - radius, y + radius, radius, U8G2_DRAW_UPPER_RIGHT);
    drawDisc(x + radius, y + h - 1 - radius, radius, U8G2_DRAW_LOWER_LEFT);
    drawDisc(x + w - 1 - radius, y + h - 1 - radius, radius, U8G2_DRAW_LOWER_RIGHT);

    // Middle body
    drawBox(x, y + radius, w, h - 2 * radius);

    // Top and bottom strips between corners
    drawBox(x + radius, y, w - 2 * radius, radius);
    drawBox(x + radius, y + h - radius, w - 2 * radius, radius);
}

void U8G2Display::drawEllipse(const int x, const int y, const int rx, const int ry, const uint8_t opt) {
    if (rx <= 0 && ry <= 0) return;
    if (rx == 0) { drawVLine(x, y - ry, 2 * ry + 1); return; }
    if (ry == 0) { drawHLine(x - rx, y, 2 * rx + 1); return; }

    int ex = 0;
    int ey = ry;
    const long rx2 = static_cast<long>(rx) * rx;
    const long ry2 = static_cast<long>(ry) * ry;
    long d1 = ry2 - rx2 * ry + rx2 / 4;

    // Region 1
    while (ry2 * ex <= rx2 * ey) {
        if (opt & U8G2_DRAW_UPPER_RIGHT) drawPixel(x + ex, y - ey);
        if (opt & U8G2_DRAW_UPPER_LEFT)  drawPixel(x - ex, y - ey);
        if (opt & U8G2_DRAW_LOWER_RIGHT) drawPixel(x + ex, y + ey);
        if (opt & U8G2_DRAW_LOWER_LEFT)  drawPixel(x - ex, y + ey);

        ex++;
        if (d1 < 0) {
            d1 += ry2 * (2 * ex + 1);
        } else {
            ey--;
            d1 += ry2 * (2 * ex + 1) - 2 * rx2 * ey;
        }
    }

    // Region 2
    long d2 = ry2 * static_cast<long>(ex * 2 + 1) * (ex * 2 + 1) / 4
            + rx2 * static_cast<long>(ey - 1) * (ey - 1)
            - rx2 * ry2;

    while (ey >= 0) {
        if (opt & U8G2_DRAW_UPPER_RIGHT) drawPixel(x + ex, y - ey);
        if (opt & U8G2_DRAW_UPPER_LEFT)  drawPixel(x - ex, y - ey);
        if (opt & U8G2_DRAW_LOWER_RIGHT) drawPixel(x + ex, y + ey);
        if (opt & U8G2_DRAW_LOWER_LEFT)  drawPixel(x - ex, y + ey);

        ey--;
        if (d2 > 0) {
            d2 -= 2 * rx2 * ey + rx2;
        } else {
            ex++;
            d2 += 2 * ry2 * ex - 2 * rx2 * ey + rx2;
        }
    }
}

void U8G2Display::drawFilledEllipse(const int x, const int y, const int rx, const int ry, const uint8_t opt) {
    if (rx <= 0 && ry <= 0) { drawPixel(x, y); return; }
    if (rx == 0) { drawVLine(x, y - ry, 2 * ry + 1); return; }
    if (ry == 0) { drawHLine(x - rx, y, 2 * rx + 1); return; }

    int ex = 0;
    int ey = ry;
    const long rx2 = static_cast<long>(rx) * rx;
    const long ry2 = static_cast<long>(ry) * ry;
    long d1 = ry2 - rx2 * ry + rx2 / 4;
    int prev_ey = ey;

    // Region 1
    while (ry2 * ex <= rx2 * ey) {
        if (ey != prev_ey) {
            if (opt & U8G2_DRAW_UPPER_RIGHT) drawHLine(x, y - prev_ey, ex);
            if (opt & U8G2_DRAW_UPPER_LEFT)  drawHLine(x - ex + 1, y - prev_ey, ex);
            if (opt & U8G2_DRAW_LOWER_RIGHT) drawHLine(x, y + prev_ey, ex);
            if (opt & U8G2_DRAW_LOWER_LEFT)  drawHLine(x - ex + 1, y + prev_ey, ex);
            prev_ey = ey;
        }

        ex++;
        if (d1 < 0) {
            d1 += ry2 * (2 * ex + 1);
        } else {
            ey--;
            d1 += ry2 * (2 * ex + 1) - 2 * rx2 * ey;
        }
    }

    // Region 2
    long d2 = ry2 * static_cast<long>(ex * 2 + 1) * (ex * 2 + 1) / 4
            + rx2 * static_cast<long>(ey - 1) * (ey - 1)
            - rx2 * ry2;

    while (ey >= 0) {
        if (opt & U8G2_DRAW_UPPER_RIGHT) drawHLine(x, y - ey, ex + 1);
        if (opt & U8G2_DRAW_UPPER_LEFT)  drawHLine(x - ex, y - ey, ex + 1);
        if (opt & U8G2_DRAW_LOWER_RIGHT) drawHLine(x, y + ey, ex + 1);
        if (opt & U8G2_DRAW_LOWER_LEFT)  drawHLine(x - ex, y + ey, ex + 1);

        ey--;
        if (d2 > 0) {
            d2 -= 2 * rx2 * ey + rx2;
        } else {
            ex++;
            d2 += 2 * ry2 * ex - 2 * rx2 * ey + rx2;
        }
    }
}

void U8G2Display::drawTriangle(const int x0, const int y0, const int x1, const int y1, const int x2, const int y2) {
    // Sort vertices by y-coordinate
    int vx[3] = {x0, x1, x2};
    int vy[3] = {y0, y1, y2};
    if (vy[0] > vy[1]) { std::swap(vx[0], vx[1]); std::swap(vy[0], vy[1]); }
    if (vy[1] > vy[2]) { std::swap(vx[1], vx[2]); std::swap(vy[1], vy[2]); }
    if (vy[0] > vy[1]) { std::swap(vx[0], vx[1]); std::swap(vy[0], vy[1]); }

    if (vy[0] == vy[2]) {
        // Degenerate: horizontal line
        const int min_x = std::min({vx[0], vx[1], vx[2]});
        const int max_x = std::max({vx[0], vx[1], vx[2]});
        drawHLine(min_x, vy[0], max_x - min_x + 1);
        return;
    }

    auto interpolateX = [](const int ya, const int xa, const int yb, const int xb, const int y) -> int {
        if (ya == yb) return xa;
        return xa + (xb - xa) * (y - ya) / (yb - ya);
    };

    // Upper half (vy[0] to vy[1])
    for (int y = vy[0]; y <= vy[1]; y++) {
        int xa = interpolateX(vy[0], vx[0], vy[2], vx[2], y);
        int xb = interpolateX(vy[0], vx[0], vy[1], vx[1], y);
        if (xa > xb) std::swap(xa, xb);
        drawHLine(xa, y, xb - xa + 1);
    }

    // Lower half (vy[1]+1 to vy[2])
    for (int y = vy[1] + 1; y <= vy[2]; y++) {
        int xa = interpolateX(vy[0], vx[0], vy[2], vx[2], y);
        int xb = interpolateX(vy[1], vx[1], vy[2], vx[2], y);
        if (xa > xb) std::swap(xa, xb);
        drawHLine(xa, y, xb - xa + 1);
    }
}

void U8G2Display::setClipWindow(const int x0, const int y0, const int x1, const int y1) {
    _clip_x0 = std::max(0, x0);
    _clip_y0 = std::max(0, y0);
    _clip_x1 = std::min(logicalWidth(), x1);
    _clip_y1 = std::min(logicalHeight(), y1);
}

void U8G2Display::setMaxClipWindow() {
    _clip_x0 = 0;
    _clip_y0 = 0;
    _clip_x1 = logicalWidth();
    _clip_y1 = logicalHeight();
}

void U8G2Display::updateDisplay() {
    sendBuffer();
}

void U8G2Display::updateDisplayArea(const int tx, const int ty, const int tw, const int th) {
    sendBuffer();
}

uint8_t* U8G2Display::getBufferPtr() {
    return _temp_buffer;
}

void U8G2Display::setBufferPtr(uint8_t *buf) {
    _temp_buffer = buf;
}

int U8G2Display::getBufferTileWidth() {
    return logicalWidth() / 8;
}

int U8G2Display::getBufferTileHeight() {
    return logicalHeight() / 8;
}

int U8G2Display::getBufferCurrTileRow() {
    return 0;
}

void U8G2Display::setBufferCurrTileRow(int row) {
    // Full-buffer mode: no paging, so this is a no-op
}

int U8G2Display::getBufferSize() {
    return DISPLAY_WIDTH_PX * DISPLAY_HEIGHT_PX / 8;
}

int U8G2Display::getDisplayWidth() {
    return logicalWidth();
}

int U8G2Display::getDisplayHeight() {
    return logicalHeight();
}

void U8G2Display::firstPage() {
    if (_autoPageClear)
        std::memset(_temp_buffer, 0, DISPLAY_WIDTH_PX * DISPLAY_HEIGHT_PX / 8);
    _pageActive = true;
}

bool U8G2Display::nextPage() {
    if (_pageActive) {
        _pageActive = false;
        sendBuffer();
        return false;
    }
    return false;
}

void U8G2Display::sendBuffer() {
    uint8_t *completed = _temp_buffer;
    _temp_buffer = _buffer.load(std::memory_order_relaxed);
    _buffer.store(completed, std::memory_order_release);
    std::memset(_temp_buffer, 0, DISPLAY_WIDTH_PX * DISPLAY_HEIGHT_PX / 8);
    markDirty();
}

bool U8G2Display::savePNG(const char *path) const {
    const uint8_t *buf = _buffer.load(std::memory_order_acquire);
    uint8_t pixels[DISPLAY_WIDTH_PX * DISPLAY_HEIGHT_PX * 4];

    for (int y = 0; y < DISPLAY_HEIGHT_PX; y++) {
        for (int x = 0; x < DISPLAY_WIDTH_PX; x++) {
            const int i = (y * DISPLAY_WIDTH_PX + x) * 4;
            const int srcX = _render_flip ? DISPLAY_WIDTH_PX - 1 - x : x;
            const int srcY = _render_flip ? DISPLAY_HEIGHT_PX - 1 - y : y;
            if (getBit(buf, srcY * DISPLAY_WIDTH_PX + srcX)) {
                pixels[i + 0] = DISPLAY_COLOR_R;
                pixels[i + 1] = DISPLAY_COLOR_G;
                pixels[i + 2] = DISPLAY_COLOR_B;
                pixels[i + 3] = _contrast;
            } else {
                pixels[i + 0] = 0;
                pixels[i + 1] = 0;
                pixels[i + 2] = 0;
                pixels[i + 3] = 0xff;
            }
        }
    }

    return stbi_write_png(path, DISPLAY_WIDTH_PX, DISPLAY_HEIGHT_PX, 4,
                          pixels, DISPLAY_WIDTH_PX * 4) != 0;
}

void U8G2Display::setFramebufferOwner(rack::FramebufferWidget *owner) {
    _framebuffer_owner = owner;
}

U8G2DisplayBuffered::U8G2DisplayBuffered() {
    display = rack::createWidget<U8G2Display>(rack::math::Vec(0, 0));
    display->setFramebufferOwner(this);
    addChild(display);
}

void U8G2DisplayBuffered::setCornerRadius(const float radius) const {
    display->setCornerRadius(radius);
}

float U8G2DisplayBuffered::getCornerRadius() const {
    return display->getCornerRadius();
}

void U8G2DisplayBuffered::setGlowRadius(const int radius) const {
    display->setGlowRadius(radius);
}

int U8G2DisplayBuffered::getGlowRadius() const {
    return display->getGlowRadius();
}

void U8G2DisplayBuffered::setGlowStrength(const float strength) const {
    display->setGlowStrength(strength);
}

float U8G2DisplayBuffered::getGlowStrength() const {
    return display->getGlowStrength();
}
