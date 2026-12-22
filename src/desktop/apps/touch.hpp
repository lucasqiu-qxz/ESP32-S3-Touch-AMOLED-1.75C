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

class ButtonApp final : public App {
    static constexpr int pin = 0;
    bool down = false;
    unsigned presses = 0;
    uint32_t changed = 0;
public:
    void enter() override {
        pinMode(pin, INPUT_PULLUP);
        presses = 0;
        down = digitalRead(pin) == LOW;
        changed = millis();
    }
    void tick(uint32_t now, bool active) override {
        if (!active) return;
        bool sample = digitalRead(pin) == LOW;
        if (down == sample) changed = now;
        else if (now - changed >= 25) {
            down = sample;
            if (down) ++presses;
            changed = now;
            Serial.printf("BOOT down=%d presses=%u\n", down, presses);
            wake();
            invalidate();
        }
    }
    void tap(Point p) override {
        if (near(p, cx, 371, 72, 29)) { presses = 0; invalidate(); }
    }
    void draw() override {
        label(cx, 60, "按键检测");
        text(cx, 109, "BOOT  /  GPIO 0", 2, soft);
        screen.fillCircle(cx, 218, 80, down ? cyan : tile);
        screen.drawCircle(cx, 218, 85, cyan);
        label(cx, 190, down ? "按下" : "松开", down ? base : soft);
        char buf[16];
        snprintf(buf, sizeof(buf), "%u", presses);
        text(cx, 247, buf, 4, down ? base : white);
        pill(cx, 371, 144, "清零");
    }
};
} // namespace desk
