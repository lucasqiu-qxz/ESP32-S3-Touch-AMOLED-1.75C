#pragma once
#include "../../src/desktop/app.hpp"

// Original grid sprites. Coordinates are relative to the sprite's centre.
namespace garden {
using namespace desk;
inline void sprite(int x,int y,int size,const char *art,uint16_t fruit=0xf327) {
    static constexpr uint16_t colors[]={0,0x2249,0x346d,0x456d,0x76ae,0xb790,0xff36,0xd4a9,0x9286,0xffde,0x6cfb,0x541c,0x5b51,0x9e18};
    int w=strchr(art,'/')-art, row=0,col=0;
    for (auto p=art;*p;p++) {
        if (*p=='/') { ++row; col=0; continue; }
        if (*p!='.') {
            int k=*p>='a'?*p-'a'+10:*p-'0';
            screen.fillRect(x+(col-w/2)*size,y+(row-w/2)*size,size,size,k==14?fruit:colors[k]);
        }
        ++col;
    }
}
inline void tree(int x,int y) {
    screen.fillEllipse(x,y+32,27,8,0x6630);
    sprite(x,y,5,
        ".....11111...../...113455311.../..13445544331../.1345544444441./.1455443444431./134443344333321/"
        "134443333333321/123333333323321/.1233323322221./..12222222221../...111171111.../......878....../......878....../.....88788.....");
}
inline void plant(int x,int y,int stage,int type,int scale=4) {
    static const char *sprouts[]={
        ".........../.........../.........../.........../....1....../..1441.11../..13411441./...112331../.....21..../.....21....",
        ".........../.........../......111../..11114441./.14541331../.1334121.../...1121..11/..11421441./.13442331../...11211...",
        ".....1...../....161..../..1144411../..1343431../...11211.../..1eeeee1../.1ee9eeee1./.1eeeeeee1./..1eeeee1../...11111..."};
    if (stage==2 && type==2)
        sprite(x,y,scale,".....7...../...76767.../..7676676../..7676767../...76767.../..4.777.4../..34.7.43../...34743.../....373..../.....3.....");
    else sprite(x,y,scale,sprouts[stage],type==0?0xfee9:0xf209);
}
inline void coin(int x,int y,int r) {
    screen.fillCircle(x,y,r,0xbae4);screen.fillCircle(x,y,r-2,0xff25);
    screen.fillRect(x-2,y-r/2,4,r,0xfda2); screen.fillRect(x-5,y-6,3,4,white);
}
inline void lamp(int x,int y) {
    screen.fillRect(x-3,y,6,33,0x5a66);
    screen.fillRect(x-8,y+30,16,5,0x5a66);
    screen.fillRect(x-9,y-16,18,23,0x5a66);
    screen.fillRect(x-6,y-12,12,15,0xff76);
    screen.fillRect(x-4,y-21,8,6,0x5a66);
}
inline void field(bool rain) {
    screen.fillScreen(rain?0x874f:0x9f4d);
    uint32_t seed=337;
    for (int i=0;i<175;i++) {
        seed=seed*1664525+1013904223;
        int x=seed%466,y=(seed>>16)%466;
        auto c=i%4==0?0xbeef:0x76ad;
        screen.fillRect(x,y,5,5,c);screen.fillRect(x+6,y-3,4,6,c);
        if (!(i%11)) screen.fillRect(x+4,y-7,5,5,0xff39);
    }
    tree(50,178);tree(404,126);tree(391,322);
    lamp(99,95);lamp(344,358);
    sprite(92,332,4,".........../....ccc..../..ccdddc.../.cdddddcc../.cddcccaac./cddcaaaccc./ccaaaaaccc./.cccccccc..");
    screen.fillRect(139,332,117,10,0xaba5);
    for (int i=0;i<3;i++) {
        screen.fillRect(135+i*55,325,12,24,0xaba5);
        screen.fillRect(136+i*55,325,10,7,0xfe30);
    }
    if (rain) for (int i=0;i<36;i++) {
        int x=(i*113)%466, y=(i*59+millis()/7)%468;
        screen.drawLine(x,y,x-3,y+7,0xcfbf);
    }
}
} // namespace garden
