// python scripts/pixpet_table.py && c++ -std=c++17 -I.pio/host -Itests/host tests/pixpet_ui.cpp -o pet-ui
#include "../lib/pixpet/ui.hpp"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>

using namespace pixpet;
static Interface ui;
static char title[80];
static char festival[90];
static char summary[2][48];
static int eggScale,skillScale;
void desk::label(int x,int y,const char *word,uint16_t,int scale) {
    if (x==cx && y==31) snprintf(festival,sizeof(festival),"%s",word);
    if (y==204 && (x==148 || x==318)) snprintf(summary[x==318],sizeof(summary[0]),"%s",word);
    if (x==cx && y==46) snprintf(title,sizeof(title),"%s",word);
    if (y==54 && !strcmp(word,"蛋铺")) eggScale=scale;
    if (y==54 && !strcmp(word,"技能")) skillScale=scale;
}
static bool tap(int x,int y,Page page) {
    auto changed=ui.tap({x,y},100,1324);
    assert(ui.page==page && ui.state.valid());
    ui.draw(2000,true);
    return changed;
}
static void swipe(Page dest,int dx=-140) {
    assert(!ui.drag({210,190},{230,206},true));
    assert(ui.drag({230,206},{210+dx,195},false));
    assert(!ui.drag({210+dx,195},{210+dx,155},false));
    assert(ui.page==dest);
    ui.draw(2000,true);
}
static void activities() {
    Interface v;
    auto &s=v.state;
    OldSave old;
    Random rng(474);
    old.format=0x50585004;
    old.count[11]=1;old.active=11;old.hatched=1;
    old.pets[11][0]=newborn(11,rng);old.seen=1;
    old.names[11][0].append('A');old.knocks=999;
    assert(s.importOld(old,4) && s.names[11][0].code[0]=='A' && s.valid());
    const Gift *gift=nullptr;
    assert(s.redeem(123456,rng,gift)==Claim::Invalid);
    assert(s.redeem(731025,rng,gift)==Claim::Success && s.active==duckId);
    assert(s.redeem(731025,rng,gift)==Claim::Used && s.count[duckId]==1);
    s.tokens=tokenLimit-2*gold;
    for (int i=1;i>=0;i--) {
        assert(s.redeem(888888,rng,gift)==Claim::Success && gift==&repeatGold);
        assert(s.tokens==tokenLimit-i*gold && s.claimed==1 && s.valid());
    }
    assert(s.redeem(888888,rng,gift)==Claim::WalletFull && !gift && s.tokens==tokenLimit);
    s.tokens=0;
    assert(s.redeem(661819,rng,gift)==Claim::Success && s.inventory[18]==3 && s.known(18));
    s.inventory[15]=65535;
    assert(s.redeem(240619,rng,gift)==Claim::Full && !s.count[0]);
    s.inventory[15]=0;
    assert(s.redeem(240619,rng,gift)==Claim::Success && s.count[0] && s.inventory[15]==2);
    assert(s.redeem(520887,rng,gift)==Claim::Success && s.active==pigId && s.valid());
    assert(s.collected()==2 && s.hatched==1);
    v.grade=2;
    for (unsigned i=0;i<1000;i++) assert(drawKind(2,rng)<species);
    assert(v.bookId(3)==16 && v.bookId(19)==allKinds && v.sheets()==5);
    v.open(Book);v.tap({316,291},0,123);assert(v.page==Book);
    v.grade=0;v.sheet=5;v.tap({150,291},0,123);assert(v.page==Book);
    s.tokens=10000;
    auto hat=s.drawHat(0,rng);
    assert(hat<hatCount && s.wear(hat) && s.hat()==hat+1);
    assert(s.choose(duckId) && !s.hat() && s.choose(pigId) && s.hat()==hat+1);
    v.open(Business);v.tap({233,280},0,123);assert(v.page==Business);
    s.knock();v.tap({233,280},0,123);assert(v.page==City);
    auto &town=s.town;
    auto before=s.tokens;
    assert(!town.build(0,2,s.tokens) && town.build(0,1,s.tokens) && town.build(0,2,s.tokens));
    assert(s.tokens==before-680 && !town.produce(0,50,s.tokens) && !town.level[0]);
    assert(v.tap({146,137},1,1) && town.level[0]==1 && town.seconds[0]==0);
    assert(!town.produce(0,3591,s.tokens) && town.accelerate(0,s.tokens));
    assert(town.seconds[0]==1 && s.tokens==before-660);
    v.tap({205,137},2,1);assert(v.page==Plans);v.draw(2,true);
    v.tap({146,115},3,1);assert(v.page==Construct);v.draw(3,true);
    assert(v.tap({312,320},4,1) && town.work[0]==120 && v.page==City);
    assert(town.produce(0,120,s.tokens) && town.level[0]==2 && town.seconds[0]==1);
    assert(town.build(0,5,s.tokens) && !town.bonus(1) && town.produce(0,900,s.tokens));
    assert(v.duel.start(s,rng) && v.duel.me.tower[1]==5 && !v.duel.foe.tower[1]);
    v.open(Arena);
    for (unsigned i=0;i<moveCount;i++) {
        assert(v.duel.start(s,rng));
        v.duel.me.skills.id[0]=i;
        assert(v.fx.play(v.duel,s,0,rng,1000));
        assert(!v.fx.play(v.duel,s,0,rng,1100));
        for (int t=1000;t<2320;t+=50) v.draw(t,true);
        v.advance(2320);
        assert(!v.fx.playing);
    }
    v.open(Room);v.sensor=true;
    v.tap({373,206},100,1);assert(v.page==Feeding);
    assert(!v.tap({314,380},200,1));
    v.advance(520);
    assert(v.tap({314,380},530,1) && !v.tap({314,380},531,1));
    assert(s.care.qty[0]==15 && s.care.fullness[s.index()]==8 && s.bond().xp==1);
    for (int t=530;t<2930;t+=40) {v.advance(t);v.draw(t,true);}
    v.advance(2930);assert(v.dining.phase==Dining::Challenge);
    assert(!v.advance(7929) && v.advance(7930) && s.bond().xp==0);
    assert(!s.care.finish(true));
    Shake shake;
    shake.begin(UINT32_MAX-2500);
    for (unsigned t=250;t<15000;t+=250) {
        shake.sample(9.f,shake.start+t-60);shake.sample(15.f,shake.start+t);
        assert(shake.energy>0);
    }
    assert(shake.advance(shake.start+15000) && shake.energy>0);
    Care c;c.qty[0]=20;
    Care unknown;
    assert(unknown.eat(pigId,0,0,1,true) && unknown.finish(false));
    unknown.newDay(20261224);assert(unknown.attempts==1 && unknown.undated==0);
    unknown.newDay(20261225);assert(unknown.attempts==0);
    for (int i=0;i<11;i++) {
        assert(c.eat(pigId,0,20261224,0,true));
        assert(c.finish(true)==(i<10));
    }
    auto &heart=c.hearts[petSlot(pigId,0)];
    assert(c.attempts==10 && heart.level==4 && heart.xp==41);
    assert(c.eat(pigId,0,20261223,0,true) && !c.interrupted);
    assert(c.eat(pigId,0,20261225,0,true) && c.interrupted && c.attempts==1);
    unsigned char data[576]={};
    assert(!photo.receive(data,576));data[5]=100;
    assert(!photo.receive(data,575) && photo.receive(data,576) && v.dining.adjacent(s.care,false)==freeFood);
    v.dining.food=freeFood;
    assert(v.dining.adjacent(s.care,false)==photoId && v.dining.adjacent(s.care,true)==0);
    assert(s.valid());
    Save reload;
    memcpy(&reload,&s,sizeof(s));
    assert(reload.valid() && reload.redeem(731025,rng,gift)==Claim::Used);
    assert(reload.hat()==hat+1 && reload.town.type[0]==5 && reload.bond().xp==0);
    assert(reload.choose(0));
    reload.count[0]=3;
    for (int j=0;j<3;j++) {
        reload.pets[0][j]=newborn(0,rng);
        reload.pets[0][j].female=j%2;
        reload.initMoves(0,j);
    }
    assert(reload.choose(0,2) && reload.wear(hat));
    reload.care.hearts[reload.index()].earn(23);
    assert(reload.breed(0,0,1,rng) && !reload.hat() && reload.valid());
    assert(reload.choose(0,1) && reload.hat()==hat+1 && reload.wear(hat) && !reload.hat());
    assert(reload.accessories[hat]==1 && reload.bond().level==2 && reload.bond().xp==3);
    for (unsigned i=0;i<lots;i++) {reload.town.type[i]=6;reload.town.level[i]=1;}
    assert(reload.town.bonus(2)==30 && reload.town.bonus(1)==0);
    reload.town.type[0]=buildingCount;
    assert(!reload.valid());
    puts("PASS v4 import, codes, hidden pool, wardrobe, plots, buffs, moves, meals, shake and daily cap");
}
static void market() {
    Interface v;
    Random r(222);
    auto &s=v.state;
    assert(s.hatch(0,r) && !s.hidden());
    s.tokens=gold;
    auto click=[&](int x,int y,Page page) {
        auto changed=v.tap({x,y},600,123);
        assert(v.page==page && s.valid());
        v.draw(650,true);
        return changed;
    };
    desk::localCalendar.known=false;
    photo.ready=false;
    click(373,206,Feeding);
    v.advance(1100);v.draw(1100,true);assert(strstr(festival,"请先校时"));
    click(378,211,Market);click(340,99,Market);
    assert(v.listings()==0 && v.sheets()==1);
    click(126,99,Market);
    assert(!click(300,320,PhotoLink) && s.tokens==gold);
    uint8_t bytes[576]={1};assert(photo.receive(bytes,sizeof bytes));
    assert(desk::localCalendar.set({2026,12,25},0));
    click(233,395,Feeding);
    assert(v.dining.food==3 && strstr(festival,"元旦 1月1日") && strstr(festival,"剩7天"));
    click(314,380,Market);
    assert(click(300,320,Feeding) && s.care.qty[3]==3 && s.tokens==gold-60);
    assert(click(314,380,Feeding) && s.care.qty[3]==2 && s.care.fullness[s.index()]==32 && s.bond().xp==6);
    v.advance(3000);
    click(378,211,Market);click(233,99,Market);
    assert(!click(233,170,Market) && !click(233,220,Market) && s.tokens==gold-60);
    s.care.hearts[s.index()].earn(14);
    assert(s.bond().level==2 && !s.bond().xp);
    assert(click(233,220,Market) && s.hat()==hatCount+1 && !click(233,220,Market));
    assert(click(233,170,Feeding) && v.dining.food==4);
    click(378,211,Market);click(340,99,Market);
    assert(v.listings()==9 && v.sheets()==3);
    for (unsigned j=0;j<3;j++) click(338,381,Market);
    assert(!v.sheet);
    v.open(Shop);click(233,54,FestivalShop);click(278,136,FestivalShop);
    assert(v.dressMode && click(233,318,FestivalShop));
    assert(s.hat()==hatCount+1 && v.wardrobeItem(0)==0);
    v.open(Wardrobe);click(338,381,Wardrobe);
    assert(click(233,220,Wardrobe));
    auto hat=s.hat();
    assert(hat>hatCount+3 && outfits[hat-hatCount-1].event==16);
    v.open(Market);click(340,99,Market);
    auto money=s.tokens;
    assert(desk::localCalendar.set({2027,1,8},0));
    assert(!click(233,170,Market) && s.tokens==money);
    click(233,381,Feeding);
    assert(desk::localCalendar.set({2027,2,6},0));
    v.draw(650,true);assert(strstr(festival,"春节 2月6日") && strstr(festival,"今天"));
    v.open(Wardrobe);click(338,381,Wardrobe);
    assert(v.sheets()==2 && click(233,220,Wardrobe) && !s.hat());
    assert(click(233,220,Wardrobe) && s.hat()==hat);
    assert(desk::localCalendar.set({2026,12,25},0));
    v.open(Shop);
    click(233,54,FestivalShop);assert(v.poolEvent==16);
    click(354,139,FestivalShop);assert(v.poolEvent==17);
    assert(click(233,318,Room) && eventOf(s.active)==17 && !s.hidden());
    v.draw(1500,true);
    v.open(Shop);click(233,54,FestivalShop);
    auto cash=s.tokens;
    assert(desk::localCalendar.set({2027,1,10},0));
    assert(!click(233,318,FestivalShop) && s.tokens==cash);
    v.open(Book);
    for (unsigned grade=0;grade<3;grade++) {
        v.grade=grade;
        for (v.sheet=0;v.sheet<v.sheets();v.sheet++) v.draw(1400,true);
    }
    for (unsigned i=0;i<foodCount;i++) if (menuFood[i].name) drawMeal(i,233,233,54);
    for (unsigned i=0;i<outfitCount;i++) if (outfits[i].name)
        dog(233,233,8,0,false,false,hatCount+i+1);
    puts("PASS public pet, QR, photo price, bond unlocks, festival countdown, overlap, expiry and wardrobe");
}
int main() {
    activities();
    market();
    Random r(345);
    auto &s=ui.state;
    tap(233,44,Room);
    for (unsigned id=0;id<species;id++) {
        for (unsigned i=0;i<stock;i++) {
            s.pets[id][i]=newborn(id,r);
            s.pets[id][i].female=i%2;
            s.initMoves(id,i);
            ++s.count[id];++s.hatched;
        }
    }
    tap(233,44,Rename);
    for (int mode=0;mode<3;mode++) {
        for (unsigned j=0;j<ui.sheets();j++) {
            for (int i=0;i<18;i++) assert(Nickname::supported(ui.keyCode(i)));
            swipe(Rename);
        }
        tap(123,319,Rename);
    }
    tap(83,145,Rename);tap(123,319,Rename);tap(83,145,Rename);
    assert(tap(314,380,Room) && !strcmp(title,"小A") && screen.blue && !screen.pink);
    tap(233,44,Rename);tap(233,319,Rename);tap(152,380,Room);
    assert(!strcmp(title,"小A"));
    tap(233,150,Stats);
    assert(!ui.drag({220,120},{290,320},true));
    swipe(Skills);swipe(BaseInfo);swipe(Train);swipe(Stats);swipe(Train,150);swipe(Stats);
    tap(309,380,SwitchPet);
    assert(ui.sheets()==12 && screen.blue && screen.pink);
    auto first=s.index();
    for (unsigned k=0;k<4;k++) {
        tap(177,88,SwitchPet);
        assert(ui.sortBy==(3+k)%4);
        for (unsigned j=0;j<2;j++) {
            tap(307,88,SwitchPet);
            assert(!ui.sheet && ui.descending==!j && ui.ordered==72 && s.index()==first);
            for (unsigned n=1;n<ui.ordered;n++) {
                auto a=ui.order[n-1],b=ui.order[n];
                auto x=ui.sortValue(a),y=ui.sortValue(b);
                assert(x==y?a<b:ui.descending?x>y:x<y);
            }
        }
    }
    tap(177,88,SwitchPet);tap(307,88,SwitchPet);
    unsigned top=ui.order[0];
    assert(tap(146,151,Stats) && s.index()==top);
    tap(309,380,SwitchPet);tap(307,88,SwitchPet);
    for (unsigned i=0;i<3;i++) tap(177,88,SwitchPet);
    assert(tap(146,151,Stats) && s.index()==first);
    tap(309,380,SwitchPet);
    swipe(SwitchPet,140);
    assert(ui.sheet==11 && tap(320,291,Stats) && s.active==11 && s.slot==5 && screen.pink);
    tap(309,380,SwitchPet);assert(ui.sheet==11);
    swipe(SwitchPet);
    assert(tap(146,151,Stats) && !s.active && !s.slot);
    tap(152,380,Room);assert(!strcmp(title,"小A"));
    tap(351,337,Bag);tap(233,279,Timer);tap(233,381,Bag);
    tap(343,193,Bank);tap(314,380,Bank);tap(233,381,Bag);
    tap(343,279,Shop);
    assert(eggScale==2 && skillScale==eggScale);
    tap(292,54,Shop);tap(345,115,Shop);
    tap(315,306,Inventory);tap(233,381,Shop);
    assert(ui.drawingSkills && ui.grade==2);
    s.tokens=prices[2];
    assert(tap(151,306,SkillInfo) && s.books()==1);
    tap(314,380,Inventory);tap(233,130,SkillInfo);tap(152,380,Inventory);tap(233,381,Shop);
    assert(ui.drawingSkills && ui.grade==2 && !s.tokens);
    tap(233,381,Bag);tap(233,108,Inventory);tap(233,381,Bag);
    tap(123,193,Book);tap(292,54,SkillBook);tap(233,218,SkillBook);
    for (unsigned i=0;i<moveCount;i++) s.discover(i);
    unsigned visited=0;
    for (unsigned grade=0;grade<3;grade++) {
        tap(121+112*grade,115,SkillBook);
        assert(!ui.sheet && ui.grade==grade);
        for (unsigned j=0;j<ui.sheets();j++) {
            for (unsigned row=0;row<4;row++) {
                auto m=ui.skillId(j*4+row);
                if (m==emptyMove) break;
                assert(moves[m].tier==grade && !(visited&(1u<<m)));
                visited|=1u<<m;
                tap(233,170+48*row,SkillInfo);assert(ui.detailId==m);
                tap(233,381,SkillBook);assert(ui.sheet==j && ui.grade==grade);
            }
            tap(338,381,SkillBook);
        }
    }
    swipe(HatBook);swipe(Book);swipe(SkillBook);
    assert(visited==(1ULL<<moveCount)-1);
    tap(233,381,Bag);tap(233,381,Room);tap(233,150,Stats);tap(110,313,Skills);
    tap(321,247,Inventory);tap(233,381,Skills);
    s.equipped().id[0]=15;
    assert(ui.duel.start(s,r));
    ui.duel.foe.start(s.current(),{{17,emptyMove,emptyMove,emptyMove}});
    ui.open(Arena);
    tap(145,247,Arena);assert(ui.fx.playing);ui.advance(2000);ui.draw(2000,true);
    assert(!strcmp(summary[0],"鼓劲  振奋") && !strcmp(summary[1],"月光壁  护盾"));
    assert(ui.duel.me.buff.left==3 && ui.duel.foe.buff.left==3);
    ui.duel.me.start(s.current(),{{14,emptyMove,emptyMove,emptyMove}});
    s.equipped().id[0]=14;
    tap(145,247,Arena);assert(ui.fx.playing);ui.advance(2000);ui.draw(2000,true);
    char hit[36];
    snprintf(hit,sizeof(hit),"毒刺球 -%u",ui.duel.dealt-ui.duel.foe.poisoned);
    assert(ui.duel.foe.poisoned && !strcmp(summary[0],hit));
    puts("PASS rename, gender, swipes, 72 pets, focus, lottery, inventory return, dex tiers, details and battle messages");
}
