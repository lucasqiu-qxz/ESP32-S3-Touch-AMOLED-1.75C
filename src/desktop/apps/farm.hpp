#pragma once
#include "../../../lib/garden/art.hpp"
#include <Preferences.h>

namespace desk {
class FarmApp final : public App {
    enum Panel { Field, Weather, Market } panel=Field;
    struct Plot { uint16_t age=0; uint8_t crop=0; bool used=false; };
    struct Save {
        uint32_t coins=120, time=0, harvest=0;
        uint8_t land=3, seed=0;
        Plot plots[6]{};
    } game;
    static constexpr int cost[]={0,8,15}, reward[]={12,35,65}, mature[]={30,65,100};
    static constexpr const char *names[]={"甜瓜","番茄","麦穗"};
    uint32_t last=0, saved=0;
    bool changed=false;
    unsigned weather() const { return game.time/90%3; }
    void save() {
        Preferences p;
        if (p.begin("garden")) {
            if (p.putBytes("plots",&game,sizeof(game))==sizeof(game)) changed=false;
            p.end();
        }
        saved=millis();
    }
    void interact(int i) {
        if (i>=game.land) {
            if (i!=game.land) return notify("按顺序开垦");
            int fee=60+(i-3)*60;
            if (game.coins<unsigned(fee)) return notify("金币不足");
            game.coins-=fee; ++game.land;
        } else {
            auto &plot=game.plots[i];
            if (!plot.used) {
                if (game.coins<unsigned(cost[game.seed])) return notify("换免费甜瓜");
                game.coins-=cost[game.seed]; plot={0,game.seed,true};
            } else if (plot.age>=mature[plot.crop]) {
                game.coins+=reward[plot.crop]*(weather()==2 ? 2 : 1);
                ++game.harvest; plot={}; notify("收获成功");
            } else return notify("正在生长");
        }
        changed=true; save();
    }
public:
    void icon(Point p) override { garden::plant(p.x,p.y,2,1,8); }
    void begin() override {
        Preferences p;
        if (p.begin("garden",true)) {
            Save s;
            if (p.getBytesLength("plots")==sizeof(s) && p.getBytes("plots",&s,sizeof(s))==sizeof(s)
                && s.land>=3 && s.land<=6 && s.seed<3) {
                bool valid=true;
                for (auto &q:s.plots) valid &= q.crop<3;
                if (valid) game=s;
            }
            p.end();
        }
        last=saved=millis();
    }
    void enter() override { panel=Field; }
    void leave() override { if (changed) save(); }
    void tick(uint32_t now,bool active) override {
        if (now-last<1000) return;
        unsigned sec=(now-last)/1000; last+=sec*1000;
        while (sec--) {
            for (auto &q:game.plots) if (q.used && q.age<mature[q.crop]) {
                q.age+=weather()==1?3:1; changed=true;
            }
            ++game.time;
        }
        if (active) invalidate();
        if (changed && now-saved>=30000) save();
    }
    void tap(Point p) override {
        if (panel!=Field) {
            if (panel==Market && near(p,cx,211,152,98)) {
                int i=(p.y-113)/66;
                if (i<3) { game.seed=i; changed=true; save(); }
            }
            panel=Field;
        } else if (near(p,182,383,44,37)) panel=Weather;
        else if (near(p,284,383,44,37)) panel=Market;
        else for (int i=0;i<6;i++)
            if (near(p,149+i%3*84,176+i/3*88,40,42)) { interact(i);break; }
        invalidate();
    }
    void report() const {
        Serial.printf("FARM coins=%lu land=%u harvest=%lu seed=%u age=%u planted=%d weather=%u\n",
            game.coins,game.land,game.harvest,game.seed,game.plots[0].age,game.plots[0].used,weather());
    }
    void draw() override {
        using namespace garden;
        constexpr uint16_t ink=0x39e6, ivory=0xffdb;
        field(weather()==1);
        char s[60];
        screen.fillRoundRect(139,23,188,43,21,ivory);
        coin(163,44,12);
        snprintf(s,sizeof(s),"%lu   Lv.%lu",game.coins,game.harvest/5+1);
        label(243,44,s,ink,1);
        if (panel!=Field) {
            screen.fillRoundRect(73,76,320,276,32,ivory);
            if (panel==Market) {
                label(cx,104,"种子市集",ink);
                for (int i=0;i<3;i++) {
                    int y=147+i*66;
                    screen.fillRoundRect(92,y-24,282,55,16,i==game.seed?0xd76f:0xf731);
                    plant(124,y,2,i,4);
                    label(191,y,names[i],ink);
                    snprintf(s,sizeof(s),"买%d  卖%d",cost[i],reward[i]);
                    label(293,y,s,ink,1);
                }
                label(cx,326,"点选种子后点空地播种",ink,1);
            } else {
                label(cx,125,"天气预报",ink);
                label(cx,184,"晴天  正常生长",ink,1);
                label(cx,216,"春雨  三倍生长",ink,1);
                label(cx,248,"烈日  收获翻倍",ink,1);
                snprintf(s,sizeof(s),"%lu 秒后切换  点按返回",90-game.time%90);
                label(cx,303,s,0x3389,1);
            }
            return;
        }
        screen.fillRoundRect(117,76,232,39,17,0x3225);
        label(cx,95,weather()==0?"晴天  点击空地播种":weather()==1?"春雨  生长三倍":"烈日  收益翻倍",white,1);
        screen.fillRoundRect(100,124,266,193,18,ivory);
        for (int i=0;i<6;i++) {
            int x=149+i%3*84,y=176+i/3*88;
            auto &p=game.plots[i];
            screen.fillRoundRect(x-39,y-40,78,80,12,i<game.land?0xee0e:0xcded);
            if (i>=game.land) {
                coin(x,y-9,12); snprintf(s,sizeof(s),"%d",60+(i-3)*60); label(x,y+18,s,ink,1);
            } else if (p.used) {
                int m=mature[p.crop];
                plant(x,y-6,p.age>=m?2:p.age>=m/2?1:0,p.crop,5);
                screen.fillRect(x-28,y+21,56,6,0x9367);
                screen.fillRect(x-28,y+21,min(56,int(p.age)*56/m),6,p.age>=m?0x2605:0xfd02);
                if (p.age>=m) coin(x+24,y-22,8);
            } else {
                screen.fillRect(x-13,y-7,26,5,0xa42a);screen.fillRect(x-2,y-17,5,25,0xa42a);
                label(x,y+22,names[game.seed],ink,1);
            }
        }
        for (int i=0;i<2;i++) {
            int x=i?284:182;
            screen.fillCircle(x,383,39,i?0xebc3:0x3c58);
            screen.fillCircle(x,383,34,ivory);
            label(x,383,i?"市集":"天气",ink);
        }
    }
};
} // namespace desk
