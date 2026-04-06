//
// SSD1306 0.96" OLED module board widget for VCV Rack.
// Renders the physical PCB (blue board, mounting holes, header pins,
// FPC ribbon) and contains a U8G2DisplayBuffered for the OLED.
//

#ifndef U8G2_VCV_SSD1306_BOARD_H
#define U8G2_VCV_SSD1306_BOARD_H

#include <U8G2Widget.h>

// Board physical dimensions (mm), from the module SVG
namespace SSD1306_096 {
    constexpr float BOARD_W        = 27.7f;
    constexpr float BOARD_H        = 22.6f;

    // Display bezel (black rectangle on PCB)
    constexpr float BEZEL_X        = 0.401f;
    constexpr float BEZEL_Y        = 4.2f;
    constexpr float BEZEL_W        = 26.9f;
    constexpr float BEZEL_H        = 14.8f;

    // Active pixel area within the bezel
    constexpr float ACTIVE_X       = 1.46f;
    constexpr float ACTIVE_Y       = 5.27f;
    constexpr float ACTIVE_W       = 24.8f;
    constexpr float ACTIVE_H       = 12.4f;

    // Active area offset relative to bezel origin
    constexpr float ACTIVE_OX      = ACTIVE_X - BEZEL_X;   // 1.059
    constexpr float ACTIVE_OY      = ACTIVE_Y - BEZEL_Y;   // 1.07

    // Mounting holes (center coordinates, mm)
    constexpr float MOUNT_R        = 1.24f;
    constexpr float MOUNT_TL_X     = 2.02f;
    constexpr float MOUNT_TL_Y     = 1.87f;
    constexpr float MOUNT_TR_X     = 25.6f;
    constexpr float MOUNT_TR_Y     = 1.87f;
    constexpr float MOUNT_BL_X     = 2.02f;
    constexpr float MOUNT_BL_Y     = 21.0f;
    constexpr float MOUNT_BR_X     = 25.6f;
    constexpr float MOUNT_BR_Y     = 21.0f;

    // Header pins (center coordinates, mm)
    constexpr float PIN_Y          = 1.71f;
    constexpr float PIN_R          = 0.706f;
    constexpr float PIN_GND_X      = 10.1f;
    constexpr float PIN_VCC_X      = 12.6f;
    constexpr float PIN_SCL_X      = 15.1f;
    constexpr float PIN_SDA_X      = 17.7f;

    // FPC ribbon connector
    constexpr float FPC_X          = 8.16f;
    constexpr float FPC_Y          = 19.7f;
    constexpr float FPC_W          = 12.0f;
    constexpr float FPC_H          = 1.9f;

    // Shadow line
    constexpr float SHADOW_X       = 0.39f;
    constexpr float SHADOW_Y       = 18.9f;
    constexpr float SHADOW_W       = 27.0f;
    constexpr float SHADOW_H       = 0.634f;
}

class SSD1306Board : public rack::Widget {
    U8G2DisplayBuffered *_display{nullptr};
    int _rotation{0}; // 0, 90, 180, 270
    bool _solderPins{false};
    bool _showBoard{true};

    void drawBoard(const DrawArgs &args) const;

public:
    SSD1306Board();

    void draw(const DrawArgs &args) override;
    void drawLayer(const DrawArgs &args, int layer) override;

    void setRotation(int degrees);
    int getRotation() const { return _rotation; }

    void setSolderPins(const bool enabled) { _solderPins = enabled; }
    bool getSolderPins() const { return _solderPins; }

    void setShowBoard(const bool visible) { _showBoard = visible; }
    bool getShowBoard() const { return _showBoard; }

    U8G2DisplayBuffered *getDisplayBuffered() const { return _display; }
    U8G2Display *getDisplay() const { return _display->getDisplay(); }
};

#endif // U8G2_VCV_SSD1306_BOARD_H
