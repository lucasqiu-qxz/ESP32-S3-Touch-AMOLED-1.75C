#pragma once
#include "../app.hpp"
#include <esp_ota_ops.h>

namespace desk {
class SettingsApp final : public App {
    uint32_t last = 0;
    bool managing = false;
    bool memory = false;
    bool calendar = false;
    Date edit;
    void editDate(Point p) {
        if (near(p,157,371,62,27)) calendar=false;
        if (near(p,309,371,62,27)) {
            edit.second=0;
            if (localCalendar.set(edit,esp_timer_get_time())) calendar=false;
        }
        int *value[]={&edit.year,&edit.month,&edit.day,&edit.hour,&edit.minute};
        int low[]={2024,1,1,0,0}, high[]={2099,12,edit.days(),23,59};
        for (int i=0;i<5;i++) {
            if (!near(p,p.x<cx?112:354,102+i*51,34,23)) continue;
            int &v=*value[i];
            v+=p.x<cx?-1:1;
            if (v>high[i]) v=low[i];
            if (v<low[i]) v=high[i];
            if (edit.day>edit.days()) edit.day=edit.days();
        }
        invalidate();
    }
    void datePage() {
        label(cx,48,"日期时间");
        const char *units[]={"年","月","日","时","分"};
        int values[]={edit.year,edit.month,edit.day,edit.hour,edit.minute};
        for (int i=0;i<5;i++) {
            int y=102+51*i;
            char buf[24]; snprintf(buf,sizeof(buf),"%02d %s",values[i],units[i]);
            label(cx,y,buf);
            for (int x:{112,354}) {
                screen.fillRoundRect(x-31,y-21,62,42,20,tile);
                label(x,y,x<cx?"-":"+",cyan);
            }
        }
        pill(157,371,122,"取消");
        pill(309,371,122,"校准",cyan);
    }
    uint32_t imageBytes = 0, capacity = 0;
    static void usage(int y,const char *name,uint32_t used,uint32_t total) {
        char line[48];
        snprintf(line,sizeof(line),"%s  %lu / %lu KiB",name,used/1024,total/1024);
        text(cx,y,line,2,white);
        int width=total ? int(uint64_t(used)*290/total) : 0;
        width=constrain(width,0,290);
        screen.fillRoundRect(cx-145,y+17,290,14,7,tile);
        if (width) screen.fillRoundRect(cx-145,y+17,max(14,width),14,7,width>=261?pink:cyan);
    }
    void showMemory() {
        label(cx,42,"内存使用");
        usage(87,"APP",imageBytes,capacity);
        usage(147,"RAM",ESP.getHeapSize()-ESP.getFreeHeap(),ESP.getHeapSize());
        usage(207,"PSRAM",ESP.getPsramSize()-ESP.getFreePsram(),ESP.getPsramSize());
        char line[48];
        snprintf(line,sizeof(line),"RAM %lu   PSRAM %lu KiB",ESP.getMinFreeHeap()/1024,ESP.getMinFreePsram()/1024);
        label(cx,258,"开机以来最少剩余",soft,1);
        text(cx,280,line,2,soft);
        snprintf(line,sizeof(line),"%lu MB FLASH   %lu MB PSRAM",
             ESP.getFlashChipSize()>>20,ESP.getPsramSize()>>20);
        text(cx,305,line,2,cyan);
        unsigned long sec=millis()/1000;
        snprintf(line,sizeof(line),"CO5300 %s  %02lu:%02lu:%02lu",
            amoled::touchReady?amoled::touch.getModelName():"OFFLINE",sec/3600,sec/60%60,sec%60);
        text(cx,328,line,2,soft);
        pill(cx,381,126,"返回",cyan);
    }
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
    void enter() override { calendar=memory=managing=false; page=0; }
    void tap(Point p) override {
        if (calendar) editDate(p);
        else if (memory) {
            if (near(p,cx,381,64,30)) { memory=false; invalidate(); }
        } else if (managing) {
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
        } else if (near(p,cx,355,128,27)) changeExit();
        else if (near(p,145,292,78,27)) {
            edit=localCalendar.at(esp_timer_get_time());
            calendar=true;
            invalidate();
        } else if (near(p,321,292,78,27)) {
            auto part=esp_ota_get_running_partition();
            capacity=part?part->size:0;
            if (!imageBytes) imageBytes=ESP.getSketchSize();
            memory=true;
            invalidate();
        } else adjust(p);
    }
    void drag(Point, Point p, bool) override { if (!managing && !memory && !calendar) adjust(p); }
    void tick(uint32_t now, bool active) override {
        if (active && !managing && now - last >= 1000) { last = now; invalidate(); }
    }
    void draw() override {
        if (calendar) { datePage(); return; }
        if (memory) { showMemory(); return; }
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
        pill(145,292,156,"日期时间");
        pill(321,292,156,"内存使用");
        pill(cx,355,256,tapExit?"退出方式  点击":"退出方式  上滑");
        auto d=localCalendar.at(esp_timer_get_time());
        snprintf(buf,sizeof(buf),"%04d-%02d-%02d  %02d:%02d",d.year,d.month,d.day,d.hour,d.minute);
        label(cx,398,localCalendar.known?buf:"日期待校准",soft,1);
    }
};
} // namespace desk
