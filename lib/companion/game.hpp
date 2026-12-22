#pragma once
#include <Arduino.h>
#include "moves.hpp"

namespace buddy {
struct Walker {
    float gravity=9.6f;
    uint32_t peak=0,previous=0;
    bool armed=false;
    byte chain=0;
    int sample(float magnitude,uint32_t now) {
        gravity+=(magnitude-gravity)*.045f;
        const float swing=magnitude-gravity;
        if (now-previous>1450) chain=0;
        if (armed && now-peak>480) armed=false;
        if (!armed && swing>1.22f && now-previous>265) { peak=now; armed=true; }
        if (!armed || swing>-.36f || now-peak<45) return 0;
        previous=now; armed=false;
        // Require three consecutive peaks, crediting the first two on confirmation.
        if (chain<3) return ++chain==3 ? 3 : 0;
        return 1;
    }
};

enum Attr { HP, Attack, Defense, Special, Resist, Speed };
constexpr uint8_t baseStats[]={50,52,48,65,50,55};
constexpr uint16_t goal=3000;

struct Pet {
    uint16_t steps=0,hp=0,xp=0;
    uint8_t level=1,stats[6]{},skills[4]{},actions=0;
    uint16_t wins=0;
    bool hatched() const { return steps==goal; }
    int stat(int i) const { return stats[i]*(level+15)/25+(i==HP ? 38+level : 7); }
    int maxHP() const { return stat(HP); }
    int need() const { return 30+level*6; }
    bool valid() const {
        if (steps>goal || level<1 || level>100 || hp>maxHP() || actions>=12) return false;
        for (auto s:skills) if (s>=poolSize) return false;
        return true;
    }
    bool walk(unsigned n) {
        if (hatched() || !n) return false;
        steps=min(unsigned(goal),steps+n);
        if (!hatched()) return false;
        memcpy(stats,baseStats,6);
        for (int i=0;i<36;i++) {
            int a=random(6),b=random(6);
            if (stats[a]>baseStats[a]-9 && stats[b]<baseStats[b]+9) { --stats[a]; ++stats[b]; }
        }
        hp=maxHP();
        uint16_t first[]={10,55,39,93};
        for (int i=0;i<4;i++) for (unsigned j=0;j<poolSize;j++) if (pool[j].id==first[i]) skills[i]=j;
        return true;
    }
    int gain(unsigned amount) {
        if (level>=100) return -1;
        xp+=amount;
        int learned=-1;
        while (xp>=need() && level<100) {
            xp-=need(); ++level;
            int slot=random(4);
            do {
                learned=random(poolSize);
            } while (learned==skills[0] || learned==skills[1] || learned==skills[2] || learned==skills[3]
                     || (slot==0 && pool[learned].kind==1));
            skills[slot]=learned;
        }
        return learned;
    }
};

struct Game {
    Pet pet;
    int foe=0, foeMax=0, foeLevel=1, species=0;
    bool battle=false, myTurn=false;
    int turn=0,boost=0,guard=0,damage=0,learned=-1,award=0;
    uint32_t next=0,rest=0,encounter=0;
    const char *moveName="";
    enum Outcome { None, Win, Loss } outcome=None;
    void schedule(uint32_t now) { encounter=now+random(30000,90001); }
    bool start(uint32_t now) {
        if (battle || !pet.hatched() || !pet.hp) return false;
        battle=true; outcome=None; turn=boost=guard=damage=award=0;
        learned=-1; species=random(3);
        foeLevel=constrain(int(pet.level)+int(random(-2,4)),1,100);
        foeMax=foe=42+foeLevel*2+random(18);
        myTurn=pet.stat(Speed)>=foeLevel*2+random(20,55);
        next=now+800; moveName="遭遇野生伙伴";
        return true;
    }
    int wait(uint32_t now) const {
        return battle || pet.hp>=pet.maxHP() ? 0 : max(0,60-int((now-rest)/1000));
    }
    bool heal(uint32_t now) {
        if (pet.hatched() && !battle && pet.hp<pet.maxHP() && now-rest>=60000) {
            pet.hp=pet.maxHP();return true;
        }
        return false;
    }
    // Each action resolves independently. The last hit ends combat immediately.
    bool advance(uint32_t now) {
        if (!battle || int32_t(now-next)<0) return false;
        next=now+840; ++turn; damage=0;
        if (myTurn) {
            auto &m=pool[pet.skills[random(4)]];
            moveName=m.name;
            if (random(100)>=m.accuracy) moveName="没有命中";
            else if (m.kind==1) {
                switch (m.id) {
                    case 156: case 287: pet.hp=min(pet.maxHP(),pet.hp+pet.maxHP()/4); break;
                    case 92: case 174: case 258: damage=max(2,foeMax/7); break;
                    case 347: case 417: case 468: case 39: case 103: boost=min(5,boost+2); break;
                    default: guard=2; boost=min(5,boost+1); break;
                }
            } else {
                int atk=pet.stat(m.kind==2?Attack:Special);
                int power=m.power?m.power:50;
                damage=3+int((power*(.16f+pet.level*.006f))*atk/(45.f+foeLevel*2)
                    *(m.element==11?1.35f:1.f)*(.85f+random(16)*.01f)*(1+boost*.2f));
            }
            foe=max(0,foe-damage);
        } else {
            int k=random(4);
            const char *enemy[]={"飞石","藤击","旋风","泡泡"};
            moveName=enemy[k];
            damage=max(1,(7+int(random(10))+foeLevel)*48/(pet.stat(k<2?Defense:Resist)+12));
            if (guard) { --guard; damage=(damage+2)/3; }
            pet.hp=max(0,int(pet.hp)-damage);
        }
        myTurn=!myTurn;
        if (pet.hp && foe && turn<80) return true;
        battle=false; rest=now; schedule(now);
        if (!foe) {
            outcome=Win; ++pet.wins; award=25+foeLevel*5;
            learned=pet.gain(award);
        } else { outcome=Loss; pet.hp=0; }
        return true;
    }
};
} // namespace buddy
