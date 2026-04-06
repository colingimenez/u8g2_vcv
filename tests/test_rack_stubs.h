// Minimal rack type stubs for u8g2_vcv unit tests.
// This replaces <rack.hpp> so tests compile without the VCV Rack SDK or OpenGL.

#ifndef U8G2_VCV_TEST_RACK_STUBS_H
#define U8G2_VCV_TEST_RACK_STUBS_H

#include <list>

// ---- nanoVG stubs (only referenced by draw/drawActiveArea, never called in buffer tests) ----

struct NVGcontext;
struct NVGcolor { float r, g, b, a; };
struct NVGpaint { int image; float xform[6]; float extent[2]; float radius; float feather; NVGcolor innerColor; NVGcolor outerColor; };

#define NVG_IMAGE_NEAREST 0

inline NVGcolor nvgRGBA(unsigned char, unsigned char, unsigned char, unsigned char) { return {}; }
inline void nvgBeginPath(NVGcontext*) {}
inline void nvgClosePath(NVGcontext*) {}
inline void nvgRoundedRect(NVGcontext*, float, float, float, float, float) {}
inline void nvgRect(NVGcontext*, float, float, float, float) {}
inline void nvgFillColor(NVGcontext*, NVGcolor) {}
inline void nvgFillPaint(NVGcontext*, NVGpaint) {}
inline void nvgFill(NVGcontext*) {}
inline int nvgCreateImageRGBA(NVGcontext*, int, int, int, const unsigned char*) { return 0; }
inline void nvgUpdateImage(NVGcontext*, int, const unsigned char*) {}
inline NVGpaint nvgImagePattern(NVGcontext*, float, float, float, float, float, int, float) { return {}; }

// ---- rack:: math types ----

namespace rack {
namespace math {

struct Vec {
    float x = 0.f, y = 0.f;
    Vec() = default;
    Vec(const float x, const float y) : x(x), y(y) {}
    Vec operator*(const float s) const { return {x * s, y * s}; }
    Vec operator+(const Vec o) const { return {x + o.x, y + o.y}; }
    Vec operator-(const Vec o) const { return {x - o.x, y - o.y}; }
};

struct Rect {
    Vec pos, size;
    Rect() = default;
    Rect(const Vec pos, const Vec size) : pos(pos), size(size) {}
    float getWidth() const { return size.x; }
    float getHeight() const { return size.y; }
    Rect zeroPos() const { return {{0, 0}, size}; }
    Rect shrink(Vec delta) const {
        const Vec margin = {(size.x - delta.x) / 2.f, (size.y - delta.y) / 2.f};
        return {Vec(pos.x + margin.x, pos.y + margin.y), delta};
    }
};

} // namespace math

using Vec = math::Vec;
using Rect = math::Rect;

// ---- rack::Widget ----

namespace widget {

struct Widget {
    struct DrawArgs {
        NVGcontext *vg = nullptr;
    };

    math::Rect box;
    Widget *parent = nullptr;
    std::list<Widget*> children;
    bool visible = true;

    virtual ~Widget() = default;

    void setPosition(const math::Vec pos) { box.pos = pos; }
    void setSize(const math::Vec size) { box.size = size; }
    void setVisible(const bool v) { visible = v; }

    virtual void addChild(Widget *child) {
        child->parent = this;
        children.push_back(child);
    }
    virtual void removeChild(Widget *child) {
        children.remove(child);
        child->parent = nullptr;
    }
    virtual void draw(const DrawArgs &) {}
    virtual void drawLayer(const DrawArgs &args, const int layer) {
        for (auto *c : children) c->drawLayer(args, layer);
    }
    virtual void step() {}
};

struct FramebufferWidget : Widget {
    bool dirty = false;
    void setDirty(const bool d = true) { dirty = d; }
};

} // namespace widget

using Widget = widget::Widget;
using FramebufferWidget = widget::FramebufferWidget;

// ---- rack utility functions ----

inline float mm2px(const float mm) {
    return mm * 75.f / 25.4f;
}

inline math::Vec mm2px(const math::Vec mm) {
    return {mm2px(mm.x), mm2px(mm.y)};
}

template<typename T>
T *createWidget(math::Vec pos) {
    auto *w = new T();
    w->box.pos = pos;
    return w;
}

// ---- rack::settings ----

namespace settings {
    inline float haloBrightness = 0.f;
}

} // namespace rack

#endif // U8G2_VCV_TEST_RACK_STUBS_H
