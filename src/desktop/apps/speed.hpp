#pragma once
#include "../phone.hpp"

namespace desk {
class SpeedApp final : public App {
    enum Page { Dial, Pair, Stats, Clear } page=Dial;
    bool fresh=false,waitingForPhone=false;
    uint32_t fixes=0,last=0;
    static void meter(float kmh) {
        screen.fillArc(cx,cy,222,212,120,420,0x10A4);
        const int span=int(min(1.f,kmh/200.f)*300);
        for (int i=0;i<span;i+=3) {
            float t=float(i)/300;
            uint16_t color=RGB565(int(142+113*min(1.f,t*2)),int(51+93*t*t),int(220-199*min(1.f,t*2)));
            screen.fillArc(cx,cy,222,212,120+i,120+min(span,i+4),color);
        }
    }
    static void value(int x, int y, const char *title,float v) {
        char b[20];
        label(x,y,title,soft,1);
        snprintf(b,sizeof(b),"%.1f",v);
        label(x,y+31,b);
    }
public:
    void icon(Point p) override {
        screen.fillArc(p.x,p.y+6,37,31,135,405,white);
        screen.fillCircle(p.x,p.y+6,7,white);
        screen.fillTriangle(p.x-4,p.y+2,p.x+4,p.y+10,p.x+19,p.y-16,white);
    }
    void enter() override {
        page=Dial; fresh=false; startLink();
    }
    void leave() override { stopLink(); }
    bool linkUp() const { return phone.up(); }
    void tick(uint32_t now,bool active) override {
        if (!active) return;
        phone.poll(trip);
        bool ready=trip.fresh(millis());
        if (ready) wake();
        if (ready!=fresh || fixes!=trip.ride.fixes || now-last>=1000) {
            fresh=ready; fixes=trip.ride.fixes; last=now;
            if (page==Pair && (fresh || (waitingForPhone && phone.assistantLinked()))) page=Dial;
            if (page!=Pair) invalidate();
        }
    }
    void tap(Point p) override {
        if (page==Pair) page=Dial;
        else if (page==Clear) {
            if (near(p,309,283,68,33)) { trip.clear(); page=Dial; }
            else page=Stats;
        } else if (page==Stats) {
            if (near(p,307,350,67,35)) page=Clear;
            else page=Dial;
        } else if (p.y<151 || (p.y>298 && abs(p.x-cx)<49)) {
            if (!phone.up()) startLink();
            waitingForPhone=!phone.assistantLinked();
            page=Pair;
        } else page=Stats;
        invalidate();
    }
    void report() const {
        Serial.printf("SPEED kmh=%d ap=%d fresh=%d view=%d fixes=%lu metres=%.2f seconds=%.2f avg=%.1f top=%.1f minute=%u\n",
            fresh?int(roundf(trip.kmh)):0,phone.up(),fresh,page,trip.ride.fixes,
            trip.ride.metres,trip.ride.seconds,trip.ride.average(),trip.ride.top,phone.minute());
    }
    void draw() override {
        if (page==Pair) return pairPage();
        const Ride &r=trip.ride;
        char b[40];
        if (page==Clear) {
            label(cx,157,"清空行程记录");
            label(cx,207,"如需保留请先下载 CSV",soft,1);
            pill(157,283,132,"取消"); pill(309,283,132,"清空",pink);
        } else if (page==Stats) {
            label(cx,64,"行程统计");
            value(146,129,"均速 km/h",r.average());
            value(320,129,"最高 km/h",r.top);
            snprintf(b,sizeof(b),"%.0f m    %lu s",r.metres,(unsigned long)r.seconds);
            label(cx,221,b,cyan);
            label(cx,274,"192.168.4.1/ride.csv",soft,1);
            pill(159,350,128,"返回"); pill(307,350,128,"清零",pink);
        } else {
            screen.fillScreen(RGB565(10,10,18));
            float speed=fresh ? trip.kmh : 0;
            meter(speed);
            unsigned minute=phone.minute();
            if (minute<1440) snprintf(b,sizeof(b),"%02u:%02u",minute/60,minute%60);
            else strcpy(b,"--:--");
            label(cx,69,b,RGB565(255,143,50),3);
            screen.fillRoundRect(109,106,116,9,4,tile);
            screen.fillRoundRect(241,106,116,9,4,tile);
            if (fresh) screen.fillRoundRect(194,106,31,9,4,0x1F86);
            const char *status=fresh ? (speed>0 ? "GPS 已定位" : "GPS 已定位 静止") :
                phone.assistantLinked() ? "助手已连 等待 GPS" :
                phone.connected() ? "Wi-Fi 已连 等待 GPS" : "点击配对手机";
            label(cx,137,status,fresh ? cyan : gold,1);
            snprintf(b,sizeof(b),"%d",int(lroundf(speed)));
            label(cx,219,b,0xF75F,10);
            label(cx,298,"km/h",soft,1);
            value(142,329,"均速",r.average()); value(324,329,"最高",r.top);
            label(cx,348,"GPS",fresh ? cyan : soft);
            if (r.metres<1000) snprintf(b,sizeof(b),"%.0f m",r.metres);
            else snprintf(b,sizeof(b),"%.2f km",r.metres/1000);
            label(cx,399,b,white,1);
        }
    }
};
} // namespace desk
