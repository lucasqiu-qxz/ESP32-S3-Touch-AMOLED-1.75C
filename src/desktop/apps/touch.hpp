#pragma once
#include "../app.hpp"

namespace desk {
class TouchApp final : public App {
    Point last{-1, -1};
    unsigned count = 0;
    void mark(Point p) {
        last = p;
        ++count;
        invalidate();
    }
public:
    void enter() override { last = {-1, -1}; count = 0; }
    void tap(Point p) override { mark(p); }
    void drag(Point, Point p, bool) override { mark(p); }
    void draw() override {
        label(cx, 61, "触摸检测");
        text(cx, 104, amoled::touchReady ? amoled::touch.getModelName() : "OFFLINE", 2, cyan);
        const uint16_t rgb[] = {RGB565_RED, RGB565_GREEN, RGB565_BLUE};
        for (int i = 0; i < 3; ++i)
            screen.fillRoundRect(65 + i * 115, 143, 106, 62, 14, rgb[i]);
        if (count) {
            char buf[40];
            snprintf(buf, sizeof(buf), "X %03d  Y %03d", last.x, last.y);
            text(cx, 260, buf, 4);
            snprintf(buf, sizeof(buf), "%u SAMPLES", count);
            text(cx, 325, buf, 2, soft);
            screen.drawFastVLine(last.x, 0, LCD_HEIGHT, cyan);
            screen.drawFastHLine(0, last.y, LCD_WIDTH, cyan);
            screen.fillCircle(last.x, last.y, 11, white);
            screen.fillCircle(last.x, last.y, 7, base);
            screen.fillCircle(last.x, last.y, 4, cyan);
        } else {
            label(cx, 265, "点击或拖动", cyan);
            text(cx, 325, "466 x 466  AMOLED", 2, soft);
        }
    }
};
} // namespace desk
