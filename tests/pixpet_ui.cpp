// python scripts/pixpet_table.py && c++ -std=c++17 -I.pio/host -Itests/host tests/pixpet_ui.cpp -o pet-ui
#include "../lib/pixpet/ui.hpp"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>

using namespace pixpet;
static Interface ui;
static char title[80];
static char summary[2][48];
static int eggScale,skillScale;
void desk::label(int x,int y,const char *word,uint16_t,int scale) {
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
int main() {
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
            swipe(SkillBook);
        }
    }
    assert(visited==(1ULL<<moveCount)-1);
    tap(233,381,Bag);tap(233,381,Room);tap(233,150,Stats);tap(110,313,Skills);
    tap(321,247,Inventory);tap(233,381,Skills);
    s.equipped().id[0]=15;
    assert(ui.duel.start(s,r));
    ui.duel.foe.start(s.current(),{{17,emptyMove,emptyMove,emptyMove}});
    ui.open(Arena);
    tap(145,247,Arena);
    assert(!strcmp(summary[0],"鼓劲  振奋") && !strcmp(summary[1],"月光壁  护盾"));
    assert(ui.duel.me.buff.left==3 && ui.duel.foe.buff.left==3);
    ui.duel.me.start(s.current(),{{14,emptyMove,emptyMove,emptyMove}});
    s.equipped().id[0]=14;
    tap(145,247,Arena);
    char hit[36];
    snprintf(hit,sizeof(hit),"毒刺球 -%u",ui.duel.dealt-ui.duel.foe.poisoned);
    assert(ui.duel.foe.poisoned && !strcmp(summary[0],hit));
    puts("PASS rename, gender, swipes, 72 pets, focus, lottery, inventory return, dex tiers, details and battle messages");
}
