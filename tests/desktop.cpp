// Host regression. python scripts/pixpet_table.py && c++ -std=c++17 -I.pio/host tests/desktop.cpp -o desktop-test
#include "../src/desktop/grid.hpp"
#include "../lib/pixpet/game.hpp"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <stdio.h>
#include <string.h>

static void testGrid() {
    for (int n=1;n<=24;n++) {
        desk::Grid grid{n};
        assert(grid.pages()==(n+3)/4);
        for (int i=0;i<n;i++) {
            auto pos=grid.center(i), badge=grid.badge(i);
            desk::Point taps[]={pos,badge,{pos.x,pos.y+80}};
            for (auto p:taps) {
                assert(grid.hit(i/4,p)==i);
                assert(grid.nearest(i/4,p)==i);
            }
            for (int x=-1;x<=1;x+=2) for (int y=-1;y<=1;y+=2) {
                // Worst-case 112 px square and four 32 px label cells.
                desk::Point corners[]={{pos.x+56*x,pos.y+56*y},{pos.x+64*x,pos.y+80+16*y}};
                for (auto p:corners) {
                    int dx=p.x-233,dy=p.y-233;
                    assert(dx*dx+dy*dy<233*233);
                }
            }
        }
        for (int page=0;page<grid.pages();page++) {
            for (int y=0;y<466;y++) for (int x=0;x<466;x++) {
                int slot=grid.hit(page,{x,y}), near=grid.nearest(page,{x,y});
                assert(near/4==page && near>=0 && near<n);
                assert(slot==-1 || (slot/4==page && slot<n && slot==near));
            }
        }
        assert(grid.onPage(grid.pages())==0);
    }
}

#include "../src/desktop/calendar.hpp"
using namespace pixpet;
static void testCalendar() {
    desk::Calendar c;
    assert(!c.known && !c.parse("20260229000000",0) && !c.parse("20261225240000",0));
    assert(c.parse("20261224235959",0));
    assert(c.at(999999).day==24 && c.at(1000000).day==25 && c.at(86401000000ULL).day==26);
    assert(c.parse("20280228235959",0) && c.at(1000000).day==29);
    assert(c.parse("20261231235959",0) && c.at(1000000).year==2027);
}
static void testEggs() {
    Random r(919);
    for (unsigned tier=0;tier<3;tier++) {
        unsigned histogram[3]{};
        for (unsigned i=0;i<100;i++) ++histogram[quality(tier,i)];
        for (int i=0;i<3;i++) assert(histogram[i]==odds[tier][i]);
        Save s;
        s.tokens=prices[tier]-1;
        assert(!s.buy(tier)); ++s.tokens;
        assert(s.buy(tier) && !s.tokens);
        bool seen[species]{};
        for (int i=0;i<10000;i++) {
            assert(!kinds[drawKind(tier,r)].festive);
            seen[drawKind(tier,r)]=true;
            s.eggs[tier]=1;
            assert(s.hatch(tier,r));
            if (s.pending<species) {
                auto id=s.pending;
                s.care.fullness[s.index()]=80;
                auto before=s.tokens;
                assert(!s.hatch(tier,r));
                assert(s.resolve(stock) && s.tokens-before==salvage[kinds[id].tier]);
                assert(!s.resolve(stock));
            }
            assert(s.valid());
        }
        if (tier==0) assert(s.lucky>0 && !s.unlucky);
        if (tier==2) assert(s.unlucky>0 && !s.lucky);
        for(unsigned id=0;id<species;id++) if (kinds[id].tier==tier) assert(seen[id]!=kinds[id].festive);
        s.eggs[tier]=1; assert(s.hatch(tier,r) && s.pending<species);
        auto id=s.pending;
        s.extra.shiny=1; s.tokens=tokenLimit;
        assert(!s.resolve(stock) && s.pending==id);
        assert(s.resolve(5) && s.current().shiny && s.active==id && s.slot==5 && s.valid());
    }
}
static void testNest() {
    Random r(44);
    unsigned bright=0;
    for (unsigned id=0;id<species;id++) {
        Save s;
        assert(!s.breed(id,0,1,r) && !s.choose(id));
        s.tokens=10*gold; s.hatched=2;
        for (int j=0;j<500;j++) {
            auto &g=s.pets[id];
            if (!j) g[0]=newborn(id,r);
            g[1]=newborn(id,r); s.count[id]=2;
            g[1].female=g[0].female;
            assert(!s.breed(id,1,0,r));
            g[1].female=!g[0].female;
            auto first=g[0],second=g[1];
            auto before=s.tokens;
            assert(s.choose(id) && s.train(1));
            assert(s.choose(id,1) && s.train(3));
            assert(s.reroll(r) && s.current().nature!=second.nature);
            assert(s.breed(id,1,0,r) && s.count[id]==1 && s.active==id && !s.slot);
            assert(s.tokens==before-natureCost && !g[0].spent && s.valid());
            bright+=g[0].shiny;
            for (unsigned k=0;k<6;k++) {
                unsigned sum=first.base[k]+second.base[k];
                assert(g[0].base[k]*20>=9*sum && g[0].base[k]*20<=11*sum);
            }
        }
    }
    assert(bright>100 && bright<500);
}
static void testLegacyAndRewards() {
    Legacy old{0x50585001,950,111,10,25,12,3,8,2,1000,5,2,3,1,{5,0,6}};
    Save s;
    assert(s.migrate(old) && s.collected()==2 && s.current().level==6 && s.eggs[0]==3);
    s.care.fullness[s.index()]=80;
    assert(s.exchange(false)==10 && !s.exchange(false) && s.exchange(true)==26 && !s.exchange(true));
    Random r(1); assert(s.knock() && s.tokens==987 && !s.reroll(r));
    s.tokens=tokenLimit; assert(!s.knock());
    for(int i=0;i<100;i++) {
        Duel d; d.start(s,r); d.foe.hp=1; d.me.a.base[5]=255;
        assert(d.play(s,0,r) && !d.play(s,0,r));
        if (s.learning!=emptyMove) assert(s.finishLesson(4));
    }
    assert(s.tens==10 && s.streak==100 && s.wins==108);
    Duel d; d.start(s,r,{Match::Wild,5}); d.me.hp=1; d.foe.hp=500; assert(d.play(s,0,r) && !s.streak && s.tens==10);
    assert(badges[10].times(s)==10 && badges[11].times(s)==1);
    assert(frameRank(0)==-1 && frameRank(9)==0 && frameRank(10)==1 && frameRank(49)==1 &&
           frameRank(50)==2 && frameRank(99)==2 && frameRank(100)==3);
    assert(s.valid()); s.slot=6; assert(!s.valid());
    s.slot=0; s.current().nature=255; assert(!s.valid());
}
static void testLimitsAndClock() {
    Save s;
    s.minutes=8; s.tokens=tokenLimit-1;
    assert(!s.exchange(true) && !s.redeemed);
    assert(s.buy(0) && s.exchange(true)==16 && !s.exchange(true));
    s.duration=1;
    Focus f;
    f.start(s,1000);
    assert(!f.tick(s,60999) && s.minutes==8);
    f.running=false;
    assert(!f.tick(s,99000));
    f.start(s,100000);
    assert(!f.tick(s,100001) && s.minutes==9);
    assert(f.tick(s,500000) && s.minutes==13 && s.remaining==0 && s.sessions==1);
    assert(!f.tick(s,900000) && s.minutes==13);
    Random rng(85);
    assert(s.hatch(0,rng));
    Duel d; d.start(s,rng);
    assert(!d.play(s,2,rng) && d.play(s,0,rng) && d.me.pp[0]==19);
    for (unsigned i=0;i<127;i++) assert(s.train(i%6));
    assert(!s.train(0) && s.valid());
    s.active=255; assert(!s.valid());
    s.active=0; s.duration=255; assert(!s.valid());
    s.duration=1; s.redeemed=99; assert(!s.valid());
    s.steps=UINT32_MAX-2;
    add(s.steps,4);
    assert(s.steps==UINT32_MAX);
    Individual a{};
    a.level=50; a.nature=1; a.base[0]=a.base[1]=a.base[3]=80;
    a.iv[0]=a.iv[1]=a.iv[3]=80;
    assert(a.stat(0)==155 && a.stat(1)==110 && a.stat(3)==90);
}
static void testSkills() {
    Random rng(154);
    for (unsigned tier=0;tier<3;tier++) {
        int counts[6]{};
        for (unsigned x=0;x<100;x++) ++counts[rollRank(tier,x)];
        for (unsigned k=0;k<6;k++) assert(counts[k]==bands[k].weight[tier]);
    }
    for (unsigned id=0;id<species;id++) for (int i=0;i<500;i++) {
        auto p=newborn(id,rng);
        assert(p.valid(id) && bands[p.rank()].weight[kinds[id].tier]>0);
        for (unsigned j=0;j<6;j++) assert(p.iv[j]<=p.base[j]);
    }
    Save s;
    assert(!s.known(0) && s.hatch(0,rng) && s.known(0) && !s.known(1));
    assert(s.equipped().id[0]==0 && s.equipped().id[1]==emptyMove);
    assert(moves[0].power==20 && moves[0].pp==20);
    for (int lv=2;lv<=99 && s.learning==emptyMove;lv++) s.levelUp();
    assert(s.learning<moveCount && s.valid());
    assert(!s.choose(s.active) && !s.finishLesson(5));
    auto newId=s.learning;
    assert(s.finishLesson(3) && s.equipped().id[3]==newId && s.valid());
    assert(s.lottery(0,rng)==emptyMove && !s.books());
    for(unsigned tier=0;tier<3;tier++) {
        s.tokens=prices[tier];
        auto m=s.lottery(tier,rng);
        assert(m>0 && m<moveCount && s.inventory[m]>0 && s.known(m) && !s.tokens);
    }
    s.inventory[moveCount-1]=2;
    assert(s.equip(0,moveCount-1) && !s.equip(1,moveCount-1) && s.inventory[moveCount-1]==1);
    assert(s.valid());
    Duel d; d.start(s,rng);
    d.me.pp[0]=0;
    assert(!d.play(s,0,rng) && !d.round);
    for (auto &v:d.me.pp) v=0;
    assert(d.play(s,0,rng) && d.lastMine==emptyMove);
    d.start(s,rng); assert(d.me.pp[0]==moves[moveCount-1].pp);
    Save v2;
    v2.format=0x50585002; v2.count[0]=1; v2.hatched=1;
    auto &a=v2.pets[0][0]; a=newborn(0,rng); a.level=9;
    for (auto &v:a.iv) v=14;
    assert(v2.migrateV2() && v2.valid() && v2.equipped().has(3) && v2.known(0));
    Rhythm beat;
    assert(beat.tap(UINT32_MAX-99,0,rng));
    assert(!beat.tap(159,0,rng) && beat.combo==1);
    assert(beat.tap(160,0,rng) && beat.combo==2 && beat.blocked==1);
    assert(beat.tap(900,0,rng) && beat.combo==1);
}
static void testAdventure() {
    Save s; Random rng(499);
    assert(s.hatch(0,rng));
    Duel d;
    assert(!d.start(s,rng,{Match::PvP,0}) && !d.start(s,rng,{Match::Gym,1}));
    assert(!d.start(s,rng,{Match::Wild,mapCount}));
    assert(victoryXP(1,1,1,Match::Wild)==18 && victoryXP(1,0,1,Match::Wild)==19);
    assert(victoryXP(99,7,99,Match::Gym)==0);
    for (unsigned i=0;i<mapCount;i++) for (unsigned lv=1;lv<=99;lv++) {
        s.current().level=lv;
        assert(d.start(s,rng,{Match::Wild,i}));
        assert(d.foe.a.level>=maps[i].low && d.foe.a.level<=maps[i].high);
        assert(victoryXP(lv,d.rival,d.foe.a.level,Match::Wild)<=requiredXP(lv));
    }
    s.current().level=1;
    s.experience[s.active][0]=requiredXP(1)-1;
    assert(d.start(s,rng)); d.foe.hp=1;
    assert(d.play(s,0,rng) && d.promoted && d.learned==1 && s.xp()==d.earned-1);
    s.current().level=99; s.experience[s.active][0]=0;
    for (unsigned i=0;i<gymCount;i++) {
        assert(d.start(s,rng,{Match::Gym,i}));
        assert(d.rival==gyms[i].pet && d.foe.a.level==gyms[i].level);
        d.foe.hp=1; d.me.hp=500;
        assert(d.play(s,0,rng) && s.gymBadges==(1u<<(i+1))-1 && s.valid());
    }
    assert(!d.start(s,rng,{Match::Gym,gymCount}));
}
static void testNamesAndV3() {
    Random rng(633);
    Save old;
    assert(!old.rename({}));
    old.hatched=6; old.count[0]=6; old.tokens=42;
    for (int i=0;i<6;i++) {
        old.pets[0][i]=newborn(0,rng);
        old.pets[0][i].level=30;
        old.pets[0][i].female=i%2;
        old.initMoves(0,i,v3MoveCount);
    }
    old.discover(13);old.inventory[13]=2;old.gymBadges=7;
    old.experience[0][5]=17;
    assert(old.choose(0,5) && old.valid());
    old.format=0x50585003;
    Save s;
    memcpy(static_cast<void *>(&s),&old,offsetof(Records<allKinds>,names));
    assert(s.migrateV3() && s.valid() && s.xp()==17 && s.tokens==42 && s.slot==5 &&
           s.gymBadges==7 && s.inventory[13]==2 && s.seen==old.seen &&
           !memcmp(&s.equipped(),&old.equipped(),sizeof(SkillSet)));
    char name[13];
    assert(!strcmp(s.displayName(name),kinds[0].name));
    Nickname n;
    assert(!n.append(255) && n.append(128) && n.append('A') && n.append('z') && n.append('0'));
    assert(!n.append('1') && s.rename(n) && !strcmp(s.displayName(name),"小Az0"));
    n.erase(); assert(n.append('1'));
    assert(s.choose(0,1) && s.rename(n) && !strcmp(s.displayName(name),"小Az1"));
    Save reopened;
    memcpy(&reopened,&s,sizeof(s));
    assert(reopened.valid() && !strcmp(reopened.displayName(name),"小Az1"));
    assert(!s.rename({{0,'A'}}) && !s.rename({{255}}));
    s.pending=0;s.extra=newborn(0,rng);
    assert(s.resolve(1) && !strcmp(s.displayName(name),kinds[0].name));
    s.current().female=1;
    assert(s.rename(n) && s.breed(0,1,2,rng) && !strcmp(s.displayName(name),kinds[0].name));
    assert(s.choose(0,4) && !strcmp(s.displayName(name),"小Az0") && s.xp()==17 && s.valid());
    assert(s.rename({}) && !strcmp(s.displayName(name),kinds[0].name));
    for (unsigned i=0;i<nameCharCount;i++) {
        uint8_t code=128+i;
        assert(s.rename({{code,code,code,code}}) && strlen(s.displayName(name))==12);
    }
    s.names[0][0].code[0]=255;assert(!s.valid());
}

static void testEffects() {
    Random rng(614);
    Individual a=newborn(0,rng);a.level=60;
    Fighter user,target;
    user.start(a,{});target.start(a,{});
    assert(moves[5].effect==Effect::Drain);
    user.hp-=20;target.hp=5;
    assert(user.strike(target,5,rng)==5 && user.healed==2 && user.hp==a.stat(0)-18);
    user.hp=a.stat(0)-1;target.start(a,{});
    assert(user.strike(target,5,rng)>4 && user.healed==1 && user.hp==a.stat(0));
    assert(!user.strike(target,15,rng));
    user.finishRound(15,7);
    assert(user.buff.effect==Effect::Boost && user.debuff.effect==Effect::Slow);
    assert(user.speed()<target.speed());
    auto damage=[&]() {
        Random same(436);
        target.hp=a.stat(0);
        return user.strike(target,0,same);
    };
    unsigned boosted=damage();
    user.finishRound(0,0);user.finishRound(0,0);
    assert(user.speed()==target.speed() && user.buff.left==1);
    user.finishRound(0,0);
    auto plain=damage();
    assert(!user.buff.left && boosted>plain);
    target.finishRound(17,0);
    auto guarded=damage();
    assert(guarded<plain);
    user.finishRound(0,16);
    assert(damage()<guarded);
    target.finishRound(15,0);
    assert(target.buff.effect==Effect::Boost && damage()<plain && damage()>guarded);
    assert(user.finishRound(0,14)>0 && user.debuff.effect==Effect::Poison && user.debuff.left==2);
    assert(user.finishRound(0,14)>0 && user.debuff.left==2);
    assert(user.finishRound(0,0)>0 && user.finishRound(0,0)>0 && !user.debuff.left);
    assert(!user.finishRound(0,0));

    Save s;
    assert(s.hatch(0,rng));s.current()=a;
    s.equipped().id[0]=15;s.discover(15);
    Duel d;
    assert(d.start(s,rng));
    d.foe.start(a,s.equipped());
    assert(d.play(s,0,rng) && d.me.buff.left==3 && d.foe.buff.left==3 && !d.dealt && !d.taken);
    assert(!d.play(s,3,rng) && d.me.buff.left==3 && d.round==1);
    d.foe.hp=1;d.foe.debuff.apply(14,false);
    assert(d.play(s,0,rng) && d.over() && s.wins==1 && d.dealt==1 && d.earned);
    assert(!d.play(s,0,rng) && s.wins==1);
    assert(d.start(s,rng) && !d.me.buff.left && !d.foe.debuff.left && d.me.pp[0]==moves[15].pp);
    d.foe.start(a,s.equipped());
    d.me.hp=d.foe.hp=1;d.me.debuff.apply(14,false);d.foe.debuff.apply(14,false);
    assert(d.play(s,0,rng) && !d.me.hp && !d.foe.hp && !d.earned && s.wins==1 && !s.streak);
    assert(d.start(s,rng) && s.valid());
    d.me.skills.id[0]=0;d.foe.start(a,{});
    d.me.hp=d.foe.hp=1;d.me.debuff.apply(7,false);
    assert(d.play(s,0,rng) && !d.me.hp && d.foe.hp && !d.dealt);
}

int main() {
    testNamesAndV3(); testEffects();
    testAdventure();
    testSkills();
    testGrid(); testCalendar(); assert(selfTest()); testEggs(); testNest(); testLegacyAndRewards();
    testLimitsAndClock();
    printf("PASS maps, gyms, XP, grids, calendar, odds, overflow, breeding, achievements, skills, effects, names, rhythm, ratings, v1/v2/v3 migration. Save=%zu B\n",sizeof(Save));
}
