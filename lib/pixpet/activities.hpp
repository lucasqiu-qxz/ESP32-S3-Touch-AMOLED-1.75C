#pragma once
#include "town.hpp"
#include "festival.hpp"
#include "meal_photo.hpp"

namespace pixpet {
// Stable bit number, six-digit code, optional pet and optional stack of books.
struct Gift { uint8_t bit; uint32_t code; uint8_t pet,book,qty; };
// Unlimited test credit is deliberately outside the one-time claim bitmap.
inline constexpr Gift repeatGold{255,888888,emptyMove,emptyMove,0};
constexpr Gift gifts[]={
    {0, 731025, duckId, emptyMove,0},
    {1, 520887, pigId, emptyMove,0},
    {2, 661819, emptyMove,18,3},
    {3, 240619, 0,15,2}
};
constexpr bool checkGifts() {
    for (auto &g:gifts) {
        if (g.code==repeatGold.code || g.bit>=32 || g.code>999999 || (g.pet!=emptyMove && g.pet>=allKinds) ||
            (g.qty && g.book>=moveCount) || (!g.qty && g.pet==emptyMove)) return false;
        for (auto &other:gifts)
            if (&g!=&other && (g.bit==other.bit || g.code==other.code)) return false;
    }
    return true;
}
static_assert(checkGifts());
enum class Claim { Success, Invalid, Used, Full, WalletFull };

constexpr const char *hats[]={"草芽","红结","海星","蓝帽","花环","金冠"};
constexpr unsigned hatCount=sizeof(hats)/sizeof(*hats);
// The final, unlimited dish has no inventory slot in the save.
constexpr unsigned photoId=3, foodCount=sizeof(menuFood)/sizeof(*menuFood)-1,freeFood=foodCount;
constexpr const char *moods[]={"无精打采","低落","无聊","开心","兴奋"};
constexpr unsigned moodIndex(unsigned full) {
    unsigned i=0;
    while (i<4 && full>=moodStarts[i+1]) ++i;
    return i;
}
constexpr unsigned outfitCount=sizeof(outfits)/sizeof(*outfits);
constexpr unsigned totalHats=hatCount+outfitCount;
static_assert(foodCount==109 && totalHats==111,"Keep v6 inventory slots stable");
constexpr unsigned petSlot(unsigned id,unsigned slot) {return id*stock+slot;}
struct Bond {
    uint8_t level=1;
    uint16_t xp=0;
    unsigned needed() const {return bondBase+(level-1)*bondStep;}
    void earn(unsigned amount) {
        unsigned total=xp+amount;
        while (level<bondCap && total>=needed()) {
            total-=needed();
            ++level;
        }
        xp=level==bondCap?0:total;
    }
};
struct Care {
    uint32_t day=0;
    uint8_t attempts=0, interrupted=0, undated=0, challenger=0;
    uint8_t fullness[allKinds*stock]{},qty[foodCount]{};
    // Former v6 alignment bytes. Bond and Town offsets must stay unchanged.
    uint8_t fraction=0;
    Bond hearts[allKinds*stock]{};
    uint16_t hungerElapsed=0;
    Care() {
        for (unsigned i=0;i<foodCount;i++) qty[i]=menuFood[i].initial;
    }
    void newDay(uint32_t today) {
        if (today>day) {attempts=undated;day=today;}
        if (today && today==day) undated=0;
    }
    bool fed() const {
        for (auto v:fullness) if (v) return true;
        return false;
    }
    bool decay(uint32_t seconds) {
        uint64_t t=uint64_t(hungerElapsed)+seconds;
        unsigned loss=t/hungerSeconds;
        hungerElapsed=t%hungerSeconds;
        if (!loss) return false;
        bool changed=false;
        for (auto &v:fullness) if (v) {v=v>loss?v-loss:0;changed=true;}
        return changed;
    }
    bool have(unsigned food) const {return food==freeFood || (food<foodCount && qty[food]);}
    bool eat(unsigned pet,unsigned food,uint32_t today,unsigned roll,bool sensor,unsigned slot=0) {
        if (pet>=allKinds || slot>=stock || !have(food) || interrupted ||
            !menuFood[food].name || (food==photoId && !photo.ready)) return false;
        auto index=petSlot(pet,slot);
        auto &v=fullness[index];
        if (v>=100) return false;
        if (!fed()) hungerElapsed=0;
        newDay(today);
        if (food!=freeFood) --qty[food];
        auto &meal=menuFood[food];
        v=v+meal.gain>100?100:v+meal.gain;
        if (food==freeFood) return true;
        hearts[index].earn(meal.xp);
        if (sensor && pet==pigId && roll<shakeChance && attempts<shakeLimit) {
            ++attempts; interrupted=1;challenger=index;
            if (!today) ++undated;
        }
        return true;
    }
    bool finish(bool success) {
        if (!interrupted) return false;
        interrupted=0;
        auto &heart=hearts[challenger];
        if (success) heart.earn(shakeReward);
        else heart.xp=heart.xp>shakeLoss?heart.xp-shakeLoss:0;
        return true;
    }
    bool valid() const {
        if (fraction>=100 || hungerElapsed>=hungerSeconds || interrupted>1 || undated>attempts ||
            (interrupted && challenger/stock!=pigId)) return false;
        for (auto &heart:hearts)
            if (!heart.level || heart.level>bondCap || heart.xp>=heart.needed() ||
                (heart.level==bondCap && heart.xp)) return false;
        for (auto v:fullness) if (v>100) return false;
        for (unsigned i=0;i<foodCount;i++) if (qty[i] && !menuFood[i].name) return false;
        return true;
    }
};
static_assert(offsetof(Care,hearts)==490 && sizeof(Care)==1980);
struct Shake {
    uint32_t start=0,elapsed=0,last=0;
    int energy=5000;
    bool armed=false;
    void begin(uint32_t now) {start=last=now;elapsed=0;energy=5000;armed=false;}
    bool advance(uint32_t now) {
        uint32_t t=now-start;
        if (t>15000) t=15000;
        energy-=int(t-elapsed);
        elapsed=t;
        if (energy<0) energy=0;
        return !energy || elapsed==15000;
    }
    void sample(float magnitude,uint32_t now) {
        if (advance(now)) return;
        if (magnitude<10.5f) armed=true;
        if (!armed || magnitude<13.f || now-last<135) return;
        armed=false;
        energy+=now-last<360?490:320;
        if (energy>5000) energy=5000;
        last=now;
    }
};

} // namespace pixpet
