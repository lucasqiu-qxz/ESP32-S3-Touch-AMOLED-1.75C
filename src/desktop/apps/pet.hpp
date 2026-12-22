#pragma once
#include "../../../lib/companion/art.hpp"
#include "../../../lib/companion/game.hpp"
#include "../../motion.hpp"
#include <Preferences.h>

namespace desk {
class PetApp final : public App {
    buddy::Game game;
    buddy::Walker walker;
    enum View { Home, Status, Skills, Result } view=Home;
    uint32_t sampled=0,painted=0,actionAt=0,wrote=0;
    int action=-1;
    bool dirtySave=false;
    char event[56]{};
    uint32_t eventAt=0;
    static constexpr const char *actions[]={"挥手","贴贴","跳跃","打盹","喷水","点头","吃果子","转星星","摇头","踏步","比心","玩水"};
    static constexpr const char *enemies[]={"苔球","星芋","蜜团"};

    void save() {
        Preferences p;
        if (p.begin("duck")) {
            if (p.putBytes("pet",&game.pet,sizeof(game.pet))==sizeof(game.pet)) dirtySave=false;
            p.end();
        }
        wrote=millis();
    }
    void growth(int index) {
        dirtySave=true;
        if (index>=0) {
            snprintf(event,sizeof(event),"领悟 %s",buddy::pool[index].name);
            eventAt=millis();
            save();
        }
    }
    void bar(int x,int y,int w,int value,int limit,uint16_t color) const {
        screen.fillRoundRect(x,y,w,10,5,tile);
        if (value) screen.fillRoundRect(x,y,max(10,w*value/limit),10,5,color);
    }
    void checkStep(uint32_t now) {
        auto &pet=game.pet;
        if (pet.hatched() || now-sampled<40) return;
        sampled=now;
        if (!motion::imuReady) return;
        factory::MotionSensor::Sample s{};
        if (!motion::imu.read(motion::motionBus,s)) return;
        auto a=s.accel;
        int n=walker.sample(sqrtf(a[0]*a[0]+a[1]*a[1]+a[2]*a[2]),now);
        if (!n) return;
        if (pet.walk(n)) {
            game.schedule(now); save(); notify("孵化成功"); wake();
        } else {
            dirtySave=true;
            if (pet.steps%20<n) save();
        }
        invalidate();
    }
    void panel() {
        const auto &p=game.pet;
        char b[48];
        label(cx,55,view==Status?"种族值":"技能栏");
        if (view==Status) {
            const char *names[]={"生命","攻击","防御","特攻","特防","速度"};
            for(int i=0;i<6;i++) {
                int x=147+(i%2)*172,y=126+i/2*73;
                screen.fillRoundRect(x-74,y-30,148,60,18,tile);
                snprintf(b,sizeof(b),"%s %d",names[i],p.stats[i]); label(x,y,b,i?white:cyan);
            }
            snprintf(b,sizeof(b),"等级 %u    经验 %u/%d    胜 %u",p.level,p.xp,p.need(),p.wins);
            label(cx,325,b,gold,1);
        } else {
            for(int i=0;i<4;i++) {
                int y=116+i*62;
                auto &m=buddy::pool[p.skills[i]];
                screen.fillRoundRect(80,y-27,306,54,20,tile);
                label(183,y,m.name,white,strlen(m.name)>15?1:2);
                if (m.kind==1) strcpy(b,"变化");
                else snprintf(b,sizeof(b),"%s %d",m.kind==2?"物理":"特殊",m.power);
                label(327,y,b,cyan,1);
            }
            label(cx,338,"升级时随机领悟新技能",gold,1);
        }
        pill(160,383,128,view==Status?"技能":"属性",cyan);pill(306,383,128,"返回");
    }
    void fight() {
        char b[54]; auto &p=game.pet;
        snprintf(b,sizeof(b),"%s  Lv.%d",enemies[game.species],game.foeLevel);
        label(174,69,b,white,1);bar(99,89,150,game.foe,game.foeMax,pink);
        float f=1.f-min(1.f,float(int32_t(game.next-millis()))/840.f);
        int hit=game.turn?int(12*sinf(PI*f)):0;
        buddy::rival(322+(game.myTurn?-hit:0),139,game.species);
        buddy::duck(133+(game.myTurn?0:hit),245,game.myTurn?-1:4,f);
        screen.fillRoundRect(240,211,166,98,21,tile);
        snprintf(b,sizeof(b),"可达鸭  Lv.%u",p.level);label(322,232,b,white,1);
        screen.fillRoundRect(254,251,134,9,4,base);
        if (p.hp) screen.fillRoundRect(254,251,max(9,134*p.hp/p.maxHP()),9,4,cyan);
        snprintf(b,sizeof(b),"HP %d / %d",p.hp,p.maxHP());text(322,282,b,2);
        label(cx,360,game.moveName,gold);
        snprintf(b,sizeof(b),"回合 %d    伤害 %d",game.turn/2+1,game.damage);
        label(cx,396,b,soft,1);
    }
public:
#ifdef DESKTOP_USB_TEST
    // Render an isolated off-screen frame for the bench without changing NVS.
    static void preview(unsigned mode) {
        PetApp sample;
        sample.game.pet.walk(buddy::goal);
        sample.actionAt=millis()-725;
        if (mode<12) sample.action=mode;
        else if (mode==12) sample.view=Status;
        else if (mode==13) sample.view=Skills;
        else sample.game.start(millis());
        screen.fillScreen(base);
        sample.draw();
    }
#endif
    void begin() override {
        Preferences p;
        if (p.begin("duck",true)) {
            buddy::Pet s;
            if (p.getBytesLength("pet")==sizeof(s) && p.getBytes("pet",&s,sizeof(s))==sizeof(s) && s.valid()) game.pet=s;
            p.end();
        }
        if (!game.pet.hatched()) motion::imuReady=motion::imu.init(motion::motionBus);
        game.rest=millis();game.schedule(millis());
    }
    void icon(Point p) override {
        buddy::oval(p.x,p.y,37,31,buddy::sun);
        for (int i:{-1,1}) {
            buddy::oval(p.x+i*14,p.y-5,8,8,white);screen.fillCircle(p.x+i*13,p.y-5,2,base);
            screen.fillTriangle(p.x,p.y-28,p.x+i*6,p.y-44,p.x+i*12,p.y-42,base);
        }
        buddy::oval(p.x,p.y+12,20,10,buddy::cream);
    }
    void enter() override {
        view=game.outcome==buddy::Game::None?Home:Result;
        if (!game.pet.hatched() && !motion::imuReady) motion::imuReady=motion::imu.init(motion::motionBus);
        if (!game.battle) game.schedule(millis());
    }
    void leave() override { if (dirtySave) save(); }
    void tick(uint32_t now,bool active) override {
        checkStep(now);
        if (game.advance(now)) {
            invalidate();
            if (!game.battle) {
                view=Result;
                save();
                if (!active) notify(game.pet.hp?"战斗胜利":"战斗失败");
            }
        }
        if (game.heal(now)) { save(); invalidate(); }
        if (dirtySave && now-wrote>=30000) save();
        if (!active) return;
        if (!game.battle && game.pet.hatched() && view==Home && game.pet.hp && int32_t(now-game.encounter)>=0)
            game.start(now);
        if (action!=-1 && now-actionAt>=1450) action=-1;
        if (now-painted>=uint32_t(game.battle||action!=-1?80:500)) { painted=now; invalidate(); }
    }
    void tap(Point p) override {
        if (game.battle) return;
        auto &pet=game.pet;
        if (!pet.hatched()) {
            if (!motion::imuReady) motion::imuReady=motion::imu.init(motion::motionBus);
            action=0;actionAt=millis();
        } else if (view==Result) {
            game.outcome=buddy::Game::None;view=Home;game.schedule(millis());
        } else if (view!=Home) {
            if (near(p,160,383,68,31)) view=view==Skills?Status:Skills;
            else view=Home;
        } else if (near(p,126,372,49,31)) view=Status;
        else if (near(p,340,372,49,31)) view=Skills;
        else if (near(p,cx,372,48,31)) {
            if (!game.start(millis())) notify("休息恢复中");
        } else if (millis()-actionAt>600) {
            action=pet.actions; pet.actions=(pet.actions+1)%12;
            actionAt=millis(); growth(pet.hp?game.pet.gain(6):-1);
        }
        invalidate();
    }
    void report() const {
        auto &p=game.pet;
        Serial.printf("PET steps=%u imu=%d hatched=%d level=%u hp=%u xp=%u wins=%u battle=%d skills=%u\n",
          p.steps,motion::imuReady,p.hatched(),p.level,p.hp,p.xp,p.wins,game.battle,buddy::poolSize);
    }
    void draw() override {
        auto &p=game.pet;
        uint32_t now=millis();
        float u=action<0?(now%2200)/2200.f:(now-actionAt)/1450.f;
        char b[64];
        if (game.battle) return fight();
        if (view==Skills || view==Status) return panel();
        if (view==Result) {
            bool won=game.outcome==buddy::Game::Win;
            label(cx,78,won?"战斗胜利":"战斗失败",won?gold:pink);
            buddy::duck(cx,216,won?10:3,u);
            snprintf(b,sizeof(b),"HP %d/%d    EXP +%d",p.hp,p.maxHP(),game.award);
            label(cx,326,b,white,1);
            if (game.learned>=0) {
                snprintf(b,sizeof(b),"领悟 %s",buddy::pool[game.learned].name);label(cx,355,b,gold,1);
            }
            label(cx,388,"点击继续",cyan,1);return;
        }
        screen.fillScreen(0x1128);
        screen.fillCircle(cx,202,137,0x2210);
        screen.fillEllipse(cx,302,152,22,0x2352);
        for (int i=0;i<9;i++)buddy::sparkle(i%2?70+i*6:387-i*6,120+i*22,4+i%5,i%3?0x6578:gold);
        if (!p.hatched()) {
            label(cx,53,"神秘蛋",gold);
            buddy::egg(cx,201,p.steps,int(sinf(u*PI*4)*(action>=0?10:2)));
            snprintf(b,sizeof(b),"%u / 3000 步",p.steps);label(cx,332,b);
            bar(104,362,258,p.steps,buddy::goal,cyan);
            label(cx,395,motion::imuReady?"带我一起走路吧":"传感器离线  点按重试",soft,1);
            return;
        }
        snprintf(b,sizeof(b),"可达鸭  Lv.%u",p.level);label(cx,43,b,gold);
        bar(132,72,202,p.hp,p.maxHP(),cyan);
        buddy::duck(cx,211,action,u);
        int rest=game.wait(now);
        if (rest) snprintf(b,sizeof(b),"HP %u/%d   %d 秒后恢复",p.hp,p.maxHP(),rest);
        else snprintf(b,sizeof(b),"HP %u/%d    EXP %u/%d",p.hp,p.maxHP(),p.xp,p.need());
        label(cx,326,event[0] && now-eventAt<2500?event:action>=0?actions[action]:b,white,1);
        pill(126,372,94,"属性");pill(cx,372,96,"战斗",p.hp?gold:tile);pill(340,372,94,"技能");
    }
};
} // namespace desk
