#include <SSD1306Board.h>
#include <cmath>

using namespace SSD1306_096;

static float mm(const float v) { return rack::mm2px(v); }
static rack::Vec mmv(const float x, const float y) { return rack::mm2px(rack::Vec(x, y)); }

SSD1306Board::SSD1306Board() {
    box.size = mmv(BOARD_W, BOARD_H);

    _display = rack::createWidget<U8G2DisplayBuffered>(mmv(ACTIVE_X, ACTIVE_Y));
    _display->getDisplay()->setDisplayArea(ACTIVE_W, ACTIVE_H, 0, 0, ACTIVE_W, ACTIVE_H);
    _display->getDisplay()->setCornerRadius(0.0f);
    _display->getDisplay()->setFlipMode(0);
    addChild(_display);
}

void SSD1306Board::setRotation(const int degrees) {
    _rotation = (degrees % 360 + 360) % 360; // normalize to 0/90/180/270
    if (_rotation == 90 || _rotation == 270) {
        box.size = mmv(BOARD_H, BOARD_W);
    } else {
        box.size = mmv(BOARD_W, BOARD_H);
    }
}

static void applyRotationTransform(NVGcontext *vg, const int rotation,
                                    const float w, const float h) {
    switch (rotation) {
        case 90:
            nvgTranslate(vg, h, 0);
            nvgRotate(vg, M_PI / 2.0);
            break;
        case 180:
            nvgTranslate(vg, w, h);
            nvgRotate(vg, M_PI);
            break;
        case 270:
            nvgTranslate(vg, 0, w);
            nvgRotate(vg, 3.0 * M_PI / 2.0);
            break;
        default:
            break;
    }
}

void SSD1306Board::draw(const DrawArgs &args) {
    nvgSave(args.vg);
    applyRotationTransform(args.vg, _rotation, mm(BOARD_W), mm(BOARD_H));
    if (_showBoard) drawBoard(args);
    Widget::draw(args);
    nvgRestore(args.vg);
}

void SSD1306Board::drawLayer(const DrawArgs &args, const int layer) {
    nvgSave(args.vg);
    applyRotationTransform(args.vg, _rotation, mm(BOARD_W), mm(BOARD_H));
    Widget::drawLayer(args, layer);
    nvgRestore(args.vg);
}

void SSD1306Board::drawBoard(const DrawArgs &args) const {
    NVGcontext *vg = args.vg;

    // Mounting hole coordinates
    constexpr float mount_coords[][2] = {
        {MOUNT_TL_X, MOUNT_TL_Y}, {MOUNT_TR_X, MOUNT_TR_Y},
        {MOUNT_BL_X, MOUNT_BL_Y}, {MOUNT_BR_X, MOUNT_BR_Y},
    };
    constexpr float hole_r = MOUNT_R - 0.206f;

    // PCB body (dark blue) — SVG path with FPC notch at bottom
    nvgBeginPath(vg);
    nvgMoveTo(vg, 0, 0);
    nvgLineTo(vg, 0, mm(BOARD_H));
    nvgLineTo(vg, mm(6.7f), mm(BOARD_H));
    nvgLineTo(vg, mm(6.7f), mm(22.112f));
    nvgBezierTo(vg, mm(6.7f), mm(21.502f), mm(7.191f), mm(21.012f), mm(7.8f), mm(21.012f));
    nvgLineTo(vg, mm(20.6f), mm(21.012f));
    nvgBezierTo(vg, mm(21.21f), mm(21.012f), mm(21.7f), mm(21.503f), mm(21.7f), mm(22.112f));
    nvgLineTo(vg, mm(21.7f), mm(BOARD_H));
    nvgLineTo(vg, mm(BOARD_W), mm(BOARD_H));
    nvgLineTo(vg, mm(BOARD_W), 0);
    nvgClosePath(vg);
    nvgFillColor(vg, nvgRGB(0x0f, 0x4d, 0x7c));
    nvgFill(vg);

    // Display bezel (black)
    nvgBeginPath(vg);
    nvgRect(vg, mm(BEZEL_X), mm(BEZEL_Y), mm(BEZEL_W), mm(BEZEL_H));
    nvgFillColor(vg, nvgRGB(0x00, 0x00, 0x00));
    nvgFill(vg);

    // Mounting hole rings (white annulus with grey stroke)
    for (const auto &[mx, my] : mount_coords) {
        nvgBeginPath(vg);
        nvgCircle(vg, mm(mx), mm(my), mm(MOUNT_R));
        nvgPathWinding(vg, NVG_SOLID);
        nvgCircle(vg, mm(mx), mm(my), mm(hole_r));
        nvgPathWinding(vg, NVG_HOLE);
        nvgFillColor(vg, nvgRGB(0xff, 0xff, 0xff));
        nvgFill(vg);
        nvgStrokeColor(vg, nvgRGB(0xc8, 0xce, 0xda));
        nvgStrokeWidth(vg, mm(0.206f));
        nvgStroke(vg);
    }

    // Header pins
    constexpr float pin_xs[] = {PIN_GND_X, PIN_VCC_X, PIN_SCL_X, PIN_SDA_X};
    constexpr float pin_hole_r = PIN_R - 0.304f;

    if (_solderPins) {
        // Soldered pins: solder covers the annulus, square pin in the center
        for (const float px : pin_xs) {
            // Solder (radial gradient covering the full pad area)
            NVGpaint solder = nvgRadialGradient(vg,
                mm(px), mm(PIN_Y), 0, mm(PIN_R),
                nvgRGB(0xe0, 0xe0, 0xe0), nvgRGB(0x50, 0x50, 0x50));
            nvgBeginPath(vg);
            nvgCircle(vg, mm(px), mm(PIN_Y), mm(PIN_R));
            nvgFillPaint(vg, solder);
            nvgFill(vg);

            // Square pin (silver, inscribed in the hole diameter)
            const float pin_half = pin_hole_r * 0.707f; // sqrt(2)/2 to inscribe in circle
            nvgBeginPath(vg);
            nvgRect(vg, mm(px) - mm(pin_half), mm(PIN_Y) - mm(pin_half),
                    mm(pin_half) * 2, mm(pin_half) * 2);
            nvgFillColor(vg, nvgRGB(0xc0, 0xc0, 0xc0));
            nvgFill(vg);
        }
    } else {
        // Empty PTH: white annulus with gold stroke, transparent center
        for (const float px : pin_xs) {
            nvgBeginPath(vg);
            nvgCircle(vg, mm(px), mm(PIN_Y), mm(PIN_R));
            nvgPathWinding(vg, NVG_SOLID);
            nvgCircle(vg, mm(px), mm(PIN_Y), mm(pin_hole_r));
            nvgPathWinding(vg, NVG_HOLE);
            nvgFillColor(vg, nvgRGB(0xff, 0xff, 0xff));
            nvgFill(vg);
            nvgStrokeColor(vg, nvgRGB(0xec, 0xc9, 0x8a));
            nvgStrokeWidth(vg, mm(0.304f));
            nvgStroke(vg);
        }
    }

    // Punch transparent holes through all layers (mounting holes, and pin PTH if not soldered)
    nvgGlobalCompositeOperation(vg, NVG_DESTINATION_OUT);
    nvgFillColor(vg, nvgRGBA(0xff, 0xff, 0xff, 0xff));
    for (const auto &[mx, my] : mount_coords) {
        nvgBeginPath(vg);
        nvgCircle(vg, mm(mx), mm(my), mm(hole_r));
        nvgFill(vg);
    }
    if (!_solderPins) {
        for (const float px : pin_xs) {
            nvgBeginPath(vg);
            nvgCircle(vg, mm(px), mm(PIN_Y), mm(pin_hole_r));
            nvgFill(vg);
        }
    }
    nvgGlobalCompositeOperation(vg, NVG_SOURCE_OVER);

    // Pin labels
    nvgFontSize(vg, mm(1.2f));
    nvgFillColor(vg, nvgRGB(0xff, 0xff, 0xff));
    nvgTextAlign(vg, NVG_ALIGN_CENTER | NVG_ALIGN_TOP);
    for (int i = 0; i < 4; i++) {
        const char *labels[] = {"GND", "VCC", "SCL", "SDA"};
        nvgText(vg, mm(pin_xs[i]), mm(PIN_Y + PIN_R + 0.3f), labels[i], nullptr);
    }

    // Shadow line above FPC area
    nvgBeginPath(vg);
    nvgRect(vg, mm(SHADOW_X), mm(SHADOW_Y), mm(SHADOW_W), mm(SHADOW_H));
    nvgFillColor(vg, nvgRGBA(0x73, 0x73, 0x73, 119)); // opacity ~0.467
    nvgFill(vg);

    // FPC ribbon connector (gold)
    nvgBeginPath(vg);
    nvgRoundedRect(vg, mm(FPC_X), mm(FPC_Y), mm(FPC_W), mm(FPC_H), mm(0.328f));
    nvgFillColor(vg, nvgRGB(0xba, 0x82, 0x39));
    nvgFill(vg);

    // FPC flex cable (black, curves around PCB edge)
    nvgBeginPath(vg);
    nvgMoveTo(vg, mm(6.12f), mm(18.5f));
    nvgBezierTo(vg, mm(6.298f), mm(18.5225f), mm(7.12f), mm(18.868f), mm(7.6f), mm(19.015f));
    nvgBezierTo(vg, mm(7.792f), mm(19.0746f), mm(8.005f), mm(19.0808f), mm(8.181f), mm(19.177f));
    nvgBezierTo(vg, mm(8.298f), mm(19.2409f), mm(8.367f), mm(19.31f), mm(8.481f), mm(19.443f));
    nvgLineTo(vg, mm(8.481f), mm(21.633f));
    nvgLineTo(vg, mm(19.781f), mm(21.633f));
    nvgLineTo(vg, mm(19.781f), mm(19.443f));
    nvgBezierTo(vg, mm(19.894f), mm(19.31f), mm(19.963f), mm(19.241f), mm(20.081f), mm(19.177f));
    nvgBezierTo(vg, mm(20.258f), mm(19.0808f), mm(20.47f), mm(19.075f), mm(20.662f), mm(19.015f));
    nvgBezierTo(vg, mm(21.137f), mm(18.868f), mm(21.962f), mm(18.522f), mm(22.142f), mm(18.5f));
    nvgLineTo(vg, mm(14.062f), mm(18.5f));
    nvgClosePath(vg);
    nvgFillColor(vg, nvgRGB(0x00, 0x00, 0x00));
    nvgFill(vg);
}
