// Generate pixpet_table.hpp first. Keep checks active in optimized test builds.
#ifdef NDEBUG
#undef NDEBUG
#endif
#include "../lib/pixpet/storage.hpp"
#include <cassert>
#include <cstdio>
#include <cmath>
using namespace pixpet;

constexpr unsigned path[]={2,3,4,9};
static uint64_t yield(unsigned id,unsigned level) {
    return level?uint64_t(buildings[id].stages[level-1].output)*(86400/buildings[id].period):0;
}
static void curves() {
    unsigned i=0;
    unsigned periods[]={1,2,12,24};
    uint64_t previous=0;
    for (auto id:path) {
        auto &b=buildings[id];
        assert(b.period==periods[i]*3600 && b.stages[0].fee==yield(id,1)*(i+1));
        assert(yield(id,1)>previous);
        previous=yield(id,maxBuildingLevel);
        double last=0;
        for (unsigned l=2;l<=maxBuildingLevel;l++) {
            uint64_t gain=yield(id,l)-yield(id,l-1);
            assert(gain && (l==2 || gain<=yield(id,l-1)-yield(id,l-2)));
            double days=double(b.stages[l-1].fee)/gain;
            assert(days>last);
            last=days;
        }
        ++i;
    }
    Town t;
    uint64_t wallet=landPrice;
    assert(t.build(0,1,wallet) && !wallet && !t.build(0,2,wallet));
    for (unsigned id=2;id<buildingCount;id++) {
        wallet=tokenLimit/2;
        auto &b=buildings[id];
        for (unsigned l=1;l<=maxBuildingLevel;l++) {
            auto stage=b.stages[l-1];
            auto before=wallet;
            assert(t.build(0,id,wallet) && before-wallet==stage.fee);
            assert(t.work[0]==stage.seconds && t.level[0]==l-1 && t.valid());
            assert(!t.build(0,2,wallet) && !t.build(0,3,wallet));
            assert(!t.produce(0,stage.seconds-1,wallet) && t.work[0]==1);
            assert(t.accelerate(0,wallet) && !t.work[0] && t.level[0]==l && !t.seconds[0]);
            if (b.period) {
                assert(!t.produce(0,b.period-1,wallet));
                before=wallet;
                assert(t.produce(0,1+2*b.period,wallet) && wallet-before==3*stage.output);
            } else assert(t.bonus(b.axis)==stage.bonus);
        }
        assert(!t.build(0,id,wallet) && t.valid());
    }
    wallet=tokenLimit-1;
    assert(t.produce(0,UINT32_MAX,wallet) && wallet==tokenLimit && t.valid());
    assert(!t.build(lots,2,wallet) && !t.produce(lots,123,wallet));
}

// Eight visits each day, from 07:00 to 21:00. Invest in the shortest
// incremental payback first. Wait for funds instead of buying a poorer deal.
static unsigned simulate() {
    Town t;
    uint64_t cash=unlockAt;
    for (unsigned h=0;h<24*60;h++) {
        for (unsigned i=0;i<lots;i++) t.produce(i,3600,cash);
        if (h%24<16 && h%2==0) {
            for (unsigned k=0;k<lots;k++) {
                double best=1e99;
                unsigned plot=lots,choice=0;
                uint64_t fee=0;
                for (unsigned i=0;i<lots;i++) {
                    if (t.work[i]) continue;
                    auto id=t.type[i],level=t.level[i];
                    auto consider=[&](unsigned target,unsigned n) {
                        if (n>maxBuildingLevel) return;
                        uint64_t cost=buildings[target].stages[n-1].fee+(id?0:t.price(i));
                        auto old=yield(id,level),next=yield(target,n);
                        if (next<=old) return;
                        double roi=double(cost)/(next-old);
                        if (roi<best) {best=roi;plot=i;choice=target;fee=cost;}
                    };
                    consider(id?id:2,level+1);
                    for (unsigned j=1;j<4;j++) if (path[j-1]==id) consider(path[j],1);
                }
                if (plot==lots || cash<fee) break;
                if (!t.type[plot] && !t.build(plot,1,cash)) return 0;
                if (!t.build(plot,choice,cash)) return 0;
            }
        }
        assert(t.valid());
        if (h%168==0 || t.daily()>=freedomDaily)
            printf("hour %u: daily %llu, cash %llu\n",h,(unsigned long long)t.daily(),(unsigned long long)cash);
        if (t.daily()>=freedomDaily) return h;
    }
    return 0;
}

static void festivals() {
    unsigned checks=0;
    for (int y=2024;y<=2099;y++) {
        unsigned counts[festivalCount]{};
        desk::Date today{y,1,1};
        for (int i=1;today.year==y;i++,today.advance(86400)) {
            auto d=FestivalDay::on(today);
            assert(d.next<festivalCount && d.left<=100);
            auto next=today;
            next.advance(d.left*86400ULL);
            assert(d.month==next.month && d.day==next.day);
            if (next.valid()) {
                auto event=FestivalDay::on(next);
                assert(!event.left && event.next==d.next);
            }
            int minimum=367;
            for (unsigned j=0;j<festivalCount;j++) {
                int delta=festivalOrdinal[y-2024][j]-i;
                if (delta<0) delta+=365+(y%4==0);
                if (delta<minimum) minimum=delta;
                if (d.open(j+1)) counts[j]++;
            }
            assert(int(d.left)==minimum);
            checks++;
        }
        for (unsigned j=0;j<festivalCount;j++) assert(counts[j]==14);
    }
    auto closed=FestivalDay::on({2026,12,16});
    auto christmas=FestivalDay::on({2026,12,24});
    assert(christmas.next+1==christmasEvent && !christmas.left);
    const char *xmasFood[]={"圣诞松饼","圣诞苹果糖","烤鸡","圣诞甜甜圈"};
    const char *xmasWear[]={"圣诞帽","驯鹿头角","圣诞围巾"};
    unsigned food=0,wear=0;
    for (auto &o:menuFood) if (o.event==christmasEvent) assert(food<4 && !strcmp(o.name,xmasFood[food++]));
    for (auto &o:outfits) if (o.event==christmasEvent) assert(wear<3 && !strcmp(o.name,xmasWear[wear++]));
    assert(food==4 && wear==3);
    auto open=FestivalDay::on({2026,12,17});
    auto both=FestivalDay::on({2026,12,25});
    assert(!closed.open(16) && open.open(16) && open.left==7 && open.day==24);
    assert(both.open(16) && both.open(17) && both.next==16 && both.left==7);
    assert(FestivalDay::on({2026,12,30}).open(16) && !FestivalDay::on({2026,12,31}).open(16));
    assert(FestivalDay::on({2027,1,7}).open(17) && !FestivalDay::on({2027,1,8}).open(17));
    assert(FestivalDay::on({2024,2,29}).left==31);
    assert(FestivalDay::on({2026,2,17}).next==0);
    assert(FestivalDay::on({2026,3,3}).next==1);
    assert(FestivalDay::on({2026,6,19}).next==6);
    assert(FestivalDay::on({2026,8,19}).next==10);
    assert(FestivalDay::on({2026,9,25}).next==11);
    assert(FestivalDay::on({2026,4,5}).next==4);
    assert(FestivalDay::on({2026,5,10}).next==8);
    assert(FestivalDay::on({2026,6,21}).next==9);
    assert(FestivalDay::on({2026,11,26}).next==14);
    printf("PASS %u dates, 17 windows/year\n",checks);
}

static void limitedPets() {
    Random rng(159);
    Save s;
    s.tokens=10000*gold;
    bool visited[allKinds]{};
    for (unsigned event=1;event<=festivalCount;event++) {
        unsigned histogram[allKinds]{};
        for (unsigned roll=0;roll<100;roll++) {
            unsigned id=festivalChoice(event,roll);
            assert(id<allKinds && kinds[id].festive && eventOf(id)==event && !privatePet(id));
            histogram[id]++;
            visited[id]=true;
        }
        for (unsigned id=0;id<allKinds;id++)
            if (eventOf(id)==event) assert(histogram[id]==chance(id));
        desk::Date d{2026,1,1};
        d.advance(86400ULL*(festivalOrdinal[2][event-1]-1));
        auto day=FestivalDay::on(d);
        auto before=s.tokens;
        assert(!s.festivalDraw(event,{},rng) && before==s.tokens);
        for (int n=0;n<160;n++) {
            before=s.tokens;
            assert(s.festivalDraw(event,day,rng) && s.tokens==before-festivalPrice && s.valid());
            if (s.pending!=species) {
                assert(s.limitedOverflow && eventOf(s.pending)==event);
                assert(!s.festivalDraw(event,day,rng) && s.tokens==before-festivalPrice);
                if (n%2) {
                    auto value=s.income(festivalRefund);
                    assert(s.resolve(stock) && s.tokens==before-festivalPrice+value);
                } else assert(s.resolve(0) && eventOf(s.active)==event);
            } else assert(eventOf(s.active)==event && !s.hidden());
        }
    }
    for (unsigned id=0;id<allKinds;id++) {
        assert(kinds[id].festive==visited[id]);
        while (s.count[id]<stock) {
            unsigned j=s.count[id]++;
            s.pets[id][j]=newborn(id,rng);s.initMoves(id,j);
        }
    }
    assert(s.valid() && s.collected()==60 && s.choose(61,5));
    assert(s.care.eat(61,0,0,0,false,5) && s.care.fullness[371]==8);
    Storage data;
    unsigned size=data.pack(s);
    Save restored;
    assert(size>2800 && data.unpack(restored,size) && !memcmp(&s,&restored,sizeof s));
    assert(restored.active==61 && restored.slot==5 && restored.bond().xp==1);
    printf("PASS all event pools and 372-slot save, %u bytes packed\n",size);
}
static void saves() {
    Save5 old;
    old.format=0x50585005;
    old.tokens=1000000;old.knocks=2000;
    old.town.type[0]=4;old.town.seconds[0]=450;
    old.town.type[1]=7;old.care.qty[3]=9;
    old.care.love[1]=50;old.care.interrupted=1;
    old.care.fullness[1]=70;old.care.attempts=1;
    old.count[pigId]=1;old.active=pigId;old.seen=1;
    Random rng(12);
    old.pets[pigId][0]=newborn(pigId,rng);
    old.accessories[1]=2;old.worn[pigId][0]=2;old.claimed=2;
    Save s;
    assert(s.import5(old) && s.valid() && s.hat()==2 && s.claimed==2);
    assert(s.town.seconds[0]==21600 && s.town.level[0]==1 && s.town.bonus(3)==5);
    assert(s.care.qty[3]==9 && s.care.fullness[s.index()]==70 && s.bond().level==3 && !s.bond().xp);
    assert(s.care.finish(false) && !s.care.finish(false) && !s.bond().xp);
    assert(s.town.build(0,4,s.tokens) && !s.town.produce(0,34,s.tokens));
    assert(s.purchase(true,3,{})==Purchase::Closed);
    assert(s.purchase(false,3,{})==Purchase::NoPhoto);
    assert(s.purchase(true,1,{})==Purchase::Locked);
    assert(s.purchase(false,5,{})==Purchase::Locked);
    assert(s.purchase(true,0,{})==Purchase::Ok && s.wear(hatCount));
    assert(s.purchase(true,0,{})==Purchase::Owned);
    s.care.qty[0]=255;
    assert(s.purchase(false,0,{})==Purchase::Full);
    s.tokens=0;
    assert(s.purchase(false,1,{})==Purchase::Poor);
    s.tokens=gold;
    unsigned nFood=0,nDress=0;
    for (unsigned e=1;e<=festivalCount;e++) {
        desk::Date d{2026,1,1};
        d.advance(86400ULL*(festivalOrdinal[2][e-1]-1));
        auto day=FestivalDay::on(d);
        for (unsigned i=7;i<foodCount;i++) {
            if (menuFood[i].event==e) {
                assert(s.purchase(false,i,day)==Purchase::Ok && s.care.qty[i]==menuFood[i].pack);
                nFood++;
            }
            if (outfits[i-4].event==e) {
                assert(s.purchase(true,i-4,day)==Purchase::Closed);
                unsigned id=0;
                auto cash=s.tokens;
                assert(s.drawDress(e,{},rng,id)==Purchase::Closed && s.tokens==cash);
                assert(s.drawDress(e,day,rng,id)==Purchase::Ok && outfits[id].event==e);
                assert(s.tokens==cash-dressPrice && s.wear(hatCount+id));
                nDress++;
            }
        }
        unsigned id=0;
        auto cash=s.tokens;
        assert(s.drawDress(e,day,rng,id)==Purchase::Owned && s.tokens==cash);
    }
    assert(nFood==84 && nDress==84 && s.valid());
    Storage buf;
    Save restored;
    unsigned size=buf.pack(s);
    assert(!buf.unpack(restored,size-1) && buf.unpack(restored,size));
    assert(!memcmp(&s,&restored,sizeof s) && restored.valid());
    printf("PASS migration and %u+%u event goods, save %u bytes\n",nDress,nFood,size);
    old.town.seconds[0]=900;
    Save invalid;
    assert(!invalid.import5(old));
    for (unsigned j=0;j<100;j++) {
        auto *p=reinterpret_cast<unsigned char *>(&invalid);
        for (unsigned i=0;i<sizeof invalid;i++) p[i]=rng.below(100)<j?0:rng.below(256);
        assert(buf.pack(invalid)<=buf.capacity);
    }
}
static void moodsAndPay() {
    Random rng(22);
    Save s;
    assert(s.rate()==100 && s.hatch(0,rng));
    auto &full=s.care.fullness[s.index()];
    for (unsigned v=0;v<=100;v++) {
        full=v;
        auto pct=v<10?10:v<50?50:v<80?80:v<90?100:150;
        assert(s.rate()==pct && s.income(100)==pct);
    }
    assert(!s.care.eat(s.active,0,0,0,true) && s.care.qty[0]==15 && !s.bond().xp);
    assert(!s.care.decay(899) && full==100 && s.care.decay(1) && full==99);
    assert(s.care.decay(90*900+10) && full==9 && s.rate()==10);
    assert(s.care.decay(900*10) && !full && s.care.hungerElapsed==10);
    for (int i=0;i<9;i++) assert(s.knock() && !s.tokens);
    assert(s.care.fraction==90 && s.knock() && s.tokens==1 && !s.care.fraction);
    full=80;
    s.knocks=999;
    assert(s.knock() && s.tokens==2 && s.knockBase()==2);
    assert(s.knock() && s.tokens==4);
    s.knocks=1999;full=90;
    assert(s.knock() && s.tokens==7 && s.knockBase()==3);
    assert(s.knock() && s.tokens==11 && s.care.fraction==50);
    s.steps=10;
    assert(s.exchange(false)==2 && !s.care.fraction && !s.exchange(false));
    full=10;s.minutes=4;
    assert(s.exchange(true)==4 && !s.exchange(true));
    full=9;s.steps=20;
    assert(!s.exchange(false) && s.walked==20 && s.care.fraction==10);
    s.town.type[0]=2;s.town.level[0]=1;full=50;
    auto before=s.tokens;
    assert(s.produce(0,3600) && s.tokens==before+16);
    full=90;s.town.seconds[0]=3591;
    assert(s.produce(0,0,true) && s.tokens==before+46);
    Storage data; Save out;
    assert(data.unpack(out,data.pack(s)) && out.care.fraction==10 && out.care.hungerElapsed==10);
    s.format=0x50585006;s.care.fraction=255;s.care.hungerElapsed=65535;
    assert(data.unpack(out,data.pack(s)) && !out.care.fraction && !out.care.hungerElapsed);
    assert(out.knocks==s.knocks && out.tokens==s.tokens && out.fullness()==90);
    out.tokens=tokenLimit-1;out.steps+=10;
    assert(!out.exchange(false) && out.walked==20 && out.knock() && out.tokens==tokenLimit);
    Care c;
    for (int i=0;i<5;i++) assert(c.eat(pigId,freeFood,0,0,true));
    assert(!c.interrupted && !c.attempts && !c.hearts[petSlot(pigId,0)].xp);
    assert(!c.eat(pigId,freeFood,0,0,true) && !c.eat(pigId,0,0,0,true) && c.qty[0]==15);
    puts("PASS mood boundaries, free rice, satiety clock, payouts, caps and save6 migration");
}
int main(int argc,char **) {
    if (argc>1) return simulate()?0:1;
    moodsAndPay();
    curves();
    unsigned hours=simulate();
    assert(hours>=27*24 && hours<=33*24);
    festivals();
    limitedPets();
    saves();
}
