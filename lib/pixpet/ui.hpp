#pragma once
#include "action.hpp"
#include "dining.hpp"
#include <stdio.h>
#include <algorithm>

namespace pixpet {
using desk::Point;
using desk::cx;
using desk::label;
using desk::text;
using desk::near;

struct Button {
    int x,y,w;
    bool hit(Point p) const { return near(p,x,y,w/2,26); }
    void draw(const char *word,uint16_t color=paper,int scale=2) const {
        int left=x-w/2;
        screen.fillRoundRect(left-2,y-26,w+4,56,13,ink);
        screen.fillRoundRect(left,y-24,w,49,11,color);
        label(x,y,word,color==ink?paper:ink,scale);
    }
};

enum Page { Room, Shop, Book, Bank, Timer, Arena, Awards, Drum, Nest, Stats, List, Overflow,
            Confirm, BadgeInfo, Bag, Train, BaseInfo, Skills, Inventory, SkillBook, SkillInfo, Lesson, Pick,
            Battles, PvE, PvP, WildMap, GymList, GymAwards, SwitchPet, Rename,
            Redeem, Feeding, Wardrobe, HatShop, HatBook, Business, City, Plans, Construct, Market, PhotoLink, FestivalShop };
enum Request { ChangeNature, Training, BreedPair, Sell, Replace, UseBook, Learn };
constexpr Button menu[]={{115,337,96},{233,337,102},{351,337,96}};
constexpr Button pocket[]={{123,215,96},{233,215,96},{343,215,96},{123,279,96},{233,279,96},{343,279,96}};
constexpr Button library{233,92,242}, leftTab{174,54,106}, rightTab{292,54,106};
constexpr Button option1{233,191,220}, option2{233,280,220};
constexpr Button slotButtons[]={{145,247,160},{321,247,160},{145,313,160},{321,313,160}};
constexpr Button abilities[]={{110,313,94},{233,313,124},{356,313,94}};
constexpr Button action{314,380,126}, sideBack{152,380,126};
constexpr Button back{233,381,116}, prev{128,381,60}, next{338,381,60};
constexpr Button buyEgg{151,306,140}, hatchEgg{315,306,140};
constexpr Button tabs[]={{121,115,94},{233,115,94},{345,115,94}};
constexpr Button stepPay{337,154,86}, timePay{337,253,86};
constexpr Button clockButton{233,301,142}, minusTime{105,301,70}, plusTime{361,301,70};
constexpr Button natureButton{145,382,124}, closeStats{311,382,124};
constexpr Button switchButton{309,380,148}, statsBack{152,380,116};
constexpr Button keyPrev{117,91,56}, keyNext{349,91,56};
constexpr Button keyboard{123,319,92}, clearName{233,319,92}, eraseName{343,319,92};
constexpr Button no{154,320,132}, yes{312,320,132};
constexpr uint16_t tierColor[]={mint,sky,lilac};
// Draw the symbols directly so the two font backends give identical results.
inline void gender(int x,int y,bool female) {
    const uint16_t color=female?0xF274:0x197D;
    int u=x-(female?0:3),v=y+(female?-4:3);
    for (int r=5;r<=7;r++) screen.drawCircle(u,v,r,color);
    if (female) {
        screen.fillRect(x-1,y+2,3,10,color);
        screen.fillRect(x-5,y+6,11,3,color);
    } else {
        for (int i=1;i<=9;i++) screen.fillRect(x+i-1,y-i-1,3,3,color);
        screen.fillRect(x+2,y-10,9,3,color);
        screen.fillRect(x+8,y-10,3,9,color);
    }
}

struct Interface {
    Save state;
    Focus clock;
    Duel duel;
    Page page=Room;
    unsigned sheet=0,grade=0,group=0,chosen=0,male=stock,female=stock;
    Rhythm rhythm;
    uint64_t lastCopper=0;
    enum SortBy { Level,Quality,Kind,Total };
    SortBy sortBy=Kind;
    bool descending=false;
    static constexpr Button sortKey{177,88,148},sortDirection{307,88,92};
    uint16_t order[allKinds*stock]{};
    unsigned ordered=0;
    unsigned sortValue(unsigned index) const {
        auto id=index/stock;
        auto &a=state.pets[id][index%stock];
        switch (sortBy) {
            case Level:return a.level;
            case Quality:return kinds[id].tier;
            case Total:return a.total();
            default:return id;
        }
    }
    void sortPets(bool locate) {
        ordered=sheet=0;
        for (unsigned id=0;id<allKinds;id++)
            for (unsigned j=0;j<state.count[id];j++) order[ordered++]=petSlot(id,j);
        std::sort(order,order+ordered,[this](unsigned a,unsigned b) {
            auto x=sortValue(a),y=sortValue(b);
            return x==y?a<b:descending?x>y:x<y;
        });
        if (locate) for (unsigned i=0;i<ordered;i++) if (order[i]==state.index()) {sheet=i/stock;break;}
    }
    uint32_t messageAt=0,entered=0;
    bool drawingSkills=false,pickFemale=false,animating=false;
    unsigned learnSlot=0,detailId=0;
    Page parent=Skills,inventoryFrom=Bag;
    Nickname draft;
    unsigned keyMode=0;
    Point dragStart{};
    bool swiped=false;
    const char *message=nullptr;
    Request request=ChangeNature;
    void show(const char *s,uint32_t now) { message=s; messageAt=now; }
    void open(Page dest) {
        page=dest;
        if (dest==Market) {marketTab=0;marketDay=Dining::calendar();}
        if (dest==HatShop) chosen=hatCount;
        if (dest==Redeem) {code=digits=0;reward=nullptr;}
        if (dest==Room) {dining.phase=Dining::Idle;fx.playing=false;}
        sheet=0;
        message=nullptr;
        if (dest==Room && state.pending!=species) page=Overflow;
        if (page==Overflow) group=state.pending;
        if (dest==Room && state.learning<moveCount) page=Lesson;
        if (page==Shop) drawingSkills=false;
        if (page==SwitchPet) sortPets(true);
        if (page==Rename) {
            keyMode=0;
            draft=state.names[state.active][state.slot];
        }
        if (page==Nest) {
            group=state.active; male=female=stock;
            for (unsigned i=0;i<state.count[group];i++) {
                unsigned &place=state.pets[group][i].female?female:male;
                if (place==stock || i==state.slot) place=i;
            }
        }
    }
    void inventory(Page source) {
        inventoryFrom=source;
        open(Inventory);
    }
    bool usingBook() const {return inventoryFrom==Skills;}
    static Button keyButton(int i) {return {83+60*(i%6),145+57*(i/6),52};}
    unsigned keyCode(unsigned i) const {
        unsigned n=sheet*18+i;
        if (!keyMode) return 128+n;
        return n<26?(keyMode==1?'A':'a')+n:'0'+n-26;
    }
    bool candidate(unsigned i,unsigned &id,unsigned &slot) const {
        unsigned n=sheet*stock+i;
        if (n>=ordered) return false;
        id=order[n]/stock;
        slot=order[n]%stock;
        return true;
    }
    int skillY(unsigned row) const {return page==SkillBook?170+48*row:130+58*row;}
    bool listed(unsigned i) const {
        return page==SkillBook?moves[i].tier==grade:state.inventory[i]!=0;
    }
    void ask(Request action,unsigned index=0) {
        request=action; chosen=index; page=Confirm; message=nullptr;
    }
    unsigned bookId(unsigned index) const {
        for (unsigned i=0;i<allKinds;i++) if (!privatePet(i) && kinds[i].tier==grade && index--==0) return i;
        return allKinds; // An empty cell must not alias the first private ID.
    }
    unsigned skillId(unsigned index) const {
        for (unsigned i=0;i<moveCount;i++)
            if (listed(i) && index--==0) return i;
        return emptyMove;
    }
    unsigned sheets() const {
        unsigned n=0;
        if (page==Market) return (stockSize()+3)/4;
        if (page==Wardrobe) {
            for (unsigned i=hatCount;i<totalHats;i++) if (state.owns(i)) ++n;
            return 1+(n+3)/4;
        }
        if (page==Rename) return keyMode?2:nameCharCount/18;
        if (page==SwitchPet) return ordered?(ordered+stock-1)/stock:1;
        if (page==SkillBook || page==Inventory) {for (unsigned i=0;i<moveCount;i++) if (listed(i)) ++n;}
        else if (page==Awards) n=badgeCount;
        else for (unsigned i=0;i<allKinds;i++) if (!privatePet(i) && kinds[i].tier==grade) ++n;
        return n?(n+3)/4:1;
    }
    void turn(bool forward) {
        unsigned n=sheets();
        sheet=(sheet+(forward?1:n-1))%n;
        message=nullptr;
    }
    bool drag(Point from,Point to,bool first,uint32_t now=0) {
        if (first) {dragStart=from;swiped=false;}
        int dx=to.x-dragStart.x,dy=to.y-dragStart.y;
        if (swiped || abs(dx)<56 || abs(dx)*2<abs(dy)*3) return false;
        swiped=true;
        constexpr Page panels[]={Stats,Skills,BaseInfo,Train};
        for (unsigned i=0;i<4;i++) if (page==panels[i]) {
            open(panels[(i+(dx<0?1:3))%4]);return true;
        }
        if (dex()) {changeCategory(dx<0);return true;}
        if (page==Feeding && dining.phase==Dining::Select) {dining.select(state.care,dx<0,now);return true;}
        if (page==Market || page==Wardrobe) {turn(dx<0);return true;}
        if (page==FestivalShop) {cycleEvent(dx<0);return true;}
        if (page==SwitchPet || page==Inventory ||
            page==Awards || page==Rename) {turn(dx<0);return true;}
        if (page==Shop) {drawingSkills=dx<0;return true;}
        return false;
    }
    Point cell(unsigned id) const {
        return {id%2?316:150,page==Book?(id%4<2?193:291):(id%4<2?144:274)};
    }
    static Point position(unsigned i) {return {i%2?320:146,151+int(i/2)*70};}
    static Point gymCell(unsigned i) {return {125+108*int(i%3),120+62*int(i/3)};}
    bool confirm(Point p,uint32_t now,Random &rng) {
        if (!no.hit(p) && !yes.hit(p)) return false;
        page=request==BreedPair?Nest:request==Sell||request==Replace?Overflow:
             request==UseBook?SkillInfo:request==Learn?Lesson:Train;
        if (no.hit(p)) return false;
        bool ok=false;
        switch (request) {
            case UseBook:
                ok=state.equip(learnSlot,detailId);
                if (ok) open(Skills);
                break;
            case Learn:
                ok=state.finishLesson(chosen);
                if (ok) open(Stats);
                break;
            case ChangeNature: ok=state.reroll(rng); break;
            case Training: ok=state.train(chosen); break;
            case BreedPair:
                ok=state.breed(group,male,female,rng);
                if (ok) open(Stats);
                break;
            case Sell:
            case Replace:
                ok=state.resolve(request==Sell?stock:chosen);
                if (ok) open(Room);
                break;
        }
        if (!ok) show(request==Training?"余额不足或已满":request==ChangeNature?"代币不足":"余额空间不足",now);
        else show(request==BreedPair?(state.current().shiny?"闪光诞生":"培育成功"):"操作成功",now);
        return ok;
    }
    static constexpr Button wardrobe{233,151,242},codeButton{233,325,202},feed{373,206,92};
    static constexpr Button marketButton{378,211,94},cameraButton{88,211,94};
    static constexpr Button marketTabs[]={{126,91,96},{233,91,96},{340,91,96}};
    unsigned marketTab=0;
    FestivalDay marketDay{};
    static constexpr Button categoryPrev{154,54,58},categoryNext{312,54,58};
    static Button keyDigit(int i) {return {133+i%3*100,139+i/3*57,90};}
    static Button lotButton(int i) {return {146+i%2*174,137+i/2*84,160};}
    static Button buildButton(int i) {return {146+i%2*174,115+i/2*62,160};}
    bool dex() const {return page==Book || page==SkillBook || page==HatBook;}
    void changeCategory(bool forward) {
        Page pages[]={Book,SkillBook,HatBook};
        int current=page==Book?0:page==SkillBook?1:2;
        open(pages[(current+(forward?1:2))%3]);
    }
    void dexHeading() const {
        categoryPrev.draw("<");categoryNext.draw(">");
        label(cx,54,page==Book?"宠物":page==SkillBook?"技能":"装饰",ink);
        grades();
    }
    Dining dining;
    Action fx;
    bool sensor=false;
    uint32_t code=0;
    unsigned digits=0,lot=0,building=0;
    const Gift *reward=nullptr;
    bool advance(uint32_t now) {
        if (page==Arena && fx.playing && fx.done(duel,now)) {
            fx.playing=false;
            if (state.learning!=emptyMove) open(Lesson);
        }
        if (page!=Feeding) return false;
        bool result=dining.tick(state,now);
        if (dining.phase==Dining::Idle) open(Room);
        return result;
    }
    bool redeemTap(Point p,uint32_t now,Random &rng) {
        if (back.hit(p)) {open(Bank);return false;}
        if (reward) return false;
        message=nullptr;
        for (int i=0;i<12;i++) if (keyDigit(i).hit(p)) {
            if (i==9) {if (digits) {--digits;code/=10;}}
            else if (i==11) {
                if (digits!=6) {show("请输入六位数字",now);return false;}
                auto result=state.redeem(code,rng,reward);
                if (result==Claim::Success) return true;
                show(result==Claim::WalletFull?"余额空间不足":result==Claim::Used?"已领取":result==Claim::Full?"背包或伙伴已满":"兑换码无效",now);
                code=digits=0;
            } else if (digits<6) {code=code*10+(i==10?0:i+1);++digits;}
            return false;
        }
        return false;
    }
    void redeemPage() const {
        char line[64];
        if (reward) {
            heading("兑换成功");
            if (reward->pet<allKinds) {
                pet(cx,170,8);
                snprintf(line,sizeof(line),"%s 已出战",kinds[reward->pet].name);
                label(cx,275,line,ink);
            } else beads(star,9,cx,178,12,dogs[0]);
            if (reward==&repeatGold) {
                label(cx,275,"金币 +1",ink);
                balance(315);
            }
            if (reward->qty) {
                snprintf(line,sizeof(line),"%s 技能书 x%u",moves[reward->book].name,reward->qty);
                label(cx,313,line,ink,1);
            }
            return;
        }
        heading("输入兑换码");
        unsigned n=code;
        for (int i=5;i>=0;--i) {
            line[i]=i<int(digits)?'0'+n%10:'-';
            if (i<int(digits)) n/=10;
        }
        line[6]=0;text(cx,88,line,4,ink);
        for (int i=0;i<12;i++) {
            snprintf(line,sizeof(line),"%d",i==10?0:i+1);
            keyDigit(i).draw(i==9?"删除":i==11?"领取":line,i==9?0xFCD1:i==11?mint:paper);
        }
    }
    struct Listing {
        bool dress=false;
        unsigned id=foodCount;
        const Offer &offer() const {return dress?outfits[id]:menuFood[id];}
    };
    unsigned listings(Listing *found=nullptr,unsigned index=0) const {
        unsigned count=0;
        auto add=[&](bool dress,unsigned id) {
            const auto &o=dress?outfits[id]:menuFood[id];
            if (!o.name || !marketDay.open(o.event)) return;
            if (found && count==index) {found->dress=dress;found->id=id;}
            ++count;
        };
        if (!marketTab) {
            for (unsigned i=0;i<=photoId;i++) add(false,i);
        } else {
            unsigned start=marketTab==1?4:7,end=marketTab==1?7:foodCount;
            for (unsigned i=start;i<end;i++) {add(false,i);if (marketTab==1) add(true,i-4);}
        }
        return count;
    }
    unsigned stockSize() const {unsigned n=listings();return n?n:1;}
    bool feedTap(Point p,uint32_t now,Random &rng) {
        if (dining.phase!=Dining::Select) return false;
        if (sideBack.hit(p)) {dining.at=now;dining.phase=Dining::Exiting;}
        else if (cameraButton.hit(p)) open(PhotoLink);
        else if (marketButton.hit(p)) open(Market);
        else if (action.hit(p)) {
            if (state.fullness()>=100) {show("已经吃饱啦",now);return false;}
            if (state.care.have(dining.food)) return dining.eat(state,now,rng,sensor);
            open(Market);
            if (dining.food>photoId) marketTab=menuFood[dining.food].event?2:1;
        } else if (near(p,128,305,48,28) || near(p,338,305,48,28)) dining.select(state.care,p.x>cx,now);
        return false;
    }
    static int rowY(unsigned i) {return 170+50*i;}
    bool marketTap(Point p,uint32_t now) {
        if (back.hit(p)) {open(Feeding);return false;}
        if (prev.hit(p) || next.hit(p)) {turn(next.hit(p));return false;}
        for (unsigned i=0;i<3;i++) if (marketTabs[i].hit(p)) {marketTab=i;sheet=0;return false;}
        for (unsigned i=0;i<4;i++) if (near(p,cx,rowY(i),155,23)) {
            Listing item;
            if (listings(&item,sheet*4+i)<=sheet*4+i) break;
            auto result=state.purchase(item.dress,item.id,Dining::calendar());
            switch (result) {
                case Purchase::Ok:
                    if (item.dress) {
                        state.wear(hatCount+item.id);show("已兑换并佩戴",now);
                    } else {
                        dining.food=item.id;dining.changed=now;open(Feeding);show("食物已入包",now);
                    }
                    return true;
                case Purchase::NoPhoto:open(PhotoLink);break;
                case Purchase::Full:show("库存已满",now);break;
                case Purchase::Locked:show("好感等级不足",now);break;
                case Purchase::Closed:show("活动已结束",now);break;
                case Purchase::Owned:show("已拥有  去装饰佩戴",now);break;
                default:show("代币不足",now);break;
            }
            break;
        }
        return false;
    }
    void marketPage() const {
        char line[86];
        balance(43);
        const char *categories[]={"日常","好感","节日"};
        for (unsigned i=0;i<3;i++) marketTabs[i].draw(categories[i],marketTab==i?honey:paper,1);
        if (marketTab==2) snprintf(line,sizeof(line),"装饰请到背包抽奖    %u/%u",sheet+1,sheets());
        else snprintf(line,sizeof(line),"好感 Lv.%u    点商品兑换    %u/%u",state.bond().level,sheet+1,sheets());
        label(cx,132,line,ink,1);
        if (!listings()) {
            if (marketDay.next==festivalCount) label(cx,219,"请先在设置校准日期",ink,1);
            else {
                label(cx,207,"当前没有节日活动",ink,1);
                snprintf(line,sizeof(line),"下次  %s  %d月%d日",festivalNames[marketDay.next],marketDay.month,marketDay.day);
                label(cx,250,line,muted,1);
            }
        }
        for (unsigned i=0;i<4;i++) {
            Listing item;
            if (listings(&item,sheet*4+i)<=sheet*4+i) break;
            auto &o=item.offer();int y=rowY(i);
            bool owns=item.dress && state.owns(hatCount+item.id);
            bool locked=o.level>state.bond().level;
            panel(cx,y,310,45,owns?mint:locked?0xDEFB:paper);
            if (item.dress) motif(o,105,y,36);
            else drawMeal(item.id,105,y,32);
            label(195,y-10,o.name,ink,1);
            if (item.dress) snprintf(line,sizeof(line),"%s 装扮",o.event?festivalNames[o.event-1]:"好感");
            else snprintf(line,sizeof(line),"%s x%u 饱食+%u",o.event?festivalNames[o.event-1]:"",o.pack,o.gain);
            label(195,y+10,line,muted,1);
            if (owns) snprintf(line,sizeof(line),"已拥有");
            else if (locked) snprintf(line,sizeof(line),"Lv.%u 解锁",o.level);
            else if (!item.dress && item.id==photoId && !photo.ready) snprintf(line,sizeof(line),"先拍照");
            else snprintf(line,sizeof(line),"%u 铜",o.price);
            label(325,y,line,ink,1);
        }
        if (sheets()>1) {prev.draw("<");next.draw(">");}
    }
    unsigned wardrobeItem(unsigned pos) const {
        if (!sheet) return pos;
        unsigned skip=(sheet-1)*4+pos;
        for (unsigned i=hatCount;i<totalHats;i++) if (state.owns(i) && skip--==0) return i;
        return totalHats;
    }
    bool hatsTap(Point p,uint32_t now,Random &rng) {
        if (back.hit(p)) {open(page==HatShop?Wardrobe:Bag);return false;}
        if (page==Wardrobe) {
            if (prev.hit(p) || next.hit(p)) {turn(next.hit(p));return false;}
            if (sheet) {
                for (unsigned i=0;i<4;i++)
                    if (near(p,cx,rowY(i),155,23)) return state.wear(wardrobeItem(i));
            } else if (near(p,cx,319,111,25)) open(HatShop);
            else for (unsigned i=0;i<hatCount;i++) {
                if (!near(p,121+112*(i%3),174+79*(i/3),50,36) || !state.accessories[i]) continue;
                if (state.wear(i)) return true;
                show("先孵化伙伴",now);
            }
        } else {
            for (unsigned i=0;i<3;i++) if (tabs[i].hit(p)) {grade=i;chosen=hatCount;return false;}
            if (buyEgg.hit(p)) {
                unsigned item=state.drawHat(grade,rng);
                if (item<hatCount) {chosen=item;return true;}
                show(state.tokens<prices[grade]?"代币不足":"背包已满",now);
            } else if (hatchEgg.hit(p)) open(Wardrobe);
        }
        return false;
    }
    void wardrobePage() const {
        char line[64];
        if (page==HatShop) {
            heading("装饰抽奖");grades();balance(158);
            unsigned item=chosen<hatCount?chosen:2*grade;
            accessory(137,222,8,item+1);
            snprintf(line,sizeof(line),"%s  %s  %s",chosen<hatCount?"获得":"示例",tiers[item/2],hats[item]);
            label(295,185,line,ink,1);
            label(295,217,grade==0?"100 铜":grade==1?"100 银":"10 金",ink);
            snprintf(line,sizeof(line),"普 %u%%  稀 %u%%  史 %u%%",odds[grade][0],odds[grade][1],odds[grade][2]);
            label(295,249,line,muted,1);
            buyEgg.draw("抽一次",honey);hatchEgg.draw("背包",mint);
            return;
        }
        if (page==HatBook) dexHeading();
        else {
            label(cx,33,"我的装饰",ink);
            if (state.has(state.active)) pet(cx,91,4);
            label(115,102,"点选佩戴",muted,1);label(351,102,"再点卸下",muted,1);
        }
        if (page==Wardrobe && sheets()>1) {
            prev.draw("<");next.draw(">");
            snprintf(line,sizeof(line),"%u/%u",sheet+1,sheets());label(332,57,line,ink,1);
            if (sheet) {
                for (unsigned i=0;i<4;i++) {
                    auto id=wardrobeItem(i);if (id==totalHats) break;
                    int y=rowY(i);
                    const auto &o=outfits[id-hatCount];
                    panel(cx,y,310,45,state.hat()==id+1?mint:paper);
                    accessory(110,y,4,id+1);
                    label(217,y,o.name,ink,1);
                    label(334,y,o.event?festivalNames[o.event-1]:"好感",muted,1);
                }
                return;
            }
        }
        for (unsigned i=0;i<hatCount;i++) {
            if (page==HatBook && i/2!=grade) continue;
            int x=page==HatBook?146+174*(i%2):121+112*(i%3);
            int y=page==HatBook?234:174+79*(i/3);
            bool have=state.accessories[i];
            bool selected=state.has(state.active) && state.hat()==i+1;
            panel(x,y,page==HatBook?149:103,page==HatBook?149:72,selected?mint:have?paper:0xDEFB);
            if (have || page==HatBook) accessory(x,y-(page==HatBook?17:12),page==HatBook?9:5,i+1);
            else text(x,y-10,"?",2,muted);
            if (have) snprintf(line,sizeof(line),"%s x%u",hats[i],state.accessories[i]);
            else snprintf(line,sizeof(line),"%s",page==HatBook?hats[i]:"未获得");
            label(x,y+(page==HatBook?49:21),line,have?ink:muted,1);
        }
        if (page==Wardrobe) Button{233,319,222}.draw("装饰抽奖",honey);
        else label(cx,335,"左右滑动切换图鉴",muted,1);
    }
    bool businessTap(Point p,uint32_t now) {
        auto &town=state.town;
        if (page==Business) {
            if (option1.hit(p)) {
                if (!state.has(state.active)) show("先孵化伙伴",now);
                else {open(Drum);entered=now;rhythm.line=nullptr;}
            } else if (option2.hit(p) && state.knocks>=unlockAt) open(City);
            else if (back.hit(p)) open(Room);
        } else if (page==City) {
            if (back.hit(p)) open(Business);
            else for (unsigned i=0;i<lots;i++) {
                auto b=lotButton(i);
                if (!near(p,b.x,b.y,80,38)) continue;
                lot=i;unsigned id=town.type[i];
                if (!id) {building=1;open(Construct);}
                else if (town.work[i] || (buildings[id].period && p.x<b.x+41)) {
                    bool busy=town.work[i];
                    bool done=state.produce(i,0,true);
                    if (done) show(busy?"施工完成":"产出到账",now);
                    return true;
                } else open(Plans);
                break;
            }
        } else if (page==Plans) {
            if (back.hit(p)) open(City);
            else for (unsigned i=2;i<buildingCount;i++) if (buildButton(i-2).hit(p)) {
                if (town.nextLevel(lot,i)>maxBuildingLevel) show("已满级",now);
                else {building=i;open(Construct);}
                break;
            }
        } else {
            if (no.hit(p)) open(building==1?City:Plans);
            else if (yes.hit(p)) {
                if (!town.build(lot,building,state.tokens)) show("代币不足",now);
                else {open(City);return true;}
            }
        }
        return false;
    }
    void businessPage() const {
        auto &town=state.town;
        char line[96];
        if (page==Business) {
            bool ready=state.knocks>=unlockAt;
            heading("经营");balance();
            snprintf(line,sizeof(line),"木鱼 %u / %u 次",unsigned(state.knocks),unlockAt);
            label(cx,128,line,muted,1);
            option1.draw("打工仔",mint);option2.draw("老板",ready?honey:0xCE59);
            if (!ready) {
                screen.drawCircle(166,276,8,muted);
                screen.fillRoundRect(155,276,22,15,3,muted);
                snprintf(line,sizeof(line),"累计敲满 %u 次解锁",unlockAt);
                label(cx,333,line,muted,1);
            }
        } else if (page==City) {
            auto daily=state.income(town.daily());
            label(cx,31,daily>=freedomDaily?"财富自由":"小城",ink);
            balance(59);
            snprintf(line,sizeof(line),"日产 %llu 铜  %s %u%%",(unsigned long long)daily,state.mood(),state.rate());
            label(cx,82,line,muted,1);
            for (unsigned i=0;i<lots;i++) {
                auto b=lotButton(i);
                auto id=town.type[i];auto &v=buildings[id];
                int x=b.x,y=b.y;
                bool busy=town.work[i];
                panel(x,y,160,76,busy?0xFEB2:!id?0xDEFB:v.axis?lilac:v.period?mint:paper);
                if (id<2) {
                    label(x,y-12,v.name,ink,1);
                    if (id) snprintf(line,sizeof(line),"点我建造");
                    else snprintf(line,sizeof(line),"%u 铜",town.price(i));
                    label(x,y+12,line,ink,1);
                    continue;
                }
                plotIcon(x-59,y-15,id);
                snprintf(line,sizeof(line),"%s L%u",v.name,town.level[i]+busy);
                label(x-3,y-19,line,ink,1);
                if (busy || v.period) {
                    unsigned left=busy?town.work[i]:v.period-town.seconds[i];
                    unsigned duration=busy?v.stages[town.level[i]].seconds:v.period;
                    if (busy) snprintf(line,sizeof(line),"%s中",town.level[i]?"升级":"建造");
                    else snprintf(line,sizeof(line),"+%u 铜",unsigned(state.income(town.stage(i).output)));
                    label(x-4,y,line,ink,1);
                    snprintf(line,sizeof(line),"%02u:%02u:%02u",left/3600,left/60%60,left%60);
                    label(x-17,y+18,line,ink,1);
                    screen.fillRect(x-65,y+29,96,4,paper);
                    if (left<duration) screen.fillRect(x-65,y+29,uint64_t(duration-left)*96/duration,4,lake);
                } else {
                    snprintf(line,sizeof(line),"战斗 +%u%%",town.stage(i).bonus);
                    label(x-12,y+13,line,ink,1);
                }
                screen.fillRect(x+41,y-26,2,52,paper);
                if (busy) label(x+60,y,"快进",ink,1);
                else {label(x+60,y-10,"升级",ink,1);label(x+60,y+10,"改建",ink,1);}
            }
        } else if (page==Plans) {
            heading("升级或建造");balance(73);
            for (unsigned i=2;i<buildingCount;i++) {
                auto b=buildButton(i-2);auto &v=buildings[i];
                unsigned target=town.nextLevel(lot,i);
                panel(b.x,b.y,158,55,target>1?honey:v.axis?lilac:mint);
                plotIcon(b.x-56,b.y,i);
                snprintf(line,sizeof(line),"%s %s",target>1?"升级":v.tier,v.name);
                label(b.x+15,b.y-11,line,ink,1);
                if (target>maxBuildingLevel) snprintf(line,sizeof(line),"已满级");
                else snprintf(line,sizeof(line),"%u 铜",v.stages[target-1].fee);
                label(b.x+15,b.y+11,line,ink,1);
            }
        } else {
            auto &v=buildings[building];
            auto target=town.nextLevel(lot,building);
            auto &plan=v.stages[target-1];
            heading(building==1?"购地确认":target>1?"升级确认":"建造确认");balance(85);
            if (building==1) {
                snprintf(line,sizeof(line),"地块 %u   %u 铜",lot+1,town.price(lot));
                label(cx,161,line,ink);
                label(cx,229,"购地后可建造",muted,1);
            } else {
                plotIcon(130,139,building,6);
                snprintf(line,sizeof(line),"%s L%u",v.name,target);
                label(261,136,line,ink);
                snprintf(line,sizeof(line),"费用 %u 铜    工期 %u 秒",plan.fee,plan.seconds);
                label(cx,185,line,ink,1);
                if (v.period) snprintf(line,sizeof(line),"每 %u 小时 +%u 铜",v.period/3600,unsigned(state.income(plan.output)));
                else snprintf(line,sizeof(line),"战斗%s +%u%%",attributes[v.axis],plan.bonus);
                label(cx,219,line,0x136C,1);
                if (target>1) {
                    if (v.period) snprintf(line,sizeof(line),"原产出 %u 铜   升级期间暂停生产",unsigned(state.income(town.stage(lot).output)));
                    else snprintf(line,sizeof(line),"原加成 +%u%%   完工后提升",town.stage(lot).bonus);
                    label(cx,255,line,ink,1);
                } else if (town.type[lot]>1) label(cx,255,"覆盖原建筑和进度   不退款",0xA165,1);
            }
            no.draw("取消");yes.draw("确认",honey);
        }
    }

    static constexpr Button shopTabs[]={{143,54,78},{233,54,78},{323,54,78}};
    static constexpr Button eventLeft{112,128,60}, eventRight{354,128,60}, drawEvent{233,318,218};
    unsigned poolEvent=0;
    bool dressMode=false;
    static constexpr Button petPool{188,136,80},outfitPool{278,136,80};
    void cycleEvent(bool forward) {
        auto day=Dining::calendar();
        for (unsigned n=0;n<festivalCount;n++) {
            poolEvent=forward?poolEvent%festivalCount+1:(poolEvent?poolEvent-1:0);
            if (!poolEvent) poolEvent=festivalCount;
            if (day.open(poolEvent)) return;
        }
        poolEvent=0;
    }
    void shopHeader() const {
        shopTabs[0].draw("蛋铺",page==Shop && !drawingSkills?honey:paper);
        shopTabs[1].draw("节日",page==FestivalShop?mint:paper);
        shopTabs[2].draw("技能",page==Shop && drawingSkills?lilac:paper);
    }
    void festivalPage() const {
        shopHeader();
        auto day=Dining::calendar();
        char line[84];
        if (!poolEvent || !day.open(poolEvent)) {
            label(cx,171,"节日限定池",ink);
            if (day.next==festivalCount) label(cx,235,"请先在设置校准日期",ink,1);
            else {
                snprintf(line,sizeof(line),"%s  %d月%d日",festivalNames[day.next],day.month,day.day);
                label(cx,220,line,ink,1);
                if (day.active) snprintf(line,sizeof(line),"点击节日刷新");
                else snprintf(line,sizeof(line),"再过 %u 天开放",day.left>eventLead?day.left-eventLead:0);
                label(cx,259,line,muted,1);
            }
            return;
        }
        snprintf(line,sizeof(line),"%s   余额 %llu 铜",festivalNames[poolEvent-1],(unsigned long long)state.tokens);
        label(cx,96,line,ink,1);
        petPool.draw("宠物池",dressMode?paper:mint,1);
        outfitPool.draw("装饰池",dressMode?lilac:paper,1);
        if (day.active&(day.active-1)) {eventLeft.draw("<");eventRight.draw(">");}
        if (dressMode) {
            uint8_t ids[6];
            unsigned n=state.dressPool(poolEvent,ids,false),left=0;
            for (unsigned i=0;i<n;i++) {
                auto id=ids[i];
                bool owned=state.owns(hatCount+id);
                if (!owned) ++left;
                int x=142+182*(i%2),y=188+39*(i/2);
                panel(x,y,176,34,owned?mint:paper);
                motif(outfits[id],x-67,y,27);
                label(x+14,y,outfits[id].name,ink,1);
            }
            if (left) snprintf(line,sizeof(line),"未收集 %u 款  抽 %u 铜",left,dressPrice);
            else snprintf(line,sizeof(line),"本期装饰已集齐");
            drawEvent.draw(line,left?honey:mint,1);
            return;
        }
        auto &pool=festivalPools[poolEvent-1];
        for (unsigned i=0;i<pool.count;i++) {
            unsigned id=pool.ids[i];
            int x=cx+(2*int(i)-pool.count+1)*50;
            panel(x,226,94,110,tierColor[kinds[id].tier]);
            dog(x,202,3,id);
            label(x,242,kinds[id].name,ink,1);
            snprintf(line,sizeof(line),"%s %u%%",tiers[kinds[id].tier],chance(id));
            label(x,264,line,ink,1);
        }
        snprintf(line,sizeof(line),"限定抽一次   %u 铜",festivalPrice);
        drawEvent.draw(line,honey,1);
    }
    bool tap(Point p,uint32_t now,uint32_t seed) {
        Random rng(seed);
        if (page==Arena && fx.playing) return false;
        if (page==Redeem) return redeemTap(p,now,rng);
        if (page==Feeding) return feedTap(p,now,rng);
        if (page==Wardrobe || page==HatShop) return hatsTap(p,now,rng);
        if (page==Market) return marketTap(p,now);
        if (page==Shop || page==FestivalShop) {
            for (unsigned i=0;i<3;i++) if (shopTabs[i].hit(p)) {
                open(i==1?FestivalShop:Shop);drawingSkills=i==2;
                if (i==1) {poolEvent=0;dressMode=false;cycleEvent(true);}
                return false;
            }
            if (page==FestivalShop) {
                if (back.hit(p)) open(Bag);
                else if (petPool.hit(p) || outfitPool.hit(p)) dressMode=outfitPool.hit(p);
                else if (eventLeft.hit(p) || eventRight.hit(p)) cycleEvent(eventRight.hit(p));
                else if (poolEvent && drawEvent.hit(p)) {
                    if (dressMode) {
                        unsigned id=0;
                        auto result=state.drawDress(poolEvent,Dining::calendar(),rng,id);
                        if (result==Purchase::Ok) {show(outfits[id].name,now);return true;}
                        show(result==Purchase::Owned?"装饰已集齐":result==Purchase::Closed?"活动已结束":"代币不足",now);
                        return false;
                    }
                    if (state.festivalDraw(poolEvent,Dining::calendar(),rng)) {
                        open(Room);
                        if (page==Room) show("获得节日伙伴",now);
                        return true;
                    }
                    show(Dining::calendar().open(poolEvent)?"代币不足":"活动已结束",now);
                }
                return false;
            }
        }
        if (page==PhotoLink) {open(Feeding);if (photo.ready) dining.food=photoId;return false;}
        if (page>=Business && page<=Construct) return businessTap(p,now);
        if (page==Confirm) return confirm(p,now,rng);
        if (page==Lesson) {
            if (back.hit(p)) ask(Learn,4);
            else for (int i=0;i<4;i++) if (slotButtons[i].hit(p)) ask(Learn,i);
            return false;
        }
        if (page==Rename) {
            message=nullptr;
            if (sideBack.hit(p)) open(Room);
            else if (action.hit(p)) {
                bool ok=state.rename(draft);
                open(Room);return ok;
            }
            else if (keyPrev.hit(p) || keyNext.hit(p)) turn(keyNext.hit(p));
            else if (keyboard.hit(p)) {keyMode=(keyMode+1)%3;sheet=0;}
            else if (eraseName.hit(p)) draft.erase();
            else if (clearName.hit(p)) draft={};
            else for (unsigned i=0;i<18;i++) if (keyButton(i).hit(p)) {
                if (!draft.append(keyCode(i))) show("最多四个字",now);
                break;
            }
            return false;
        }
        if (page==SwitchPet) {
            if (back.hit(p)) open(Stats);
            else if (sortKey.hit(p)) {sortBy=SortBy((sortBy+1)%4);sortPets(false);}
            else if (sortDirection.hit(p)) {descending=!descending;sortPets(false);}
            else if (prev.hit(p) || next.hit(p)) turn(next.hit(p));
            else for (unsigned i=0;i<stock;i++) {
                auto c=position(i);unsigned id,slot;
                if (near(p,c.x,c.y,81,31) && candidate(i,id,slot) && state.choose(id,slot)) {
                    open(Stats);return true;
                }
            }
            return false;
        }
        if (page==Stats) {
            if (abilities[0].hit(p)) open(Skills);
            else if (abilities[1].hit(p)) open(BaseInfo);
            else if (abilities[2].hit(p)) open(Train);
            else if (switchButton.hit(p)) open(SwitchPet);
            else if (statsBack.hit(p)) open(Room);
            return false;
        }
        if (page==Train) {
            if (natureButton.hit(p)) ask(ChangeNature);
            else if (closeStats.hit(p)) open(Stats);
            else for (int i=0;i<6;i++) if (near(p,cx,163+31*i,163,15)) ask(Training,i);
            return false;
        }
        if (page==Nest) {
            if (sideBack.hit(p)) open(Bag);
            else if (action.hit(p)) {
                if (state.pairable(group,male,female)) ask(BreedPair);
                else show("需要同种异性伙伴",now);
            } else if (near(p,cx,198,166,91)) {
                pickFemale=p.x>cx; open(Pick);
            }
            return false;
        }
        if (page==Overflow || page==List || page==Pick) {
            if (page==Pick && back.hit(p)) {page=Nest;return false;}
            if (page==List && back.hit(p)) {page=Book; return false;}
            if (page==Overflow && back.hit(p)) {ask(Sell); return false;}
            for (unsigned i=0;i<state.count[group];i++) {
                auto c=position(i);
                if (!near(p,c.x,c.y,81,31)) continue;
                if (page==List) {state.choose(group,i); open(Stats); return true;}
                if (page==Overflow) ask(Replace,i);
                else if (state.pets[group][i].female==pickFemale) {
                    (pickFemale?female:male)=i; page=Nest;
                }
                break;
            }
            return false;
        }
        if (page==SkillInfo) {
            if ((parent==SkillBook?back:sideBack).hit(p)) {page=parent; return false;}
            if (action.hit(p) && parent!=SkillBook) {
                if (parent==Skills || parent==Shop) inventory(parent);
                else if (!usingBook()) {
                    if (state.has(state.active)) open(Skills);
                    else show("先孵化伙伴",now);
                }
                else if (state.equipped().has(detailId)) show("已携带该技能",now);
                else ask(UseBook);
            }
            return false;
        }
        if (page==Bank) {
            if (back.hit(p)) open(Bag);
            else if (codeButton.hit(p)) open(Redeem);
            else if (stepPay.hit(p) || timePay.hit(p)) {
                bool focus=timePay.hit(p);
                if (!state.exchangeUnits(focus)) {show("暂无可兑换",now);return false;}
                show(state.exchange(focus)?"兑换成功":"已累计不足一铜",now);
                return true;
            }
            return false;
        }
        if (page!=Room && back.hit(p)) {
            if (page==BadgeInfo) page=Awards;
            else if (page==Skills || page==BaseInfo) open(Stats);
            else if (page==Inventory) {
                open(inventoryFrom);
                if (page==Shop) drawingSkills=true;
            }
            else if (page==Arena) open(duel.match.mode==Match::Gym?GymList:WildMap);
            else if (page==WildMap || page==GymList) open(PvE);
            else if (page==PvE || page==PvP) open(Battles);
            else if (page==Drum) open(Business);
            else if (page==Battles || page==Bag) open(Room);
            else open(Bag);
            return false;
        }
        if ((page==Awards || page==GymAwards) && (leftTab.hit(p) || rightTab.hit(p))) {
            open(leftTab.hit(p)?Awards:GymAwards);return false;
        }
        if (dex() || page==Shop) {
            if (dex() && (categoryPrev.hit(p) || categoryNext.hit(p))) {
                changeCategory(categoryNext.hit(p));return false;
            }
            for (unsigned i=0;i<3;i++) if (tabs[i].hit(p)) {
                grade=i; sheet=0; return false;
            }
        }
        if (page==Book || page==SkillBook || page==Inventory || page==Awards) {
            if (prev.hit(p) || next.hit(p)) {turn(next.hit(p));return false;}
        }
        switch (page) {
            case Room:
                if (state.has(state.active) && near(p,cx,44,108,24)) open(Rename);
                else if (state.has(state.active) && feed.hit(p)) {open(Feeding);dining.enter(now);}
                else if (menu[2].hit(p)) open(Bag);
                else if (menu[0].hit(p) || menu[1].hit(p)) {
                    if (menu[0].hit(p)) open(Battles);
                    else open(Business);
                } else if (near(p,cx,188,124,105)) {grade=0; open(state.has(state.active)?Stats:Shop);}
                break;
            case Bag:
                if (library.hit(p)) inventory(Bag);
                else if (wardrobe.hit(p)) {grade=0;open(Wardrobe);}
                else for (int i=0;i<6;i++) if (pocket[i].hit(p)) {
                    constexpr Page dest[]={Book,Awards,Bank,Nest,Timer,Shop};
                    if (dest[i]==Nest && !state.has(state.active)) show("先孵化伙伴",now);
                    else {grade=0;open(dest[i]);}
                    break;
                }
                break;
            case Drum:
                if (now-entered>=160 && near(p,cx,220,155,87)) {
                    if (state.tokens>=tokenLimit) {show("余额已满",now);return false;}
                    if (!rhythm.tap(now,state.current().nature,rng)) return false;
                    animating=true;
                    auto before=state.tokens;
                    if (!state.knock()) return false;
                    lastCopper=state.tokens-before;
                    if (state.knocks%snackEvery==0 && state.care.qty[0]<255) show("获得草莓",now);
                    return true;
                }
                break;
            case Shop:
                if (drawingSkills) {
                    if (hatchEgg.hit(p)) inventory(Shop);
                    else if (buyEgg.hit(p)) {
                        unsigned m=state.lottery(grade,rng);
                        if (m>=moveCount) show(state.tokens<prices[grade]?"代币不足":"背包已满",now);
                        else {detailId=m;parent=Shop;open(SkillInfo);return true;}
                    }
                    break;
                }
                if (buyEgg.hit(p)) {
                    bool ok=state.buy(grade);
                    show(ok?"买到一枚蛋":state.eggs[grade]>=99?"蛋盒已满":"代币不足",now);
                    return ok;
                }
                if (hatchEgg.hit(p)) {
                    if (!state.hatch(grade,rng)) {show("请先买蛋",now);return false;}
                    open(Room);
                    if (page==Room) show("孵化成功",now);
                    return true;
                }
                break;
            case Book:
            case Awards:
                for (unsigned i=sheet*4;i<sheet*4+4;i++) {
                    auto c=cell(i);
                    if (!near(p,c.x,c.y,76,page==Book?45:60)) continue;
                    if (page==Awards) {
                        if (i<badgeCount) { chosen=i; page=BadgeInfo; }
                    } else {
                        group=bookId(i);
                        if (state.has(group)) page=List;
                        else if (group<allKinds) show(kinds[group].festive?festivalNames[eventOf(group)-1]:"尚未收集",now);
                    }
                    break;
                }
                break;
            case Skills:
                for (int i=0;i<4;i++) if (slotButtons[i].hit(p)) {
                    learnSlot=i; detailId=state.equipped().id[i];
                    if (detailId==emptyMove) inventory(Skills);
                    else {parent=Skills;open(SkillInfo);}
                    break;
                }
                break;
            case Inventory: case SkillBook:
                for (unsigned i=0;i<4;i++) if (near(p,cx,skillY(i),150,page==SkillBook?22:26)) {
                    unsigned m=skillId(sheet*4+i);
                    if (state.known(m)) {detailId=m;parent=page;page=SkillInfo;}
                    break;
                }
                break;
            case Timer:
                if (clockButton.hit(p)) {
                    if (clock.running) {
                        clock.tick(state,now);
                        clock.running=false;
                    } else clock.start(state,now);
                    return true;
                }
                if ((minusTime.hit(p) || plusTime.hit(p)) && !clock.running) {
                    const int n=sizeof(durations);
                    state.duration=(state.duration+n+(plusTime.hit(p)?1:-1))%n;
                    state.remaining=0;
                    return true;
                }
                break;
            case Battles:
                if (option1.hit(p)) {
                    if (state.has(state.active)) open(PvE);
                    else show("先孵化伙伴",now);
                } else if (option2.hit(p)) open(PvP);
                break;
            case PvE:
                if (option1.hit(p)) open(WildMap);
                else if (option2.hit(p)) open(GymList);
                break;
            case WildMap:
                for (unsigned i=0;i<mapCount;i++) {
                    auto c=position(i);
                    if (near(p,c.x,c.y,81,31) && duel.start(state,rng,{Match::Wild,i})) open(Arena);
                }
                break;
            case GymList:
                for (unsigned i=0;i<gymCount;i++) {
                    auto c=gymCell(i);
                    if (!near(p,c.x,c.y,49,28)) continue;
                    if (duel.start(state,rng,{Match::Gym,i})) open(Arena);
                    else show("请先通过前一道馆",now);
                    break;
                }
                break;
            case Arena:
                if (duel.over()) {
                    if (clockButton.hit(p)) duel.start(state,rng,duel.match);
                } else for (int i=0;i<4;i++) if (slotButtons[i].hit(p)) {
                    auto before=state.seen;
                    if (!fx.play(duel,state,i,rng,now)) show("请选择可用技能",now);
                    else {
                        message=nullptr;
                        return before!=state.seen || duel.over();
                    }
                }
                break;
            default: break;
        }
        return false;
    }

    static void panel(int x,int y,int w,int h,uint16_t color) {
        screen.fillRoundRect(x-w/2,y-h/2+3,w,h,14,0xBDB1);
        screen.fillRoundRect(x-w/2,y-h/2,w,h,14,color);
    }
    void background() const {
        if (page!=Feeding && !(page==Room && state.hidden())) {
            screen.fillScreen(0xFF9A);
            for (int y=0;y<422;y+=16) for (int x=0;x<466;x+=16)
                screen.fillRect(x,y,2,2,0xE6D5);
        }
        screen.fillRect(0,416,466,50,ink);
        screen.fillRect(0,412,466,4,0x58C8);
        for (int x=0;x<466;x+=16) screen.fillRect(x,408,8,4,ink);
    }
    void heading(const char *name) const {
        label(cx,46,name,ink);
        sparkle(128,62,8,coral);
        sparkle(338,62,8,lake);
    }

    void balance(int y=77) const {
        char line[56]; auto v=state.tokens;
        snprintf(line,sizeof(line),"%u 金    %u 银    %u 铜",unsigned(v/gold),unsigned(v/silver%1000),unsigned(v%1000));
        label(cx,y,line,ink,1);
    }
    void pet(int x,int y,int scale,bool blink=false) const {
        dog(x,y,scale,state.active,blink,state.current().shiny,state.hat());
    }
    void room(uint32_t now) const {
        if (state.hidden()) dining.draw(state,now);
        char name[13];
        if (state.has(state.active)) {
            heading(state.displayName(name));
            label(320,44,"改名",0x136C,1);
        } else heading("等待孵化");
        balance(74);
        if (state.hidden()) {
            feed.draw("喂食",honey);
            char info[60];
            snprintf(info,sizeof(info),"%s    Lv.%u    好感 Lv.%u",kinds[state.active].name,state.current().level,state.bond().level);
            label(cx,287,info,ink,1);
        } else {
            panel(cx,188,274,192,0xDFFA);
            screen.fillEllipse(cx,240,100,12,0xBF1D);
            for (int i=0;i<4;i++) sparkle(i<2?122+17*i:308+17*(i-2),i%2?125:181,7,i%2?honey:snow);
            int y=174-int(now/380%2)*3;
            if (state.has(state.active)) {
                pet(cx,y,8,now%3600<300);
                feed.draw("喂食",honey);
                char line[64]; auto &a=state.current();
                gender(140,264,a.female);
                snprintf(line,sizeof(line),"%s%s  Lv.%u  %s",a.shiny?"闪光":"",kinds[state.active].name,
                         a.level,traits[a.nature].name);
                label(253,264,line,ink,1);
            } else {shell(cx,y,9);label(cx,264,"新手蛋  点我孵化",ink,1);}
        }
        menu[0].draw("对战",0xFCD1);menu[1].draw("经营",honey);menu[2].draw("背包",mint);
        if (state.has(state.active)) {
            char info[80];
            snprintf(info,sizeof(info),"%s饱食 %u   %s   收益 %u%%",clock.running?"专注中  ":"",state.fullness(),state.mood(),state.rate());
            label(cx,388,info,ink,1);
        } else label(cx,388,clock.running?"专注计时中":"点蛋打开蛋铺",muted,1);
    }
    void renamePage() const {
        char s[48],name[13];
        snprintf(s,sizeof(s),"取名  %u/%u",sheet+1,sheets());
        label(cx,37,s,ink);
        keyPrev.draw("<");keyNext.draw(">");
        label(cx,91,draft.display(name,"点字输入"),draft.code[0]?ink:muted);
        for (unsigned i=0;i<18;i++) {
            char key[4]{};
            Nickname::glyph(keyCode(i),key);
            keyButton(i).draw(key);
        }
        keyboard.draw(keyMode==0?"ABC":keyMode==1?"abc":"中文",sky);
        clearName.draw("清空");eraseName.draw("删除",0xFCD1);
        label(cx,63,draft.code[0]?"最多四个字":"留空恢复品种名",muted,1);
        sideBack.draw("取消",ink);action.draw("保存",mint);
    }
    void switchPets() const {
        label(cx,34,"切换宠物",ink);
        constexpr const char *keys[]={"按等级  >","按品质  >","按种类  >","按种族值  >"};
        sortKey.draw(keys[sortBy],sky,1);
        sortDirection.draw(descending?"降序":"升序",honey,1);
        char s[64],name[13];
        for (unsigned i=0;i<stock;i++) {
            unsigned id,slot;
            if (!candidate(i,id,slot)) break;
            auto c=position(i);
            const auto &a=state.pets[id][slot];
            bool active=id==state.active && slot==state.slot;
            panel(c.x,c.y,162,60,active?mint:paper);
            gender(c.x-60,c.y-11,a.female);
            snprintf(s,sizeof(s),"%s  Lv.%u",state.names[id][slot].display(name,kinds[id].name),a.level);
            label(c.x+11,c.y-11,s,ink,1);
            if (sortBy==Total) snprintf(s,sizeof(s),"%u号  %s种族 %u",slot+1,a.shiny?"闪光":"",a.total());
            else snprintf(s,sizeof(s),"%u号 %s %s",slot+1,sortBy==Quality?tiers[kinds[id].tier]:
                          name[0]?kinds[id].name:traits[a.nature].name,a.shiny?"闪光":bands[a.rank()].name);
            label(c.x,c.y+12,s,a.shiny?0xA165:muted,1);
        }
        if (sheets()>1) {prev.draw("<");next.draw(">");}
        snprintf(s,sizeof(s),"%u/%u",sheet+1,sheets());label(cx,340,s,ink,1);
    }
    void bag() const {
        label(cx,34,"我的背包",ink);
        char s[46];snprintf(s,sizeof(s),"技能书   x %u   >",state.books());
        library.draw(s,sky,1);wardrobe.draw("我的装饰   >",0xFCD1,1);
        pocket[0].draw("图鉴",mint);pocket[1].draw("成就",lilac);pocket[2].draw("兑换",honey);
        pocket[3].draw("小窝",0xFCD1);pocket[4].draw("专注",sky);pocket[5].draw("抽奖",paper);
        balance(333);
    }
    void grades() const {
        for (unsigned i=0;i<3;i++) tabs[i].draw(tiers[i],grade==i?tierColor[i]:paper);
    }
    void shop(uint32_t now) const {
        shopHeader();
        grades(); balance(158);
        int y=220-int(now/350%2)*3;
        if (drawingSkills) {
            panel(137,y,82,80,tierColor[grade]);beads(star,9,137,y,6,dogs[0]);
        } else shell(137,y,6,grade);
        char line[68];
        if (drawingSkills) snprintf(line,sizeof(line),"%s技能抽奖",tiers[grade]);
        else snprintf(line,sizeof(line),"%s蛋  x%u",tiers[grade],state.eggs[grade]);
        label(297,185,line,ink,1);
        label(297,217,grade==0?"100 铜":grade==1?"100 银":"10 金",ink);
        snprintf(line,sizeof(line),"普 %u%%  稀 %u%%  史 %u%%",odds[grade][0],odds[grade][1],odds[grade][2]);
        label(297,248,line,muted,1);
        label(cx,344,drawingSkills?"抽到的技能书存入背包":Dining::calendar().active?"节日池已开放  点击上方节日":
              desk::localCalendar.known?"每档内等概率":"节日蛋池需在设置校时",0x136C,1);
        buyEgg.draw(drawingSkills?"抽一次":"买蛋",honey);
        hatchEgg.draw(drawingSkills?"背包":"孵化",drawingSkills||state.eggs[grade]?mint:paper);
    }
    void bank(bool imu) const {
        heading("代币兑换");
        balance();
        char line[76];
        for (int i=0;i<2;i++) {
            int y=i?timePay.y:stepPay.y;
            panel(cx,y,344,86,paper);
            snprintf(line,sizeof(line),i?"专注 %lu 分钟":"累计 %lu 步",(unsigned long)(i?state.minutes:state.steps));
            label(169,y-16,line,ink,1);
            uint64_t amount=state.income(uint64_t(state.exchangeUnits(i))*(i?minuteReward:1));
            snprintf(line,sizeof(line),"可换 %llu 铜  %u%%",(unsigned long long)amount,state.rate());
            label(169,y+15,line,0x136C,1);
            (i?timePay:stepPay).draw("领取",i?sky:mint);
        }
        codeButton.draw(imu?"输入兑换码":"兑换码  计步离线",honey,1);
    }

    void medal(unsigned i,int x,int y) const {
        int rank=frameRank(badges[i].times(state));
        if (rank<0) { text(x,y,"?",3,muted); return; }
        constexpr uint16_t border[]={0xB3A5,0xA575,0xFDC0};
        constexpr uint16_t rainbow[]={0xF2AE,0xFC83,0xFE25,0x460D,0x2D9E,0x917C};
        if (rank<3) screen.fillRoundRect(x-28,y-28,56,56,10,border[rank]);
        else for (int j=0;j<6;j++) screen.fillRect(x-30+10*j,y-29,10,58,rainbow[j]);
        screen.fillRoundRect(x-23,y-23,46,46,7,ink);
        constexpr Pattern marks[]={paw,heart,star,cup};
        beads(marks[i%4],9,x,y,4,dogs[0]);
    }
    void collection(bool awards) const {
        char line[64];
        if (awards) {leftTab.draw("成就",lilac); rightTab.draw("道馆");}
        else dexHeading();
        for (unsigned i=4*sheet;i<4*sheet+4;i++) {
            auto c=cell(i);
            if (awards) {
                if (i>=badgeCount) break;
                auto &b=badges[i]; auto n=b.times(state);
                panel(c.x,c.y,152,119,n?paper:0xDEFB);
                medal(i,c.x,c.y-24);
                label(c.x,c.y+17,b.title,ink,1);
                if (n) snprintf(line,sizeof(line),"达成 %u 次",n);
                else snprintf(line,sizeof(line),"%u / %u",unsigned(b.value(state)),unsigned(b.goal));
                label(c.x,c.y+39,line,n?0x136C:muted,1);
            } else {
                unsigned id=bookId(i); if (id>=allKinds) break;
                bool have=state.has(id);
                panel(c.x,c.y,152,89,have?(id==state.active?mint:paper):0xDEFB);
                if (have) dog(c.x,c.y-10,3,id,false,state.pets[id][0].shiny);
                else shell(c.x,c.y-10,3,grade);
                snprintf(line,sizeof(line),"%s  %u/6",kinds[id].name,state.count[id]);
                label(c.x,c.y+29,line,ink,1);
            }
        }
        prev.draw("<"); next.draw(">");
        snprintf(line,sizeof(line),"%u/%u",sheet+1,sheets()); label(cx,346,line,ink,1);
    }
    void badgeInfo() const {
        auto &b=badges[chosen]; char s[60];
        heading(b.title); medal(chosen,cx,118);
        const char *goals[]={"累计孵化","收集种类","累计步数","专注分钟","专注次数","累计胜利",
                            "普通蛋开出史诗","史诗蛋开出普通","连续胜利"};
        label(cx,190,goals[b.metric],ink);
        snprintf(s,sizeof(s),"%u / %u",unsigned(b.value(state)),unsigned(b.goal));
        label(cx,231,s,muted);
        snprintf(s,sizeof(s),"累计达成 %u 次",b.times(state));
        label(cx,274,s,ink,1);
        label(cx,316,"铜 1   银 10   金 50   彩虹 100",muted,1);
    }
    void drum(uint32_t now) const {
        heading("养心殿");balance(75);
        auto age=now-rhythm.last;
        panel(cx,223,338,184,0xDFFA);
        screen.fillEllipse(230,289,138,14,0xBF1D);
        char line[92];
        panel(cx,105,288,34,rhythm.line && rhythm.warning?0xFDD5:paper);
        snprintf(line,sizeof(line),"基础 %llu 铜  %s %u%%",(unsigned long long)state.knockBase(),state.mood(),state.rate());
        label(cx,105,rhythm.line?rhythm.line:line,ink,1);
        constexpr Breed wood{woodFish,0xE426,0xA2A4,0x7A03,0xFFF1,0xEAC9};
        // Rebound, settle, and return to rest before the next accepted touch.
        int lift=0;
        if (animating && age<240) {
            int t=240-int(age);
            lift=t*t*60/(240*240);
        }
        pet(155,227+lift/7,6,lift>20);
        beads(woodFish,15,310,258+lift/12,8,wood);
        int x=278+lift/3,y=162+lift/2;
        for (int i=0;i<=12;i++) {
            int u=197+(x-197)*i/12,v=237+(y-237)*i/12;
            screen.fillRect(u-5,v-5,11,11,ink);screen.fillRect(u-3,v-3,7,7,0xDAE4);
        }
        beads(mallet,7,x,y,5,wood);
        if (animating && age<240) {
            sparkle(237,190-lift/3,9,coral);
            if (lastCopper) snprintf(line,sizeof(line),"+%llu",(unsigned long long)lastCopper);
            else snprintf(line,sizeof(line),"%.2u/100",state.care.fraction);
            label(351,183+lift/3,line,0xA165,lastCopper && lastCopper<100?2:1);
        } else sparkle(346,171,8,honey);
        if (rhythm.combo && age<=Rhythm::comboWindow)
            snprintf(line,sizeof(line),"连击 %u  基础 %llu 铜  累计 %u",rhythm.combo,(unsigned long long)state.knockBase(),unsigned(state.knocks));
        else snprintf(line,sizeof(line),"累计 %u 次   再敲 %u 次加薪",unsigned(state.knocks),unsigned(knockStep-state.knocks%knockStep));
        label(cx,336,line,ink,1);
    }
    void stats() const {
        auto &a=state.current();
        char line[72];
        char name[13];
        snprintf(line,sizeof(line),"%s  Lv.%u",state.displayName(name),a.level);
        label(cx,22,"左右滑动切换页面",muted,1);
        gender(163,46,a.female);
        label(cx,46,line,ink,1);
        pet(128,92,4);
        panel(341,89,93,46,honey);
        snprintf(line,sizeof(line),"%s %u%%",bands[a.rank()].name,a.percent());
        label(341,89,line,ink,1);
        // Axis lengths use the selected individual's inherited base caps.
        constexpr Point vector[]={{0,-80},{83,-42},{83,42},{0,80},{-83,42},{-83,-42}};
        constexpr Point caption[]={{233,74},{378,141},{378,231},{233,271},{88,231},{88,141}};
        auto point=[&](int j,int num,int den) {
            return Point{cx+vector[j].x*num/den,174+vector[j].y*num/den};
        };
        for (int j=0;j<6;j++) {
            int k=(j+1)%6;
            Point v=point(j,1,1),w=point(k,1,1);
            screen.fillTriangle(cx,174,v.x,v.y,w.x,w.y,paper);
            v=point(j,a.iv[j],a.base[j]);w=point(k,a.iv[k],a.base[k]);
            screen.fillTriangle(cx,174,v.x,v.y,w.x,w.y,j%2?0x775A:0x8F1C);
        }
        for (int j=0;j<6;j++) {
            int k=(j+1)%6;
            for (int r=1;r<=3;r++) {
                auto v=point(j,r,3),w=point(k,r,3);
                screen.drawLine(v.x,v.y,w.x,w.y,r==3?muted:0xB69B);
                if (r==3) screen.drawLine(cx,174,v.x,v.y,0xB69B);
            }
            auto u=point(j,a.iv[j],a.base[j]),v=point(k,a.iv[k],a.base[k]);
            screen.drawLine(u.x,u.y,v.x,v.y,0x136C);
            screen.fillCircle(u.x,u.y,5,ink);screen.fillCircle(u.x,u.y,3,coral);
            int x=caption[j].x,y=caption[j].y;
            label(x-18,y,attributes[j],muted,1);
            snprintf(line,sizeof(line),"%u",a.iv[j]); text(x+23,y,line,a.iv[j]>=100?2:3,ink);
        }
        beads(heart,9,cx,174,3,dogs[0]);
        abilities[0].draw("技能",lilac);abilities[1].draw("种族值",sky);abilities[2].draw("培养",mint);
        statsBack.draw("返回",ink);switchButton.draw("切换宠物",honey);
    }
    void training() const {
        auto &a=state.current();auto &k=kinds[state.active];
        char line[72];
        heading(page==Train?"伙伴培养":"种族查询");
        snprintf(line,sizeof(line),"%s  %s  %s  种族 %u/%u",k.name,traits[a.nature].name,tiers[k.tier],a.total(),limits[k.tier]);
        label(cx,78,line,ink,1);
        auto &t=traits[a.nature];
        if (t.up) snprintf(line,sizeof(line),"%s +10%%     %s -10%%",attributes[t.up],attributes[t.down]);
        else snprintf(line,sizeof(line),"均衡性格");
        label(cx,102,line,muted,1);
        const char *title[]={"属性",page==Train?"培养":"图鉴",page==Train?"能力":"个体上限"};
        for (int i=0;i<3;i++) label(125+i*108,133,title[i],muted,1);
        for (int j=0;j<6;j++) {
            int y=163+31*j;
            screen.fillRoundRect(67,y-14,332,28,8,j%2?0xF779:paper);
            label(125,y,attributes[j],ink,1);
            snprintf(line,sizeof(line),"%u",page==Train?a.training[j]:k.base[j]);text(233,y,line,2,ink);
            snprintf(line,sizeof(line),"%u",page==Train?a.stat(j):a.base[j]);text(341,y,line,2,0x136C);
        }
        if (page==Train) {
            snprintf(line,sizeof(line),"点击属性行培养   %u / 127",a.trained());
            label(cx,343,line,ink,1);
            natureButton.draw("性格",honey);closeStats.draw("返回",ink);
        } else label(cx,343,"个体上限对应雷达图外圈",muted,1);
    }
    void nest() const {
        heading("培育小窝");
        label(cx,83,kinds[group].name,ink,1);
        panel(cx,208,342,220,0xDFFA);
        screen.fillEllipse(cx,244,153,57,0xB326);
        screen.fillEllipse(cx,236,141,42,0xFDCA);
        beads(heart,9,cx,135,4,dogs[0]);
        for (int i=0;i<2;i++) {
            int x=i?310:156;
            unsigned slot=i?female:male;
            char line[48];
            if (slot<state.count[group]) {
                const auto &a=state.pets[group][slot];
                dog(x,186,6,group,false,a.shiny,state.worn[group][slot]);
                snprintf(line,sizeof(line),"%u  Lv.%u",slot+1,a.level);
            } else {
                shell(x,188,6);snprintf(line,sizeof(line),"暂无伙伴");
            }
            panel(x,260,130,35,paper);
            gender(x-45,260,i);
            label(x+12,260,line,ink,1);
        }
        for(int x=165;x<=303;x+=17) screen.fillRect(x,289,11,5,honey);
        label(cx,338,"点击更换   孵化会消耗双亲",0xA165,1);
        sideBack.draw("返回",ink);action.draw("孵化",honey);
    }
    void roster() const {
        char line[84];
        if (page==Pick) {
            panel(cx,217,366,240,0xB73B);
            unsigned n=0;
            for (unsigned i=0;i<state.count[group];i++) if (state.pets[group][i].female==pickFemale) ++n;
            if (!n) label(cx,221,"还没有合适的伙伴",ink,1);
        }
        heading(page==Pick?"选择伙伴":page==Overflow?"同种已满":kinds[group].name);
        if (page==Pick) gender(151,46,pickFemale);
        if (page==Overflow) {
            auto &v=state.extra;
            gender(94,86,v.female);
            snprintf(line,sizeof(line),"新 %s  %s  种族 %u",kinds[group].name,traits[v.nature].name,v.total());
        } else if (page==Pick)
            snprintf(line,sizeof(line),"%s   点击编号更换",kinds[group].name);
        else snprintf(line,sizeof(line),"点选出战伙伴   %u / 6",state.count[group]);
        label(cx,86,line,ink,1);
        for (unsigned i=0;i<stock;i++) {
            auto p=position(i);
            bool ready=i<state.count[group] && (page!=Pick || state.pets[group][i].female==pickFemale);
            if (page==Pick && !ready) continue;
            bool selected=page==Pick?(i==male||i==female):(group==state.active && i==state.slot);
            panel(p.x,p.y,161,60,ready?(selected?mint:paper):0xE6D5);
            if (!ready) {label(p.x,p.y,"空位",muted,1); continue;}
            auto &a=state.pets[group][i];
            gender(p.x-59,p.y-11,a.female);
            snprintf(line,sizeof(line),"%u  %s  Lv.%u",i+1,traits[a.nature].name,a.level);
            label(p.x+12,p.y-11,line,ink,1);
            snprintf(line,sizeof(line),"%s种族 %u",a.shiny?"闪光 ":"",a.total());
            label(p.x,p.y+11,line,a.shiny?0xA165:muted,1);
        }
        if (page==Overflow) {
            label(cx,339,"点个体替换或折币",0xA165,1);
            back.draw("折币",honey);
        } else back.draw("返回",ink);
    }
    void confirmation() const {
        char line[80];
        heading("操作确认");balance();
        unsigned id=request==Replace||request==Sell?group:state.active;
        if (request==BreedPair) {
            dog(159,148,5,id,false,state.pets[id][male].shiny);
            dog(307,148,5,id,false,state.pets[id][female].shiny);
            beads(heart,9,cx,146,4,appearance(id));
        } else dog(cx,148,5,id,false,request==Sell||request==Replace?false:state.current().shiny);
        const char *detail="";
        switch (request) {
            case UseBook:
            case Learn: {
                unsigned slot=request==UseBook?learnSlot:chosen;
                unsigned m=request==UseBook?detailId:state.learning;
                if (slot<4) {
                    unsigned old=state.equipped().id[slot];
                    snprintf(line,sizeof(line),"%s > %s",old==emptyMove?"空位":moves[old].name,moves[m].name);
                    detail=request==UseBook?"消耗一本书  原技能将消失":"替换后原技能将消失";
                } else {
                    snprintf(line,sizeof(line),"放弃%s",moves[m].name);
                    detail="保留当前四个技能";
                }
                break;
            }
            case ChangeNature:
                snprintf(line,sizeof(line),"重抽性格  5 银");
                detail="新性格将替换当前性格"; break;
            case Training:
                snprintf(line,sizeof(line),"%s培养 +1",attributes[chosen]);
                detail="消耗 100 铜   培育时返还"; break;
            case BreedPair: {
                auto &a=state.pets[id][male],&b=state.pets[id][female];
                gender(131,217,false);gender(279,217,true);
                snprintf(line,sizeof(line),"%u 号",male+1);label(179,217,line,ink);
                snprintf(line,sizeof(line),"%u 号",female+1);label(327,217,line,ink);
                snprintf(line,sizeof(line),"返还 %llu 铜   闪光 %u%%",(unsigned long long)a.spent+b.spent,shinyPercent);
                detail="孵化会消耗双亲";
                label(cx,281,line,0x136C,1);break;
            }
            case Sell:
                snprintf(line,sizeof(line),"折合 %llu 铜  收益 %u%%",(unsigned long long)state.income(
                    state.limitedOverflow?festivalRefund:salvage[kinds[id].tier]),state.rate());
                detail="放弃新个体并领取代币";break;
            case Replace: {
                const auto &a=state.pets[id][chosen];
                gender(149,217,a.female);
                snprintf(line,sizeof(line),"替换 %u 号",chosen+1);
                detail=a.shiny?"闪光个体将消失  不可恢复":"原个体将消失  不可恢复";break;
            }
        }
        if (request!=BreedPair) label(cx,217,line,ink);
        label(cx,261,detail,0xA165,1);
        no.draw("取消");yes.draw("确认",honey);
    }
    void timer() const {
        heading("专注时光");
        if (state.has(state.active)) pet(cx,132,6);
        else shell(cx,132,7);
        uint32_t secs=state.remaining?(state.remaining+999)/1000:durations[state.duration]*60;
        char line[30];
        snprintf(line,sizeof(line),"%02lu:%02lu",(unsigned long)secs/60,(unsigned long)secs%60);
        text(cx,226,line,7,ink);
        clockButton.draw(clock.running?"暂停":state.remaining?"继续":"开始",mint);
        if (!clock.running) { minusTime.draw("-"); plusTime.draw("+"); }
        label(cx,346,clock.running?"离开页面仍继续计时":"切换时长将重置本段",muted,1);
    }
    void libraryPage() const {
        char s[68];
        if (page==SkillBook) {
            dexHeading();
        } else {
            heading("技能背包");
            label(cx,83,usingBook()?"选择一本技能书":"点击技能书查看",muted,1);
            if (!state.books()) {
                beads(star,9,cx,176,7,dogs[0]);
                label(cx,244,"抽奖中可抽取技能书",ink,1);
            }
        }
        for (unsigned i=0;i<4;i++) {
            unsigned m=skillId(sheet*4+i);
            if (m>=moveCount) break;
            int y=skillY(i),h=page==SkillBook?42:48;
            if (!state.known(m)) {
                panel(cx,y,300,h,0xDEFB);
                label(cx,y,"尚未遇见",muted,1);continue;
            }
            auto &v=moves[m];
            panel(cx,y,300,h,paper);
            screen.fillRoundRect(91,y-16,57,32,10,tierColor[v.tier]);
            label(119,y,tiers[v.tier],ink,1);
            label(215,y,v.name,ink,1);
            if (page==SkillBook) snprintf(s,sizeof(s),"%s",v.effect==Effect::None?"伤害":effects[unsigned(v.effect)]);
            else snprintf(s,sizeof(s),"x %u",state.inventory[m]);
            label(324,y,s,0x136C,1);
        }
        if (sheets()>1) {
            prev.draw("<");next.draw(">");
            snprintf(s,sizeof(s),"%u/%u",sheet+1,sheets());label(cx,346,s,muted,1);
        }
    }
    static void effectLine(const Technique &v,int y) {
        const char *format="";
        switch (v.effect) {
            case Effect::None: label(cx,y,"直接伤害",muted,1);return;
            case Effect::Drain: format="吸血   回复实际伤害的 %u%%";break;
            case Effect::Poison: format="中毒   对手每回合损失 %u%% 生命上限   %u 回合";break;
            case Effect::Weaken: format="虚弱   对手伤害 -%u%%   %u 回合";break;
            case Effect::Slow: format="迟缓   对手速度 -%u%%   %u 回合";break;
            case Effect::Boost: format="振奋   自身伤害 +%u%%   %u 回合";break;
            case Effect::Guard: format="护盾   自身受到伤害 -%u%%   %u 回合";break;
        }
        char line[96];
        snprintf(line,sizeof(line),format,v.percent,v.turns);
        label(cx,y,line,0x136C,1);
    }
    void skillInfo() const {
        auto &v=moves[detailId];
        heading(parent==Shop?"获得技能书":"技能详情");
        panel(cx,120,254,80,tierColor[v.tier]);
        label(cx,104,v.name,ink);
        char s[88];snprintf(s,sizeof(s),"%s  Lv.%u 领悟    库存 %u",tiers[v.tier],v.level,state.inventory[detailId]);
        label(cx,139,s,ink,1);
        if (v.power) snprintf(s,sizeof(s),"威力 %u    PP %u",v.power,v.pp);
        else snprintf(s,sizeof(s),"辅助    PP %u",v.pp);
        label(cx,191,s,ink);
        if (v.power) {
            snprintf(s,sizeof(s),"我方%s   对手%s",attributes[v.attack],attributes[v.resist]);
            label(cx,225,s,ink,1);
            snprintf(s,sizeof(s),"%s性格   伤害 +10%%",traits[v.nature].name); label(cx,250,s,muted,1);
        } else label(cx,237,"不造成直接伤害",muted,1);
        panel(cx,287,348,39,0xDFFA);
        effectLine(v,287);
        label(cx,328,v.description,ink,1);
        if (parent==SkillBook) back.draw("返回",ink);
        else {
            sideBack.draw("返回",ink);
            action.draw(parent==Shop?"背包":parent==Skills?"换技能":usingBook()?"使用":"技能栏",honey);
        }
    }
    void skillSlots(bool fight) const {
        char s[52];
        for (int i=0;i<4;i++) {
            auto b=slotButtons[i];
            unsigned m=state.equipped().id[i];
            if (fight && !i && !duel.me.usable()) {b.draw("挣扎",coral);continue;}
            if (m==emptyMove) {b.draw(fight?"-":"+");continue;}
            auto &v=moves[m];
            panel(b.x,b.y,b.w,54,fight && !duel.me.pp[i]?0xDEFB:tierColor[v.tier]);
            snprintf(s,sizeof(s),"%s  %s",v.name,v.effect==Effect::None?"":effects[unsigned(v.effect)]);
            label(b.x,b.y-11,s,ink,1);
            if (v.power) snprintf(s,sizeof(s),"威力%u  PP%u/%u",v.power,fight?duel.me.pp[i]:v.pp,v.pp);
            else snprintf(s,sizeof(s),"辅助  PP%u/%u",fight?duel.me.pp[i]:v.pp,v.pp);
            label(b.x,b.y+11,s,ink,1);
        }
    }
    void skillPanel() const {
        char s[80];
        if (page==Lesson) {
            auto &v=moves[state.learning];
            heading("升级领悟");
            if (duel.promoted) {
                snprintf(s,sizeof(s),"胜利   经验 +%u%s",duel.earned,duel.match.mode==Match::Gym?"   道馆点亮":"");
                label(cx,76,s,muted,1);
            }
            label(cx,105,v.name,ink);
            snprintf(s,sizeof(s),"威力 %u    PP %u   %s",v.power,v.pp,v.power?attributes[v.attack]:"辅助");
            label(cx,136,s,ink,1);
            effectLine(v,160);
            label(cx,192,"选择要替换的技能",0x136C,1);
            back.draw("放弃",ink);
        } else {
            heading("伙伴技能");
            pet(149,133,5);
            auto &a=state.current();
            snprintf(s,sizeof(s),"%s   Lv.%u",traits[a.nature].name,a.level);label(299,109,s,ink,1);
            if (a.level==99) snprintf(s,sizeof(s),"已满级");
            else snprintf(s,sizeof(s),"经验 %u / %u",state.xp(),requiredXP(a.level));
            label(299,146,s,0x136C,1);
            label(cx,197,"点技能查看   点空位装入",muted,1);
        }
        skillSlots(false);
    }
    void battleMenu() const {
        if (page==PvP) {
            heading("PVP");
            beads(cup,9,cx,158,9,dogs[0]);
            label(cx,251,"敬请期待",ink);
            return;
        }
        auto &a=state.current();
        heading(page==Battles?"伙伴对战":"PVE");
        if (state.has(state.active)) {
            char s[68];
            char name[13];
            snprintf(s,sizeof(s),"%s   Lv.%u",state.displayName(name),a.level);
            label(cx,94,s,ink,1);
            if (a.level==99) label(cx,124,"已满级",muted,1);
            else {
                snprintf(s,sizeof(s),"经验 %u / %u",state.xp(),requiredXP(a.level));
                label(cx,124,s,muted,1);
            }
        } else label(cx,110,"先孵化伙伴",ink,1);
        option1.draw(page==Battles?"PVE":"野战",mint);
        option2.draw(page==Battles?"PVP":"道馆战",lilac);
    }
    void wildMaps() const {
        heading("野战地图");char s[54];
        snprintf(s,sizeof(s),"出战等级  Lv.%u",state.current().level);label(cx,86,s,ink,1);
        for (unsigned i=0;i<mapCount;i++) {
            auto c=position(i);auto &m=maps[i];
            auto lv=state.current().level;
            panel(c.x,c.y,160,60,lv>=m.low && lv<=m.high?mint:paper);
            label(c.x,c.y-11,m.name,ink,1);
            snprintf(s,sizeof(s),"Lv.%u - %u",m.low,m.high);label(c.x,c.y+12,s,muted,1);
        }
    }
    void gymsPage() const {
        bool awards=page==GymAwards;
        if (awards) {leftTab.draw("成就");rightTab.draw("道馆",honey);}
        else heading("道馆挑战");
        char s[48]; unsigned cleared=0;
        for (unsigned i=0;i<gymCount;i++) {
            auto c=gymCell(i);auto &g=gyms[i];
            bool lit=state.gymBadges&(1u<<i);
            bool ready=Encounter{Match::Gym,i}.available(state.gymBadges);
            if (lit) ++cleared;
            panel(c.x,c.y,98,55,lit?honey:awards || !ready?0xDEFB:mint);
            if (awards) {
                constexpr Pattern marks[]={paw,heart,star,cup};
                if (lit) {
                    screen.fillRoundRect(c.x-16,c.y-26,32,31,6,ink);
                    beads(marks[i%4],9,c.x,c.y-10,3,dogs[g.pet]);
                }
                else text(c.x,c.y-10,"?",2,muted);
                label(c.x,c.y+14,g.name,lit?ink:muted,1);
            } else {
                label(c.x,c.y-11,g.name,ready?ink:muted,1);
                snprintf(s,sizeof(s),"Lv.%u",g.level);label(c.x,c.y+11,s,ready?ink:muted,1);
            }
        }
        snprintf(s,sizeof(s),"点亮 %u / 12",cleared); label(cx,344,s,ink,1);
    }
    static void actionSummary(int x,unsigned move,unsigned damage) {
        char line[36];
        if (move<moveCount && !moves[move].power)
            snprintf(line,sizeof(line),"%s  %s",moves[move].name,effects[unsigned(moves[move].effect)]);
        else snprintf(line,sizeof(line),"%s -%u",move<moveCount?moves[move].name:"挣扎",damage);
        label(x,204,line,ink,1);
    }
    void arena() const {
        auto &m=duel.match;
        char s[96];
        snprintf(s,sizeof(s),"%s  第 %u 回合",m.mode==Match::Gym?gyms[m.location].name:maps[m.location].name,
                 duel.round+(duel.over()?0:1));
        label(cx,45,s,ink,1);
        for (int i=0;i<2;i++) {
            int x=i?318:148;
            auto &f=i?duel.foe:duel.me;
            unsigned id=i?duel.rival:state.active;
            panel(x,126,151,121,paper);
            char name[13];
            snprintf(s,sizeof(s),"%s Lv.%u",i?kinds[id].name:state.displayName(name),f.a.level);
            label(x,81,s,ink,1);
            bool status=f.buff.left || f.debuff.left || f.healed || f.poisoned;
            dog(x-(status?32:0),122,3,id,false,f.a.shiny,i?0:state.hat());
            if (f.buff.left) {
                snprintf(s,sizeof(s),"%s %u",effects[unsigned(f.buff.effect)],f.buff.left);
                label(x+32,104,s,0x136C,1);
            }
            if (f.debuff.left) {
                snprintf(s,sizeof(s),"%s %u",effects[unsigned(f.debuff.effect)],f.debuff.left);
                label(x+32,123,s,0xB186,1);
            }
            if (f.healed || f.poisoned) {
                if (f.healed && f.poisoned) snprintf(s,sizeof(s),"+%u -%u",f.healed,f.poisoned);
                else snprintf(s,sizeof(s),f.healed?"回血 +%u":"毒 -%u",f.healed?f.healed:f.poisoned);
                label(x+32,142,s,f.healed?0x136C:0xB186,1);
            }
            screen.fillRect(x-56,153,112,7,0xDEFB);
            if (f.hp) screen.fillRect(x-56,153,f.hp*112/f.a.stat(0),7,i?coral:lake);
            snprintf(s,sizeof(s),"HP %u / %u",f.hp,f.a.stat(0));label(x,174,s,ink,1);
        }
        text(cx,130,"VS",2,muted);
        if (duel.over()) {
            snprintf(s,sizeof(s),"胜利   经验 +%u",duel.earned);
            label(cx,215,duel.foe.hp?"再接再厉":duel.me.hp?s:"平局",ink);
            if (duel.learned<moveCount) snprintf(s,sizeof(s),"领悟了%s",moves[duel.learned].name);
            else if (duel.promoted) snprintf(s,sizeof(s),"升级到 Lv.%u",state.current().level);
            else snprintf(s,sizeof(s),"造成 %u   受到 %u",duel.dealt,duel.taken);
            label(cx,252,s,muted,1);
            clockButton.draw("再来",honey);
            if (!duel.foe.hp && duel.me.hp && m.mode==Match::Gym) label(cx,342,"道馆徽章已点亮",0x136C,1);
        } else {
            if (duel.round) {
                // Poison already has its own line on the affected pet's card.
                actionSummary(148,duel.lastMine,duel.dealt-duel.foe.poisoned);
                actionSummary(318,duel.lastFoe,duel.taken-duel.me.poisoned);
            } else label(cx,204,"选择技能出招",ink,1);
            skillSlots(true);
        }
    }
    void draw(uint32_t now,bool imu,desk::Area area={}) const {
        if (page!=Feeding || area.h==LCD_HEIGHT) background();
        switch (page) {
            case Room: room(now); break;
            case Shop: shop(now); break;
            case FestivalShop: festivalPage();break;
            case Book: collection(false); break;
            case Awards: collection(true); break;
            case Bank: bank(imu); break;
            case Timer: timer(); break;
            case Arena: if (fx.playing) fx.draw(state,duel,now);else arena();break;
            case Redeem: redeemPage();break;
            case Feeding:
                dining.draw(state,now,area);
                if (dining.phase==Dining::Select || dining.eating()) {
                    bool controls=area.y+area.h>280;
                    if (controls) sideBack.draw("返回",ink);
                    cameraButton.draw("拍照餐",sky,1);
                    marketButton.draw("商店",mint);
                    if (!controls) break;
                    bool have=state.care.have(dining.food),full=state.fullness()>=100;
                    action.draw(full?"已吃饱":have?"喂食":"去商店",full?paper:have?honey:sky,!full && have?2:1);
                }
                break;
            case Market: marketPage();break;
            case PhotoLink:
                heading("拍照餐");
                label(cx,184,"此固件未编入相册",ink,1);
                label(cx,224,"请使用含相册和宠物的版本",ink,1);
                break;
            case Wardrobe: case HatShop: case HatBook: wardrobePage();break;
            case Business: case City: case Plans: case Construct: businessPage();break;
            case Drum: drum(now); break;
            case Stats: stats(); break;
            case SwitchPet: switchPets();break;
            case Rename: renamePage();break;
            case List: case Pick: case Overflow: roster(); break;
            case Nest: nest(); break;
            case Bag: bag(); break;
            case Train: case BaseInfo: training(); break;
            case Skills: case Lesson: skillPanel(); break;
            case SkillBook: case Inventory: libraryPage();break;
            case SkillInfo: skillInfo();break;
            case Battles: case PvE: case PvP: battleMenu();break;
            case WildMap: wildMaps();break;
            case GymList: case GymAwards: gymsPage();break;
            case Confirm: confirmation(); break;
            case BadgeInfo: badgeInfo(); break;
        }
        if (page!=Feeding && page!=Construct && !(page==Arena && fx.playing) &&
            page!=Room && page!=Train && page!=Confirm && page!=Overflow && page!=Nest && page!=Stats && page!=Rename &&
            page!=List && page!=Pick && page!=SkillInfo && page!=Lesson) back.draw("返回",ink);
        if (message && now-messageAt<1500) {
            screen.fillRoundRect(119,26,228,45,16,ink);
            label(cx,49,message,paper,1);
        }
    }
};
} // namespace pixpet
