#pragma once
#include "art.hpp"
#include <stdio.h>

namespace pixpet {
struct Action {
    enum Style { Scratch,Jump,Nut,Roll,Rush,Claw,Dew,Wind,Wave,Ice,Meteor,Rain,Cloud,Moon,
                 Thorn,Cheer,Fog,Wall,Vines,Sun };
    static constexpr unsigned duration=660;
    uint32_t at=0;
    bool playing=false;
    unsigned hp[2]{};
    bool play(Duel &duel,Save &s,unsigned index,Random &rng,uint32_t now) {
        if (playing) return false;
        hp[0]=duel.me.hp;hp[1]=duel.foe.hp;
        if (!duel.play(s,index,rng)) return false;
        at=now;playing=true;return true;
    }
    bool done(const Duel &d,uint32_t now) const {
        return now-at>=duration*(d.secondActed?2:1);
    }
    static void streak(int x,int y,int dir,int len,uint16_t color) {
        for (int i=-2;i<=2;i++) screen.drawLine(x,y+i,x-len*dir,y+len/6+i,color);
    }
    static void effect(unsigned m,int t,int x,int target,int dir,uint16_t c) {
        int d=target-x;
        int u=x+d*t/100,y=189;
        int arc=t*(100-t)/55;
        if (m==Wall || m==Cheer) {
            for (int j=0;j<3;j++) {
                if (m==Wall) screen.drawCircle(x,y,44+(t/3+12*j)%36,c);
                else {
                    int v=y+38-(t+31*j)%100;
                    for (int i=0;i<4;i++) {
                        screen.drawLine(x-26,v+i,x,v-15+i,c);
                        screen.drawLine(x+26,v+i,x,v-15+i,c);
                    }
                }
            }
        } else if (m==Rain || m==Vines || m==Meteor) {
            for (int j=-2;j<=2;j++) {
                int a=target+j*20-dir*(100-t)/3,b=75+t+j*j*5;
                uint16_t color=m==Rain?(j<0?sky:j==0?coral:mint):c;
                for(int k=-2;k<=2;k++) screen.drawLine(a+k,b,a-20*dir+k,b-36,color);
                if (m==Vines) screen.fillTriangle(a-8,b,a+8,b,a,b+16,color);
                else sparkle(a,b,9,color);
            }
        } else if (m==Scratch || m==Claw) {
            for (int i=-1;i<=1;i++) {
                int a=u+dir*i*19;
                for (int k=-2;k<=2;k++) screen.drawLine(a+k,y-36,a-27*dir+k,y+32,c);
                if (m==Claw) sparkle(a,y-36,9,honey);
            }
        } else if (m==Fog || m==Dew || m==Cloud) {
            for (int j=0;j<5;j++) {
                int a=u-dir*j*15,b=y-arc+(j%2)*17;
                screen.fillCircle(a,b,m==Dew?8:17,m==Fog?lilac:sky);
                screen.fillCircle(a-3,b-3,m==Dew?3:10,snow);
            }
        } else if (m==Wave || m==Sun || m==Ice) {
            for (int i=-1;i<=1;i++) {
                screen.drawCircle(u-dir*i*19,y,21+t/4,c);
                screen.drawCircle(u-dir*i*19,y,22+t/4,c);
            }
            if (m==Sun) screen.fillCircle(u,y,24,honey);
            if (m==Ice) sparkle(u,y,24,snow);
        } else if (m==Nut || m==Thorn || m==Roll) {
            int b=m==Roll?y+18:y-arc;
            if (m==Thorn) sparkle(u,b,24,c);
            screen.fillCircle(u,b,m==Roll?27:16,c);
            screen.fillCircle(u-6,b-6,5,paper);
            if (m==Nut) screen.fillEllipse(u,b-10,17,7,0x8926);
        } else {
            for (int i=-1;i<=1;i++) streak(u,y+i*19-(m==Jump?arc:0),dir,42+i*12,c);
            if (m==Moon) {
                screen.fillCircle(u,y,29,honey);screen.fillCircle(u+10,y-8,25,0xFF9A);
            } else if (m==Wind) screen.drawCircle(u,y,26,lake);
        }
    }
    void draw(const Save &s,const Duel &d,uint32_t now) const {
        constexpr uint16_t colors[]={0xFB26,0x3574,0xCBA5,0xB3D7,coral,0xFD22,0x147F,lake,0xFB50,
            0x3D7F,0xFAA5,lilac,sky,honey,0x90D6,coral,muted,0x545F,0x704F,0xF903};
        unsigned age=now-at;
        bool second=age>=duration;
        bool mine=d.firstMine!=second;
        unsigned m=mine?d.lastMine:d.lastFoe;
        bool support=m<moveCount && !moves[m].power;
        int t=age%duration,dir=mine?1:-1;
        int x=mine?128:338,target=466-x;
        int travel=t<120?0:t<380?(t-120)*100/260:100;
        int recoil=t>=380 && t<560 && !support?(560-t)/8:0;
        int lunge=t<120?-t/9:t<380?travel/2:t<580?(580-t)/4:0;
        uint16_t color=m<sizeof(colors)/sizeof(*colors)?colors[m]:coral;
        desk::label(233,53,m<moveCount?moves[m].name:"挣扎",ink);
        for (int i=0;i<2;i++) {
            bool caster=i==int(!mine);
            int a=i?338:128;
            int bx=a+dir*(caster?(support?0:lunge):recoil);
            int by=189-(caster?(m==Jump || m==Cloud?travel*(100-travel)/50:t<380?travel/7:0):recoil/2);
            screen.fillEllipse(a,245,59,10,0xDD93);
            dog(bx,by,6,i?d.rival:s.active,!caster && recoil,i?d.foe.a.shiny:d.me.a.shiny,i?0:s.hat());
            auto &f=i?d.foe:d.me;
            unsigned value=hp[i];
            if ((!caster && t>=380) || (caster && second)) value-=i?d.dealt-d.foe.poisoned:d.taken-d.me.poisoned;
            if ((caster && t>=380) || (!caster && second)) value+=f.healed;
            screen.fillRoundRect(a-60,274,120,10,5,paper);
            if (value) screen.fillRect(a-58,276,value*116/f.a.stat(0),6,i?coral:lake);
        }
        if (t>=120 && t<460) effect(m,travel,x,target,dir,color);
        if (t>=380) {
            int a=support?x:target;
            int radius=22+(t-380)/4;
            for (int j=-1;j<=1;j++) for (int k=-1;k<=1;k++) if (j || k)
                sparkle(a+j*radius,189+k*radius,7,color);
            char txt[32];
            if (support) snprintf(txt,sizeof(txt),"%s",effects[unsigned(moves[m].effect)]);
            else snprintf(txt,sizeof(txt),"-%u",mine?d.dealt-d.foe.poisoned:d.taken-d.me.poisoned);
            desk::label(a,113-(t-380)/10,txt,0xB186);
            if ((mine?d.me:d.foe).healed) beads(heart,9,x,111,3,dogs[0]);
        }
        desk::label(233,326,mine?"我方出招":"对方出招",muted,1);
    }
};
} // namespace pixpet
