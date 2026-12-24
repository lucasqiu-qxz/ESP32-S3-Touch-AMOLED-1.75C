#pragma once
#include <stdint.h>

namespace pixpet {
constexpr unsigned stock=6, stepRate=10, minuteReward=2;
constexpr uint64_t silver=1000, gold=silver*1000, tokenLimit=999999*gold+gold-1;
constexpr uint32_t natureCost=5*silver, trainingCost=100;
constexpr uint8_t shinyPercent=5;
constexpr uint8_t durations[]={1,5,15,25,45};
constexpr const char *tiers[]={"普通","稀有","史诗"};
constexpr uint32_t prices[]={100,100*silver,10*gold};
constexpr uint32_t salvage[]={50,50*silver,5*gold};
constexpr uint8_t odds[][3]={{90,9,1},{1,95,4},{1,4,95}};
constexpr unsigned limits[]={360,500,620};
constexpr const char *attributes[]={"生命","攻击","防御","特攻","特防","速度"};
struct Nature { const char *name; uint8_t up,down; };
constexpr Nature traits[]={
    {"坦率",0,0},{"固执",1,3},{"大胆",2,1},{"内敛",3,1},{"温和",4,1},
    {"爽朗",5,3},{"勇敢",1,5},{"冷静",3,5},{"悠闲",2,5},{"胆小",5,1}
};
constexpr unsigned natures=sizeof(traits)/sizeof(Nature);
struct Kind { const char *name; uint8_t tier; bool festive; uint8_t base[6],reward; };
struct ExperienceCurve {
    uint8_t threshold,perLevel,reward,perEnemy,smoothing,minRatio,maxRatio,gymBonus;
};
struct Habitat { const char *name; uint8_t low,high,count,ids[12]; };
struct Gym { const char *name; uint8_t pet,level,nature,percent,training; };
enum class Effect : uint8_t { None, Drain, Poison, Weaken, Slow, Boost, Guard };
constexpr const char *effects[]={"无","吸血","中毒","虚弱","迟缓","振奋","护盾"};
struct Technique {
    const char *name;
    uint8_t tier,level,power,pp,attack,resist,nature;
    const char *description;
    Effect effect;
    uint8_t percent,turns;
};
struct Rating {const char *name; uint8_t floor,weight[3];};
#include "pixpet_table.hpp"
constexpr unsigned moveCount=sizeof(moves)/sizeof(Technique);
constexpr unsigned v3MoveCount=14;
constexpr uint8_t emptyMove=255;
static_assert(v3MoveCount<=moveCount && moveCount<=32 && sizeof(speech)/sizeof(speech[0])==natures);
constexpr unsigned ratingFor(unsigned percent) {
    unsigned i=0;
    while (i<5 && percent>=bands[i+1].floor) ++i;
    return i;
}
constexpr unsigned rollRank(unsigned tier,unsigned roll) {
    for (unsigned i=0;i<6;i++) {
        if (roll<bands[i].weight[tier]) return i;
        roll-=bands[i].weight[tier];
    }
    return 0;
}
constexpr unsigned species=12; // Original species count and historical no-pending sentinel
constexpr unsigned duckId=species, pigId=species+1, allKinds=sizeof(kinds)/sizeof(Kind);
constexpr unsigned originalKinds=14;
constexpr bool privatePet(unsigned id) {return id==duckId || id==pigId;}
static_assert(allKinds==originalKinds+sizeof(festivalArt)/sizeof(*festivalArt) && allKinds<255);
constexpr bool rulesValid() {
    for (const auto &k:kinds) {
        unsigned sum=0;
        for (auto v:k.base) sum+=v;
        if (sum>limits[k.tier]) return false;
    }
    for (const auto &o:odds) if (o[0]+o[1]+o[2]!=100) return false;
    for (auto &n:traits) if (n.up>5 || n.down>5) return false;
    return true;
}
static_assert(rulesValid(),"Check tier limits, odds and natures");
static_assert(species==12 && natures>1 && natures<256 && shinyPercent<=100 && trainingCost>0);
static_assert(stepRate>0 && minuteReward>0 && trainingCost<=UINT32_MAX/127);

// Separate random draws for tier, species, sex, nature and each attribute.
struct Random {
    uint32_t seed;
    explicit Random(uint32_t s):seed(s?s:0x2486abcd) {}
    unsigned below(unsigned n) {
        seed^=seed<<13; seed^=seed>>17; seed^=seed<<5;
        return (uint64_t(seed)*n)>>32;
    }
};
constexpr unsigned quality(unsigned egg,unsigned roll) {
    return roll<odds[egg][0]?0:roll<odds[egg][0]+odds[egg][1]?1:2;
}
inline unsigned drawKind(unsigned tier,Random &rng) {
    uint8_t pool[species]; unsigned n=0;
    for (unsigned i=0;i<species;i++)
        if (kinds[i].tier==tier && !kinds[i].festive) pool[n++]=i;
    return pool[rng.below(n)];
}
struct Individual {
    uint32_t spent=0;
    uint8_t level=0,nature=0,female=0,shiny=0;
    uint8_t base[6]{},iv[6]{},training[6]{};
    unsigned total() const {
        unsigned sum=0;
        for (auto v:base) sum+=v;
        return sum;
    }
    unsigned trained() const {
        unsigned sum=0;
        for (auto v:training) sum+=v;
        return sum;
    }
    bool valid(unsigned id) const {
        if (!level || level>99 || nature>=natures || female>1 || shiny>1 ||
            total()>limits[kinds[id].tier] || trained()>127) return false;
        for (unsigned j=0;j<6;j++)
            if (!base[j] || iv[j]>base[j] || training[j]>63) return false;
        return true;
    }
    unsigned percent() const {
        unsigned n=0;
        for (auto v:iv) n+=v;
        return total()?n*100/total():0;
    }
    unsigned rank() const { return ratingFor(percent()); }
    unsigned stat(unsigned j) const {
        unsigned scaled=base[j]?(iv[j]*31+base[j]/2)/base[j]:0;
        unsigned v=(2*base[j]+scaled+training[j])*level/100;
        if (!j) return v+level+10;
        auto &t=traits[nature];
        return (v+5)*(j==t.up?110:j==t.down?90:100)/100;
    }
};
// Fit an exact aggregate target while retaining variation along each axis.
inline void distribute(Individual &a,unsigned target,Random &rng,bool legacy=false) {
    int sum=0;
    for (int j=0;j<6;j++) {
        int pct=legacy ? 25+int(a.iv[j])*75/31 : int(target)+int(rng.below(35))-17;
        if (pct>100) pct=100;
        if (pct<1) pct=1;
        a.iv[j]=(a.base[j]*pct+50)/100;
        sum+=a.iv[j];
    }
    int delta=int((a.total()*target+99)/100)-sum;
    for (int j=rng.below(6);delta;j=(j+1)%6) {
        if (delta>0 && a.iv[j]<a.base[j]) {++a.iv[j]; --delta;}
        else if (delta<0 && a.iv[j]) {--a.iv[j]; ++delta;}
    }
}
inline void rollIndividual(Individual &a,unsigned id,Random &rng) {
    unsigned k=rollRank(kinds[id].tier,rng.below(100));
    unsigned high=k==5?101:bands[k+1].floor;
    distribute(a,bands[k].floor+rng.below(high-bands[k].floor),rng);
}
inline Individual newborn(unsigned id,Random &rng) {
    Individual a;
    a.level=1; a.nature=rng.below(natures); a.female=rng.below(2);
    for (unsigned j=0;j<6;j++) {
        a.base[j]=kinds[id].base[j];
    }
    rollIndividual(a,id,rng);
    return a;
}
inline Individual offspring(unsigned id,const Individual &a,const Individual &b,Random &rng) {
    auto child=newborn(id,rng);
    child.shiny=rng.below(100)<shinyPercent;
    unsigned floor[6];
    for (int j=0;j<6;j++) {
        unsigned pair=a.base[j]+b.base[j];
        floor[j]=(pair*9+19)/20;
        unsigned maxValue=pair*11/20;
        if (maxValue<floor[j]) maxValue=floor[j]; // nearest integer for tiny values
        if (maxValue>255) maxValue=255;
        child.base[j]=floor[j]+rng.below(maxValue-floor[j]+1);
    }
    // Both parents are within the same total cap. Even after rounding, the
    // lower bounds fit. Trim only the portion above those bounds.
    unsigned total=child.total();
    for (unsigned j=rng.below(6); total>limits[kinds[id].tier]; j=(j+1)%6) {
        if (child.base[j]>floor[j]) {--child.base[j]; --total;}
    }
    rollIndividual(child,id,rng);
    return child;
}
} // namespace pixpet
