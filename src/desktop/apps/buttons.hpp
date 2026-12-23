#pragma once
#include "../app.hpp"

namespace desk {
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
