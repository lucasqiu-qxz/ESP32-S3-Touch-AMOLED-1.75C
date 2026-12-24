#pragma once
#include "amoled.hpp"
#include "grid.hpp"
#include "calendar.hpp"
#include <esp_timer.h>

namespace desk {
using amoled::cx;
using amoled::cy;
using amoled::screen;

constexpr uint16_t white = RGB565_WHITE;
constexpr uint16_t base = RGB565(7, 12, 23);
constexpr uint16_t tile = RGB565(30, 40, 59);
constexpr uint16_t soft = RGB565(163, 185, 211);
constexpr uint16_t cyan = RGB565(72, 224, 215);
constexpr uint16_t pink = RGB565(255, 102, 148);
constexpr uint16_t gold = RGB565(255, 192, 80);
constexpr uint16_t blue = RGB565(109, 156, 255);

struct Area { int x = 0, y = 0, w = LCD_WIDTH, h = LCD_HEIGHT; };

inline bool near(Point p, int x, int y, int halfWidth, int halfHeight) {
    return abs(p.x - x) <= halfWidth && abs(p.y - y) <= halfHeight;
}

// All coordinates in the UI helpers are centers. Use label for UTF-8.
inline void text(int x, int y, const char *s, int scale = 2, uint16_t color = white) {
    screen.setTextSize(scale);
    screen.setTextColor(color);
    screen.setCursor(x - int(strlen(s)) * 3 * scale, y - 7 * scale / 2);
    screen.print(s);
}
void label(int x, int y, const char *s, uint16_t color = white, int scale = 2);
void wake();
void repaint();
void notify(const char *message);
void setLight(uint8_t value);
uint8_t light();
inline bool tapExit=false;
void changeExit();
void layoutChanged();
int appCount();
const char *appName(int index);
bool appEnabled(int index);
bool appLocked(int index);
void toggleApp(int index);
inline void pill(int x, int y, int w, const char *caption, uint16_t color = tile) {
    screen.fillRoundRect(x - w / 2, y - 27, w, 54, 27, color);
    label(x, y, caption, color == tile ? white : base);
}

// A registered object lives for the lifetime of the firmware. The launcher
// owns touch, brightness, redraw scheduling, the home gesture and screen.flush().
class App {
    bool dirty = true;
    Area damage;
public:
    virtual void begin() {}
    virtual void enter() {}
    virtual void leave() {}
    virtual void tick(uint32_t now, bool active) {}
    virtual void tap(Point p) {}
    virtual void drag(Point from, Point to, bool first) {}
    virtual void icon(Point center) {}
    virtual void report() const {}
    virtual void prepareUpload() {}
    // Apps that paint every pixel themselves can skip the launcher's clear.
    virtual bool opaque() const {return false;}
    virtual void draw() = 0;
    Area paintArea() const {return damage;}
    void invalidate() { dirty = true; damage = {}; }
    void invalidateArea(int x, int y, int w, int h) {
        // CO5300 requires even coordinates and dimensions.
        if (dirty || ((x|y|w|h)&1) || x<0 || y<0 || w<=0 || h<=0 ||
            w>LCD_WIDTH-x || h>LCD_HEIGHT-y) { invalidate(); return; }
        dirty = true;
        damage = {x,y,w,h};
    }
    bool takeDirty(Area &area) {
        area = damage;
        bool result = dirty;
        dirty = false;
        return result;
    }
};

struct Icon {
    const uint32_t *pixels;
    const uint8_t *packed;
    size_t length;
    constexpr Icon(const uint32_t *raw=nullptr) : pixels(raw), packed(nullptr), length(0) {}
    constexpr Icon(const uint8_t *bytes,size_t size) : pixels(nullptr), packed(bytes), length(size) {}
};

struct Entry {
    const char *id;
    const char *name;
    App &app;
    Icon icon;  // 112 x 112 ARGB8888
    uint16_t color = blue;
    const char *glyph = "+";
};
} // namespace desk
