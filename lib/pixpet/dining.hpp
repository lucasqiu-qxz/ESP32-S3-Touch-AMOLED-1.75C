#pragma once
#include "art.hpp"
#include "meal_photo.hpp"
#include <stdio.h>
#include <initializer_list>

namespace pixpet {
constexpr const char *berry[]={"...M.M...","..MMMMM..",".PPPTTTP.","PTTTTTTTT","TTTTTTTTT",".TTWTTWT.","..TTTTT..","...TWT...","....T...."};
constexpr const char *cake[]={ "....P....","...PTP...","..WWWWW..",".WWWWWWW.","WWPWWWPWW","YYYYYYYYY","PPPPPPPPP","YYYYYYYYY","SSSSSSSSS"};
constexpr const char *steak[]={"...####..","..#BBBT#.",".#BTWTTB#","#BTWTWTB#","#BTWTWTB#","#BTTWTTB#",".#BBTTB#.","..#####..","........."};
constexpr const char *pile[]={"....B....","...BBM...","..BBBBM..","...BBBB..",".BBBBBBM.","..BBBBBM.",".BBBBBBBM","BBBBBBBBB",".SSSSSSS."};
constexpr Pattern dishes[]={berry,cake,steak};
static_assert(validPattern(berry,9) && validPattern(cake,9) && validPattern(steak,9) && validPattern(pile,9));
inline void drawMeal(unsigned id,int x,int y,int size) {
    if (id>photoId) {
        if (id<=freeFood) motif(menuFood[id],x,y,size);
        return;
    }
    if (id==photoId && !photo.ready) {
        screen.fillRoundRect(x-15,y-9,30,21,4,ink);
        screen.fillRect(x-8,y-13,11,4,ink);
        screen.fillCircle(x,y+1,8,sky);
        screen.fillCircle(x,y+1,5,lake);
        screen.fillCircle(x-2,y-1,2,snow);
        return;
    }
    int n=id==photoId?MealPhoto::side:9;
    for (int r=0;r<n;r++) for (int c=0;c<n;c++) {
        uint16_t color;
        if (id==photoId) {
            auto v=photo.pixels[r*n+c];
            if (!v) continue;
            color=RGB565((v>>5)*255/7,((v>>2)&7)*255/7,(v&3)*85);
        } else {
            char ch=dishes[id][r][c];
            if (ch=='.') continue;
            color=ch=='W'?snow:ch=='M'?0x564A:ch=='T'?0xF20B:ch=='P'?0xFC32:
                  ch=='B'?0xB286:ch=='Y'?honey:0x71A6;
        }
        int u=c*size/n,v=r*size/n;
        int w=(c+1)*size/n-u,h=(r+1)*size/n-v;
        if (w && h) {
            int bx=x-size/2+u,by=y-size/2+v;
            screen.fillRect(bx,by,w,h,color);
            if (w>=4) screen.fillRect(bx+w/2,by+h/2,2,2,(color>>1)&0x7bef);
        }
    }
}

struct Dining {
    enum Phase { Idle,Entering,Select,Prepare,Moving,Chew,Happy,Exiting,Challenge,Result };
    Phase phase=Idle;
    unsigned food=0,previous=0;
    uint32_t at=0,changed=0;
    Shake shake;
    bool won=false;
    static constexpr unsigned enterMs=420;
    static FestivalDay calendar() {
        if (!desk::localCalendar.known) return {};
        return FestivalDay::on(desk::localCalendar.at(esp_timer_get_time()));
    }
    unsigned adjacent(const Care &care,bool forward) const {
        unsigned id=food;
        do {
            id=(id+(forward?1:freeFood))%(freeFood+1);
        } while (id>=photoId && !(id==photoId?photo.ready:care.have(id)));
        return id;
    }
    void enter(uint32_t now) {phase=Entering;at=now;changed=now;food=0;}
    bool eating() const {return phase>=Prepare && phase<=Happy;}
    static bool blinkAt(uint32_t now) {return now%3100<150 || now%7130<130;}
    static int bob(uint32_t now) {return abs(int(now%2100)-1050)/240;}
    bool needsFrame(uint32_t now,uint32_t last) const {
        if (phase==Select && now-changed>=320 && last-changed>=280)
            return blinkAt(now)!=blinkAt(last) || bob(now)!=bob(last);
        return now-last>=(phase==Challenge?30u:20u);
    }
    void select(const Care &care,bool forward,uint32_t now) {
        food=adjacent(care,forward);changed=now;
    }
    bool eat(Save &s,uint32_t now,Random &rng,bool imu) {
        if (phase!=Select || !s.has(s.active)) return false;
        uint32_t today=0;
        if (desk::localCalendar.known) {
            auto d=desk::localCalendar.at(esp_timer_get_time());
            today=d.year*10000+d.month*100+d.day;
        }
        previous=s.care.fullness[s.index()];
        if (!s.care.eat(s.active,food,today,rng.below(100),imu,s.slot)) return false;
        phase=Prepare;at=now;return true;
    }
    bool tick(Save &s,uint32_t now) {
        auto t=now-at;
        switch (phase) {
            case Entering: if (t>=enterMs) phase=Select;break;
            case Exiting: if (t>=enterMs) phase=Idle;break;
            case Prepare: case Moving: case Chew: case Happy:
                if (t<270) phase=Prepare;
                else if (t<860) phase=Moving;
                else if (t<1460) phase=Chew;
                else if (t<2400) phase=Happy;
                else if (s.care.interrupted) {phase=Challenge;shake.begin(now);at=now;}
                else phase=Select;
                break;
            case Challenge:
                if (shake.advance(now)) {
                    won=shake.energy>0;phase=Result;at=now;
                    return s.care.finish(won);
                }
                break;
            case Result: if (t>=1800) phase=Select;break;
            default:break;
        }
        return false;
    }
    static uint16_t mix(uint16_t a,uint16_t b,int t) {
        int u=100-t;
        return (((a>>11)*u+(b>>11)*t)/100<<11) |
               ((((a>>5)&63)*u+((b>>5)&63)*t)/100<<5) | ((a&31)*u+(b&31)*t)/100;
    }
    static void interior(desk::Area area) {
        for (int y=area.y/8*8;y<232;y+=8) screen.fillRect(area.x,y,area.w,8,mix(0xFED7,0xFFBC,y*100/240));
        for (int x:{67,345}) {
            if (x+54<=area.x || x>=area.x+area.w) continue;
            screen.fillRoundRect(x,63,54,112,26,0xFFFF);
            screen.fillRoundRect(x+5,68,44,102,22,0xD7BF);
            screen.fillRect(x+25,70,4,99,snow);
            screen.fillRect(x+3,116,48,4,snow);
        }
        screen.fillRect(area.x,229,area.w,area.h<LCD_HEIGHT && area.y+area.h<=280?51:183,0xFEF7);
        // Keep the animated tabletop clear of the static carousel at y=280.
        screen.fillEllipse(233,248,196,30,0xED93);
        screen.fillEllipse(233,245,196,30,0xFFDD);
        screen.fillEllipse(233,244,181,27,0xFF59);
        sparkle(143,114,7,snow);sparkle(324,174,6,snow);
    }
    void draw(const Save &s,uint32_t now,desk::Area area={}) const {
        using desk::label;
        constexpr int x=233;
        char line[72];
        const bool partial=area.h<LCD_HEIGHT && area.y+area.h<=280;
        // A carousel change transmits only the bottom strip but redraws the whole
        // scene in RAM, so a moving pet cannot leave stale pixels above the plate.
        interior(area.y>=180?desk::Area{}:area);
        auto t=now-at;
        int k=phase==Idle?0:100;
        if (phase==Entering || phase==Exiting) {
            int u=t<enterMs?t*100/enterMs:100;
            k=u*u*(300-2*u)/10000;
            if (phase==Exiting) k=100-k;
        }
        bool challenge=phase==Challenge || phase==Result;
        bool chewing=phase==Chew;
        bool happy=phase==Happy || (phase==Result && won);
        bool moving=phase==Moving;
        int hop=chewing?(100-abs(int(t%200)-100))/13:happy?(100-abs(int(t%200)-100))/7:0;
        int y=184-51*k/100-hop+bob(now);
        if (phase==Prepare || moving) y+=6;
        int u=x;
        if (challenge) {u+=phase==Challenge?int(t/80%3)*5-5:0;y=192-hop+int(t/160%2)*7;}
        bool blink=chewing || happy || blinkAt(now);
        screen.fillEllipse(x,y+74,87,11,0xE591);
        dog(u,y,9,s.active,blink,s.current().shiny,s.hat());
        int lip=u+(s.active==duckId?10:-3),mouth=y+(s.active==duckId?11:-2);
        if (phase==Prepare || moving || chewing || happy || challenge) {
            int h=happy?5:chewing?2+hop:challenge?3:10;
            screen.fillEllipse(lip,mouth,13,h,0x69A6);
            screen.fillEllipse(lip,mouth+h/2,8,h/2,0xFC73);
        }
        if (phase==Idle) return;
        auto &care=s.care;
        if (challenge) {
            label(x,47,phase==Challenge?"摇晃助力":won?"拉屎成功":"拉屎失败",ink);
            screen.fillRoundRect(103,74,260,18,9,paper);
            if (shake.energy) screen.fillRoundRect(106,77,shake.energy*254/5000,12,6,shake.energy<1500?coral:lake);
            Breed brown{pile,0xDBA9,0x8244,0xA2A4,snow,honey};
            int drop=phase==Result?42:int(t%720)*38/720;
            beads(pile,9,306,241+drop,phase==Result?6:3+int(t/350%2),brown);
            if (phase==Challenge) {
                snprintf(line,sizeof(line),"体力 %d%%    再坚持 %u 秒",shake.energy/50,unsigned((15000-shake.elapsed+999)/1000));
                label(x,322,line,ink,1);
                label(x,369,"连续轻摇   越快恢复越多",ink,1);
                sparkle(120,194,6+drop/5,snow);
                sparkle(342,160,8+drop/6,honey);
            } else {
                snprintf(line,sizeof(line),"经验 %s%u",won?"+":"-",won?shakeReward:shakeLoss);
                label(x,332,line,ink);
                snprintf(line,sizeof(line),"好感 Lv.%u    今日 %u/%u",s.bond().level,care.attempts,shakeLimit);
                label(x,373,line,ink,1);
            }
            return;
        }
        unsigned value=care.fullness[s.index()];
        if (phase==Prepare || moving || chewing) value=previous;
        if (phase==Happy && t<1960) value=previous+(value-previous)*(t-1460)/500;
        if (!partial || area.y<41) {
            auto date=calendar();
            if (date.next==festivalCount) snprintf(line,sizeof(line),"节日倒计时  请先校时");
            else if (!date.left) snprintf(line,sizeof(line),"%s %d月%d日  今天",festivalNames[date.next],date.month,date.day);
            else snprintf(line,sizeof(line),"%s %d月%d日  剩%u天",festivalNames[date.next],date.month,date.day,date.left);
            label(x,31,line,ink,1);
        }
        if ((phase==Select || eating()) && (!partial || area.x<138)) {
            const auto &b=s.bond();
            snprintf(line,sizeof(line),"好感 Lv.%u",b.level);
            label(90,133,line,ink,1);
            if (b.level==bondCap) snprintf(line,sizeof(line),"已满级");
            else snprintf(line,sizeof(line),"经验 %u/%u",b.xp,b.needed());
            label(90,156,line,ink,1);
        }
        if (!partial || area.x+area.w>330) {
            unsigned mood=moodIndex(value);
            label(376,102,moods[mood],ink,1);
            snprintf(line,sizeof(line),"收益 %u%%",moodRates[mood]);
            label(376,124,line,ink,1);
            snprintf(line,sizeof(line),"饱食 %u",value);
            label(376,146,line,ink,1);
            screen.fillRoundRect(336,160,80,10,5,paper);
            if (value) screen.fillRoundRect(338,162,1+value*75/100,6,3,coral);
        }
        constexpr int plate=246;
        screen.fillEllipse(x,plate+10,106,23,mix(0xFEF7,0xCCCF,k));
        screen.fillEllipse(x,plate+4,104,22,mix(0xFEF7,0xE698,k));
        screen.fillEllipse(x,plate,105,22,mix(0xFEF7,snow,k));
        screen.fillEllipse(x,plate,87,15,mix(0xFEF7,0xF73B,k));
        if (!chewing && !happy) {
            int a=moving?int(t-270)*100/590:0;
            int bump=now-changed<280?(140-abs(int(now-changed)-140))/12:0;
            drawMeal(food,x+(lip-x)*a/100+4*a*(100-a)/250,(plate-22)*(100-a)/100+mouth*a/100-a*(100-a)/65,
                     (54+bump-43*a/100)*k/100);
        } else if (chewing) {
            for (int i=0;i<6;i++) {
                int d=(t+i*72)%300/6;
                screen.fillRect(lip+(i%2?1:-1)*(15+d),mouth+d/2,5,5,i%2?honey:coral);
            }
        } else {
            int rise=(t-1460)/20;
            beads(heart,9,133,153-rise,4,dogs[0]);sparkle(338,140-rise,12,honey);
            snprintf(line,sizeof(line),"+%u",unsigned(care.fullness[s.index()]-previous));
            label(330,188-rise,line,0xBA28);
        }
        if (partial) return;
        int bar=305;
        for (int i=-1;i<=1;i++) {
            unsigned id=i?adjacent(care,i>0):food;
            int bx=x+105*i;
            screen.fillRoundRect(bx-44,bar-25,88,49,13,i?paper:ink);
            if (!i) screen.fillRoundRect(bx-41,bar-22,82,43,10,0xFFF8);
            drawMeal(id,bx,bar,i?28:36);
        }
        auto &meal=menuFood[food];
        if (food==freeFood) snprintf(line,sizeof(line),"%s  免费不限量  饱食+%u  无经验",meal.name,meal.gain);
        else snprintf(line,sizeof(line),"%s  x%u  饱食+%u  经验+%u",meal.name,care.qty[food],meal.gain,meal.xp);
        label(x,bar+39,line,ink,1);
    }
};
} // namespace pixpet
