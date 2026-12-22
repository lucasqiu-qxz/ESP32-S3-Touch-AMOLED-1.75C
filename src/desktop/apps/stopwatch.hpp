#pragma once
#include "../app.hpp"

namespace desk {
class StopwatchApp final : public App {
    bool running = false;
    int64_t accumulated = 0, start = 0, lap = -1, displayed = -1;
    int64_t elapsed() const {
        return accumulated + (running ? esp_timer_get_time() - start : 0);
    }
    static void timeText(int y, int64_t us, int size, uint16_t color) {
        unsigned long tenths = us / 100000;
        char buf[24];
        snprintf(buf, sizeof(buf), "%02lu:%02lu.%lu", tenths / 600, tenths / 10 % 60, tenths % 10);
        text(cx, y, buf, min(size, 62 / int(strlen(buf))), color);
    }
public:
    void icon(Point p) override {
        screen.fillArc(p.x,p.y+5,32,27,0,360,white);
        screen.fillRoundRect(p.x-9,p.y-38,18,7,3,white);
        screen.fillRect(p.x-3,p.y-32,6,8,white);
        screen.fillCircle(p.x,p.y+5,5,white);
        screen.fillTriangle(p.x-2,p.y+2,p.x+2,p.y+8,p.x+14,p.y-12,white);
    }
    void tick(uint32_t, bool active) override {
        if (active && running && elapsed() / 100000 != displayed) invalidate();
    }
    void tap(Point p) override {
        if (near(p, 149, 325, 75, 34)) {
            if (running) accumulated = elapsed();
            else start = esp_timer_get_time();
            running = !running;
        } else if (near(p, 317, 325, 75, 34)) {
            if (running) lap = elapsed();
            else { accumulated = 0; lap = -1; }
        } else return;
        invalidate();
    }
    void draw() override {
        label(cx, 66, "秒表");
        int64_t t = elapsed();
        displayed = t / 100000;
        timeText(167, t, 8, white);
        if (lap >= 0) timeText(241, lap, 4, gold);
        else label(cx, 241, "分段计时", soft, 1);
        pill(149, 325, 144, running ? "暂停" : "开始", cyan);
        pill(317, 325, 144, running ? "记圈" : "清零");
    }
};
} // namespace desk
