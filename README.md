# u8g2_vcv

A C++ library that brings [u8g2](https://github.com/olikraus/u8g2)-compatible monochrome OLED display rendering to [VCV Rack](https://vcvrack.com/) plugins. Originally created to make it easy to port Arduino-based Eurorack modules that use OLED displays (SSD1306, SH1106, etc.) to VCV Rack. Existing u8g2 drawing code can be reused with minimal changes, and you get a realistic glowing OLED widget in your virtual module without any hardware.

## Features

- **Full u8g2 drawing API** — pixels, lines, boxes, circles, ellipses, triangles, rounded rectangles, bitmaps, and text
- **Font engine** — decodes u8g2 binary font format with UTF-8 support; ships with two bundled fonts, compatible with the full u8g2 font collection (~1900 fonts)
- **SSD1306 board widget** — a photorealistic 0.96" OLED module complete with blue PCB, mounting holes, FPC ribbon, and I2C header pins
- **Display glow** — gaussian-blur halo effect that responds to VCV Rack's global `haloBrightness` setting
- **Display rotation** — 0/90/180/270 degree rotation plus horizontal and vertical mirror modes
- **Double-buffered rendering** — atomic buffer swap for thread-safe, flicker-free updates
- **Configurable appearance** — blue or white display color, adjustable corner radius, optional solder joints on header pins

## Project Structure

```
u8g2_vcv/
├── include/
│   ├── U8G2Widget.h       # Core display widget (U8G2Display, U8G2DisplayBuffered)
│   ├── SSD1306Board.h     # Physical SSD1306 OLED module widget
│   ├── U8g2lib.h          # Abstract U8G2 base class (virtual API)
│   ├── Print.h            # Arduino-compatible Print shim
│   ├── u8g2.h             # Font data declarations
│   └── u8g2_fonts.h       # Font externs (generated)
├── src/
│   ├── U8G2Widget.cpp     # Display rendering, font decoding, glow effect
│   ├── SSD1306Board.cpp   # PCB drawing (NanoVG)
│   └── u8g2_fonts.cpp     # Bundled font data
├── tests/
│   ├── CMakeLists.txt     # Test build (fetches Catch2 v3.5.2)
│   ├── test_primitives.cpp
│   ├── test_shapes.cpp
│   ├── test_fonts.cpp
│   ├── test_buttons.cpp
│   └── test_state.cpp
└── CMakeLists.txt         # Library build
```

## Key Classes

### `U8G2Display`

Inherits from both `rack::Widget` and `U8G2`. This core class maintains a 128x64 pixel framebuffer and implements every u8g2 drawing primitive by rasterizing into that buffer. On each VCV Rack draw call it renders the buffer as lit pixels over a dark background using NanoVG, with an optional gaussian-blur glow layer.

### `U8G2DisplayBuffered`

A thin wrapper that places a `U8G2Display` inside a `rack::FramebufferWidget` so it only re-renders when the buffer contents change. Use this in your module widget for efficient rendering.

### `SSD1306Board`

A complete 0.96" SSD1306 OLED module widget. Renders the physical PCB (dark blue board, black display bezel, mounting holes with annular rings, FPC ribbon connector, labeled GND/VCC/SCL/SDA header pins) and embeds a `U8G2DisplayBuffered` for the display. Supports 0/90/180/270 degree rotation and optional solder joints.

## Usage

### Adding to Your VCV Rack Plugin

Add this library as a subdirectory in your plugin's CMake build:

```cmake
add_subdirectory(u8g2_vcv)
target_link_libraries(your_plugin PRIVATE u8g2_vcv)
```

The library automatically links against the `RackSDK` target.

### Drawing to the Display

Use the standard u8g2 API on the `U8G2Display` instance:

```cpp
U8G2Display *display = board->getDisplay();

display->clearBuffer();
display->setFont(u8g2_font_6x10_tr);
display->drawStr(0, 10, "Hello VCV!");
display->drawFrame(0, 0, 128, 64);
display->sendBuffer();
```

### Display Color

Set the display color at compile time by defining `DISPLAY_COLOR` before including `U8G2Widget.h`:

```cpp
#define DISPLAY_COLOR DISPLAY_COLOR_BLUE   // cyan-tinted
#define DISPLAY_COLOR DISPLAY_COLOR_WHITE  // white-tinted (default)
```

### Glow Effect

The glow effect is enabled by default and tracks VCV Rack's halo brightness. You can configure the radius (0–35 pixels) and strength programmatically on the `U8G2Display` instance.

## Building

### Requirements

- CMake 3.16+
- C++17 compiler
- VCV Rack SDK

### Tests

Tests use [Catch2](https://github.com/catchorg/Catch2) v3.5.2 (fetched automatically) and mock the VCV Rack SDK so they can run standalone:

```bash
cd tests
cmake -B build .
cmake --build build --config Release
./build/u8g2_vcv_tests
```

## Bundled Fonts

Two fonts are included out of the box:

| Font | Description |
|------|-------------|
| `u8g2_font_6x10_tr` | 6x10 public domain terminal font |
| `u8g2_font_victoriamedium8_8r` | Victoria Medium 8 (default) |

You can use any font from the [u8g2 font collection](https://github.com/olikraus/u8g2/wiki/fntlistall) by adding its data to `u8g2_fonts.cpp`.

## Supported u8g2 Controllers

The `U8g2lib.h` header defines compatible class aliases for common OLED/LCD controllers. All render through the same software framebuffer. The controller name is cosmetic, matching the u8g2 API convention:

SSD1306, SH1106, ST7920, SSD1305, SSD1309, SSD1312, SH1107, SH1108, SSD1327, ST7567, UC1701

## License

BSD 2-Clause. See [LICENSE.md](LICENSE.md) for details.

- **Library code** — Copyright (c) 2025, Colin Gimenez
- **Font data** — derived from [olikraus/u8g2](https://github.com/olikraus/u8g2), Copyright (c) 2016, olikraus@gmail.com
