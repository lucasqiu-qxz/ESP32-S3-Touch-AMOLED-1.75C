#pragma once
#include "../app.hpp"

namespace desk {
class SketchApp final : public App {
    Arduino_Canvas ink{LCD_WIDTH, LCD_HEIGHT, nullptr};
    bool ready = false;
    int color = 0;
    static constexpr uint16_t colors[] = {cyan, pink, gold, white, base};
    void stroke(Point a, Point b) {
        if (!ready || a.y < 98 || b.y < 98 || a.y > 413 || b.y > 413) return;
        int radius = color == 4 ? 12 : 3;
        int n = max(abs(b.x - a.x), abs(b.y - a.y));
        for (int i = 0; i <= n; ++i)
            ink.fillCircle(a.x + (b.x - a.x) * i / max(1,n),
                           a.y + (b.y - a.y) * i / max(1,n), radius, colors[color]);
        invalidate();
    }
public:
    void enter() override {
        if (!ready && ink.begin(GFX_SKIP_OUTPUT_BEGIN)) {
            ready = true;
            ink.fillScreen(base);
        }
    }
    void tap(Point p) override {
        if (near(p, cx, 40, 52, 19)) {
            if (ready) ink.fillScreen(base);
        } else if (p.y >= 60 && p.y < 98) {
            for (int i = 0; i < 5; ++i)
                if (abs(p.x - (cx + (i - 2) * 56)) <= 25) color = i;
        } else stroke(p, p);
        invalidate();
    }
    void drag(Point from, Point to, bool) override { stroke(from, to); }
    void draw() override {
        if (!ready) { label(cx, cy, "内存不足", pink); return; }
        memcpy(screen.getFramebuffer(), ink.getFramebuffer(), LCD_WIDTH * LCD_HEIGHT * 2);
        label(cx, 38, "清空画板", soft, 1);
        for (int i = 0; i < 5; ++i) {
            int x = cx + (i - 2) * 56;
            screen.fillCircle(x, 78, 15, colors[i]);
            if (i == 4) {
                screen.drawCircle(x, 78, 15, soft);
                screen.drawLine(x - 8, 86, x + 8, 70, soft);
            }
            if (i == color) screen.drawCircle(x, 78, 19, white);
        }
    }
};
} // namespace desk
