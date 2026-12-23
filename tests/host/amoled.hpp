#pragma once
// Minimal display for running the actual pet touch and page logic on the host.
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#define RGB565(r,g,b) (((r)>>3)<<11 | ((g)>>2)<<5 | ((b)>>3))
constexpr uint16_t RGB565_WHITE=0xffff;
constexpr int LCD_WIDTH=466,LCD_HEIGHT=466;
namespace amoled {
constexpr int cx=233,cy=233;
struct Screen {
    unsigned blue=0,pink=0;
    void drawCircle(int,int,int,uint16_t color) {
        if (color==0x197D) ++blue;
        if (color==0xF274) ++pink;
    }
    void fillScreen(uint16_t) {blue=pink=0;}
    void fillRoundRect(int,int,int,int,int,uint16_t) {}
    void fillRect(int,int,int,int,uint16_t) {}
    void fillCircle(int,int,int,uint16_t) {}
    void fillEllipse(int,int,int,int,uint16_t) {}
    void fillTriangle(int,int,int,int,int,int,uint16_t) {}
    void drawLine(int,int,int,int,uint16_t) {}
    void drawFastHLine(int,int,int,uint16_t) {}
    void drawFastVLine(int,int,int,uint16_t) {}
    void setCursor(int,int) {}
    void setTextSize(int) {}
    void setTextColor(uint16_t) {}
    void print(const char *) {}
};
inline Screen screen;
}
