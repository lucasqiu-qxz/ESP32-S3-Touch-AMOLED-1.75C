#pragma once
#include "../app.hpp"

namespace desk {
class SettingsApp final : public App {
    uint32_t last = 0;
    bool managing = false;
    int page = 0;
    static constexpr int rows = 4;
    static int total() { return (appCount()+rows-1)/rows; }
    void flip(int step) {
        page = (page+step+total())%total();
        invalidate();
    }
    void adjust(Point p) {
        if (!near(p, cx, 154, 184, 37)) return;
        setLight(24 + constrain(p.x - 73, 0, 320) * 196 / 320);
        invalidate();
    }
    void list() {
        char buf[40];
        snprintf(buf,sizeof(buf),"应用管理  %d/%d",page+1,total());
        label(cx,54,buf);
        for (int j=0; j<rows; ++j) {
            int i = page*rows+j;
            if (i>=appCount()) break;
            int y=114+62*j;
            bool on = appEnabled(i);
            screen.fillRoundRect(87,y-26,292,52,22,tile);
            label(175,y,appName(i),on ? white : soft);
            if (appLocked(i)) {
                label(315,y,"常驻",soft,1);
            } else {
                screen.fillRoundRect(282,y-17,66,34,17,on ? cyan : 0x4A6C);
                screen.fillCircle(on ? 330 : 300,y,13,on ? base : white);
            }
        }
        pill(132,373,66,"<");
        pill(cx,373,112,"返回",cyan);
        pill(334,373,66,">");
    }
public:
    void enter() override { managing=false; page=0; }
    void tap(Point p) override {
        if (managing) {
            if (near(p,132,373,40,30)) flip(-1);
            else if (near(p,334,373,40,30)) flip(1);
            else if (near(p,cx,373,54,30)) { managing=false; invalidate(); }
            else for (int j=0; j<rows; ++j) {
                int i=page*rows+j;
                if (i<appCount() && near(p,cx,114+j*62,146,26)) {
                    toggleApp(i);
                    invalidate();
                    break;
                }
            }
        } else if (near(p,cx,226,124,30)) {
            managing=true;
            invalidate();
        } else adjust(p);
    }
    void drag(Point, Point p, bool) override { if (!managing) adjust(p); }
    void tick(uint32_t now, bool active) override {
        if (active && !managing && now - last >= 1000) { last = now; invalidate(); }
    }
    void draw() override {
        if (managing) { list(); return; }
        label(cx, 48, "系统设置");
        char buf[48];
        snprintf(buf, sizeof(buf), "亮度 %d%%", (light() * 100 + 127) / 255);
        label(cx, 102, buf, gold);
        int w = (light() - 24) * 320 / 196;
        screen.fillRoundRect(73, 147, 320, 15, 7, tile);
        screen.fillRoundRect(73, 147, max(w, 14), 15, 7, gold);
        screen.fillCircle(73 + w, 154, 17, white);
        pill(cx,226,248,"应用管理",cyan);
        label(cx,289,"ESP32-S3   WI-FI 2.4G",white,1);
        snprintf(buf, sizeof(buf), "%lu MB FLASH   %lu MB PSRAM",
            ESP.getFlashChipSize() >> 20, ESP.getPsramSize() >> 20);
        text(cx, 321, buf, 2, cyan);
        snprintf(buf, sizeof(buf), "CO5300   %s",
                 amoled::touchReady ? amoled::touch.getModelName() : "OFFLINE");
        text(cx, 350, buf, 2, soft);
        unsigned long seconds = millis() / 1000;
        snprintf(buf, sizeof(buf), "UP  %02lu:%02lu:%02lu", seconds/3600, seconds/60%60, seconds%60);
        text(cx, 380, buf, 2);
    }
};
} // namespace desk
