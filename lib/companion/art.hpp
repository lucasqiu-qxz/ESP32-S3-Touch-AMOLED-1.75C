#pragma once
#include "../../src/desktop/app.hpp"

namespace buddy {
using namespace desk;
constexpr uint16_t outline=0x3104, sun=0xff05, shade=0xfda0, cream=0xff36, rose=0xfc51;
inline void oval(int x,int y,int w,int h,uint16_t c,int t=2) {
    screen.fillEllipse(x,y,w+t,h+t,outline);screen.fillEllipse(x,y,w,h,c);
}
inline void sparkle(int x,int y,int r,uint16_t color) {
    screen.fillTriangle(x-r,y,x+r,y,x,y-r/3,color);
    screen.fillTriangle(x-r,y,x+r,y,x,y+r/3,color);
    screen.fillTriangle(x,y-r,x,y+r,x-r/3,y,color);
    screen.fillTriangle(x,y-r,x,y+r,x+r/3,y,color);
}
inline void heart(int x,int y,int r) {
    screen.fillCircle(x-r/2,y-r/3,r*2/3,rose);screen.fillCircle(x+r/2,y-r/3,r*2/3,rose);
    screen.fillTriangle(x-r,y,x+r,y,x,y+r,rose);
}
inline void egg(int x,int y,unsigned steps,int wobble) {
    screen.fillEllipse(x,y+75,77,13,0x5bab);
    x+=wobble;
    oval(x,y,64,79,0xffdb,3);
    screen.fillEllipse(x-6,y-6,57,71,0xfffe);
    screen.fillEllipse(x-32,y-23,17,22,sun);
    screen.fillEllipse(x+29,y+19,23,16,0x4dd5);
    screen.fillEllipse(x-21,y+42,11,12,0x4dd5);
    screen.fillCircle(x+15,y-47,10,0xfde6);
    for (int i=0;i<int(steps/500);i++) {
        int a=x-11+(i%2)*13,b=y-74+i*14;
        for (int k=-1;k<=1;k++)screen.drawLine(a+k,b,x+2-(i%2)*13+k,b+14,outline);
    }
}
// Separate feet, tail, hands, head, beak and expression layers.
inline void duck(int x,int y,int action,float u) {
    float wave=sinf(u*2*PI),lift=sinf(u*PI);
    int bob=action==2?-int(lift*38):action==11?int(lift*25):int(3*wave);
    int lean=action==8?int(14*sinf(u*8*PI)):action==9?int(22*wave):0;
    screen.fillEllipse(x,y+85,76,12,0x65b0);
    y+=bob;x+=lean;
    int step=action==9 ? int(wave*12) : 0;
    for (int i:{-1,1}) {
        int fx=x+31*i,fy=y+79+i*step;
        oval(fx,fy,27,10,cream);
        screen.drawLine(fx,fy+2,fx+i*4,fy+8,0xbaa4);
    }
    screen.fillTriangle(x-41,y+28,x-93,y+12,x-54,y+52,outline);
    screen.fillTriangle(x-43,y+31,x-86,y+17,x-52,y+49,sun);
    oval(x,y+30,64,50,shade,3);
    screen.fillEllipse(x,y+23,61,46,sun);
    int a=x+(action==5?int(17*wave):0),b=y-27+(action==5?int(11*lift):0);
    for (int i=-1;i<=1;++i) {
        int dx=i*21+(action==8?int(wave*8):0);
        screen.fillTriangle(a-4,b-52,a+dx-5,b-80+abs(i)*8,a+dx+5,b-80+abs(i)*8,outline);
    }
    oval(a,b,78,61,sun,3);
    screen.fillEllipse(a-42,b-38,7,4,0xfffe);
    screen.fillCircle(a-31,b-43,3,white);
    for (int i:{-1,1}) {
        int ex=a+i*30;
        screen.fillEllipse(a+i*55,b+14,12,7,rose);
        if (action==3 || action==1 || action==10) {
            screen.fillArc(ex,b,12,9,action==3?15:195,action==3?165:345,outline);
        } else {
            oval(ex,b-7,16,14,white);
            if (action==7) sparkle(ex,b-7,10,outline);
            else screen.fillCircle(ex-i*3+int(wave*2),b-6,4,outline);
        }
    }
    if (action==4 || action==6) oval(a,b+44,27,7+int(lift*7),rose);
    oval(a,b+27,40,19,cream);
    screen.fillEllipse(a,b+14,35,13,outline);
    screen.fillEllipse(a,b+17,34,14,cream);
    screen.fillEllipse(a,b+23,38,10,cream);
    for (int i:{-1,1}) screen.fillEllipse(a+i*9,b+11,2,3,outline);
    for (int i:{-1,1}) {
        int hx=x+i*68,hy=y+6;
        if (action==0 && i==1) { hx+=int(wave*11)+15;hy-=int(lift*25); }
        if (action==1 || action==6) { hx=x+i*45;hy=y+26; }
        if (action==2 || action==11) { hx=x+i*77;hy=y+22+int(lift*15); }
        if (action==9) hy+=step*i;
        oval(hx,hy,16,32,sun);
        screen.fillCircle(hx,hy-26,12,sun);
        screen.drawLine(hx-5,hy-26,hx-7,hy-32,shade);
    }
    if (action==3) label(x+93,y-65-int(lift*20),"Zz",white);
    if (action==6) {
        screen.fillCircle(x,y+38-int(lift*13),17,0xf1a9);
        screen.fillEllipse(x+8,y+18-int(lift*13),8,4,0x270a);
    }
    if (action==10 || action==1) heart(x+75,y-78-int(lift*10),12+int(7*lift));
    if (action==7 || action==2) for (int i=0;i<5;i++)
        sparkle(x+int(98*cosf(i*1.257f+u*3)),y+int(79*sinf(i*1.257f+u*3)),11,0xffb4);
    if (action==4 || action==11) for (int i=0;i<8;i++) {
        int dx=action==4?int(123*u)+i*4:(i-4)*28;
        screen.fillCircle(x+dx,y+(action==4?12:71)-int(lift*(22+i*4)),3+i%5,0x7fdf);
    }
}
inline void rival(int x,int y,int kind) {
    uint16_t color=kind==0?0x9e43:kind==1?0xd4bd:0xfd09;
    screen.fillEllipse(x,y+44,59,9,0x418b);
    for(int i:{-1,1}) oval(x+i*35,y-17,15,23,color);
    oval(x,y+8,51,36,color,3);
    for(int i:{-1,1}) {
        screen.fillEllipse(x+i*19,y+3,4,9,outline);
        screen.fillCircle(x+i*19-1,y,2,white);
        screen.fillEllipse(x+i*31,y+15,6,3,rose);
    }
    screen.fillArc(x,y+13,7,5,0,180,outline);
}
} // namespace buddy
