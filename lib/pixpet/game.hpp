#pragma once
#include "battle.hpp"
#include "nickname.hpp"
#include <stddef.h>
#include <string.h>
#include <memory>
#include "activities.hpp"

namespace pixpet {
inline void add(uint32_t &value, uint32_t amount) {
    value += amount > UINT32_MAX-value ? UINT32_MAX-value : amount;
}

struct Walker {
    float gravity=9.6f;
    uint32_t peak=0, previous=0;
    bool armed=false;
    uint8_t chain=0;
    int sample(float magnitude,uint32_t now) {
        gravity+=(magnitude-gravity)*.045f;
        float swing=magnitude-gravity;
        if (now-previous>1450) chain=0;
        if (armed && now-peak>480) armed=false;
        if (!armed && swing>1.22f && now-previous>265) { peak=now; armed=true; }
        if (!armed || swing>-.36f || now-peak<45) return 0;
        previous=now; armed=false;
        if (chain<3) return ++chain==3 ? 3 : 0;
        return 1;
    }
};


struct Legacy {
    uint32_t format,tokens,steps,walked,minutes,redeemed,hatched,wins,sessions,remaining;
    uint16_t owned;
    uint8_t active,eggs,duration,level[8];
};
static_assert(sizeof(Legacy)==56);

constexpr uint32_t version=0x50585007;
template<unsigned N> struct Records {
    uint32_t format=version;
    uint32_t steps=0,walked=0,minutes=0,redeemed=0,hatched=0,wins=0,sessions=0,remaining=0;
    uint32_t lucky=0,unlucky=0,streak=0,tens=0,knocks=0,births=0;
    uint64_t tokens=0;
    uint8_t active=0,slot=0,eggs[3]={1,0,0},duration=3,count[N]{};
    Individual pets[N][stock]{};
    uint8_t pending=species;
    Individual extra{};
    // In Records<12>, the v2 prefix ends here.
    alignas(8) SkillSet skills[N][stock]{};
    uint32_t seen=0;
    uint16_t inventory[32]{};
    uint16_t experience[N][stock]{},gymBadges=0;
    unsigned xp() const {return experience[active][slot];}
    uint8_t learning=emptyMove;
    alignas(8) Nickname names[N][stock]{};
};
using OldSave=Records<species>;
static_assert(offsetof(OldSave,skills)==2144 && offsetof(OldSave,names)==2648 && sizeof(OldSave)==2936);
template<unsigned N> struct SharedRecords : Records<N> {
    uint32_t claimed=0;
    uint16_t accessories[hatCount]{};
    uint8_t worn[N][stock]{};
};
struct Save5 : SharedRecords<originalKinds> {
    struct {
        uint32_t day;
        uint8_t attempts,interrupted,fullness[2],love[2],qty[4],undated;
    } care{};
    struct {uint8_t type[6];uint16_t seconds[6];} town{};
};
static_assert(sizeof(Save5)==3528);
enum class Purchase { Ok, Locked, Closed, NoPhoto, Full, Poor, Owned, Invalid };
struct Save : SharedRecords<allKinds> {
    Care care;
    Town town;
    uint8_t collection[(outfitCount+7)/8]{};
    uint8_t limitedOverflow=0;
    unsigned index() const {return petSlot(active,slot);}
    unsigned fullness() const {return care.fullness[index()];}
    const char *mood() const {return moods[moodIndex(fullness())];}
    unsigned rate() const {return has(active)?moodRates[moodIndex(fullness())]:100;}
    uint64_t knockBase() const {return 1ULL+knocks/knockStep;}
    uint64_t income(uint64_t base) const {return (base*rate()+care.fraction)/100;}
    uint64_t credit(uint64_t base) {
        uint64_t value=base*rate()+care.fraction;
        uint64_t amount=value/100;
        if (amount>tokenLimit-tokens) amount=tokenLimit-tokens;
        tokens+=amount;
        care.fraction=tokens==tokenLimit?0:value%100;
        return amount;
    }
    bool produce(unsigned i,unsigned seconds,bool tap=false) {
        uint64_t base=0;
        bool changed=tap?town.accelerate(i,base):town.produce(i,seconds,base);
        if (base) credit(base);
        return changed;
    }
    const Bond &bond() const {return care.hearts[index()];}
    bool owns(unsigned i) const {
        if (i<hatCount) return accessories[i];
        i-=hatCount;
        return i<outfitCount && outfits[i].name && (collection[i/8]&(1u<<(i%8)));
    }
    Purchase purchase(bool clothing,unsigned i,const FestivalDay &today) {
        if (!has(active) || i>=(clothing?outfitCount:foodCount)) return Purchase::Invalid;
        const auto &o=clothing?outfits[i]:menuFood[i];
        if (!o.name) return Purchase::Invalid;
        if (!today.open(o.event) || (clothing && o.event)) return Purchase::Closed;
        if (bond().level<o.level) return Purchase::Locked;
        if (clothing && owns(i+hatCount)) return Purchase::Owned;
        if (!clothing && i==photoId && !photo.ready) return Purchase::NoPhoto;
        if (!clothing && care.qty[i]>255-o.pack) return Purchase::Full;
        if (tokens<o.price) return Purchase::Poor;
        tokens-=o.price;
        if (clothing) collection[i/8]|=1u<<(i%8);
        else care.qty[i]+=o.pack;
        return Purchase::Ok;
    }
    bool import5(const Save5 &old) {
        if (old.format!=0x50585005 || old.active>=originalKinds || old.pending>species || old.care.attempts>10) return false;
        copyRecords<originalKinds>(old);
        claimed=old.claimed;
        memcpy(accessories,old.accessories,sizeof old.accessories);
        memcpy(worn,old.worn,sizeof old.worn);
        format=version;
        care.day=old.care.day;care.attempts=old.care.attempts;care.undated=old.care.undated;
        care.interrupted=old.care.interrupted;care.challenger=petSlot(pigId,0);
        memcpy(care.qty,old.care.qty,sizeof old.care.qty);
        for (unsigned i=0;i<2;i++) {
            if (old.care.love[i]>100) return false;
            auto j=petSlot(duckId+i,0);
            care.fullness[j]=old.care.fullness[i];
            care.hearts[j].earn(old.care.love[i]);
        }
        for (unsigned i=0;i<lots;i++) {
            unsigned id=old.town.type[i];
            if (id>8 || old.town.seconds[i]>=900) return false;
            town.type[i]=id;
            town.level[i]=id>=2;
            town.seconds[i]=uint64_t(old.town.seconds[i])*buildings[id].period/900;
        }
        clampXP();
        return valid();
    }
    bool hidden() const {return privatePet(active) && has(active);}
    unsigned hat() const {return worn[active][slot];}
    bool wear(unsigned i) {
        if (!has(active) || !owns(i)) return false;
        auto &item=worn[active][slot];
        item=item==i+1?0:i+1;return true;
    }
    unsigned drawHat(unsigned grade,Random &rng) {
        if (grade>=3 || tokens<prices[grade]) return hatCount;
        unsigned i=2*quality(grade,rng.below(100))+rng.below(2);
        if (accessories[i]==UINT16_MAX) return hatCount;
        tokens-=prices[grade];++accessories[i];return i;
    }
    Claim redeem(unsigned code,Random &rng,const Gift *&reward) {
        reward=nullptr;
        if (code==repeatGold.code) {
            if (tokens>tokenLimit-gold) return Claim::WalletFull;
            tokens+=gold;
            reward=&repeatGold;
            return Claim::Success;
        }
        for (auto &g:gifts) if (g.code==code) {
            if (claimed&(1u<<g.bit)) return Claim::Used;
            if (learning!=emptyMove || pending!=species ||
                (g.qty && inventory[g.book]>UINT16_MAX-g.qty) ||
                (g.pet<allKinds && count[g.pet]>=stock)) return Claim::Full;
            if (g.pet<allKinds) {
                unsigned i=count[g.pet]++;
                pets[g.pet][i]=newborn(g.pet,rng);
                initMoves(g.pet,i);choose(g.pet,i);
            }
            if (g.qty) {inventory[g.book]+=g.qty;discover(g.book);}
            claimed|=1u<<g.bit;
            reward=&g;
            return Claim::Success;
        }
        return Claim::Invalid;
    }
    // Copy the common prefix and each sized array. Keep new species at defaults.
    template<unsigned N> void copyRecords(const Records<N> &old) {
        static_assert(offsetof(Records<N>,count)==offsetof(Records<allKinds>,count));
        memcpy(static_cast<void *>(static_cast<Records<allKinds> *>(this)),&old,
               offsetof(Records<N>,count)+sizeof(old.count));
        memcpy(pets,old.pets,sizeof(old.pets));
        pending=old.pending;extra=old.extra;
        memcpy(skills,old.skills,sizeof(old.skills));
        memcpy(inventory,old.inventory,sizeof(inventory));seen=old.seen;
        memcpy(experience,old.experience,sizeof(old.experience));
        gymBadges=old.gymBadges;learning=old.learning;
        memcpy(names,old.names,sizeof(old.names));
    }
    bool importOld(const OldSave &old,unsigned revision) {
        if (revision<2 || revision>4 || old.format!=0x50585000+revision || old.active>=species || old.pending>species) return false;
        copyRecords(old);
        if (revision==2) return migrateV2();
        if (revision==3) return migrateV3();
        format=version;clampXP();return valid();
    }
    const char *displayName(char (&out)[13]) const {
        return names[active][slot].display(out,kinds[active].name);
    }
    bool rename(const Nickname &name) {
        if (!has(active) || !name.valid()) return false;
        names[active][slot]=name;
        return true;
    }
    SkillSet &equipped() {return skills[active][slot];}
    const SkillSet &equipped() const {return skills[active][slot];}
    bool known(unsigned m) const {return m<moveCount && (seen&(uint32_t(1)<<m));}
    void discover(unsigned m) {if (m<moveCount) seen|=uint32_t(1)<<m;}
    unsigned books() const {
        unsigned n=0;
        for (auto qty:inventory) n+=qty;
        return n;
    }
    unsigned lottery(unsigned tier,Random &rng) {
        if (tier>=3 || tokens<prices[tier]) return emptyMove;
        unsigned m=drawSkill(quality(tier,rng.below(100)),rng);
        if (m>=moveCount || inventory[m]==UINT16_MAX) return emptyMove;
        ++inventory[m]; tokens-=prices[tier]; discover(m);
        return m;
    }
    bool equip(unsigned index,unsigned m) {
        if (learning!=emptyMove || !has(active) || index>=4 || m>=moveCount ||
            !inventory[m] || equipped().has(m)) return false;
        --inventory[m]; equipped().id[index]=m; discover(m);
        return true;
    }
    bool finishLesson(unsigned index) {
        if (learning>=moveCount || index>4 || !has(active)) return false;
        if (index<4) equipped().id[index]=learning;
        learning=emptyMove; return true;
    }
    unsigned levelUp() {
        if (!has(active) || current().level>=99 || learning!=emptyMove) return emptyMove;
        ++current().level;
        for (unsigned m=1;m<moveCount;m++) if (moves[m].level==current().level && !equipped().has(m)) {
            discover(m);
            if (!equipped().put(m)) learning=m;
            return m;
        }
        return emptyMove;
    }
    void initMoves(unsigned id,unsigned i,unsigned count=moveCount) {
        names[id][i]={}; worn[id][i]=0;
        care.fullness[petSlot(id,i)]=0;
        care.hearts[petSlot(id,i)]={};
        experience[id][i]=0;
        skills[id][i].atLevel(pets[id][i].level,count);
        for (auto m:skills[id][i].id) discover(m);
    }
    bool migrateV3() {
        if (format!=0x50585003 || (seen>>v3MoveCount)) return false;
        clampXP();
        format=version;
        return valid();
    }
    bool migrateV2() {
        if (format!=0x50585002 || pending>species) return false;
        Random rng(0xad123b77);
        auto convert=[&](unsigned id,Individual &a) {
            unsigned sum=0;
            for (auto x:a.iv) {if (x>31) return false; sum+=x;}
            unsigned tier=kinds[id].tier;
            unsigned lo=bands[tier==0?0:tier==1?2:3].floor;
            unsigned hi=tier==0?bands[4].floor-1:tier==1?bands[5].floor-1:100;
            distribute(a,lo+sum*(hi-lo)/186,rng,true);
            return a.valid(id);
        };
        for (unsigned i=0;i<species;i++) {
            if (count[i]>stock) return false;
            for (unsigned j=0;j<count[i];j++) {
                if (!convert(i,pets[i][j])) return false;
                initMoves(i,j,v3MoveCount);
            }
        }
        if (pending<species && !convert(pending,extra)) return false;
        format=version;
        return valid();
    }
    bool has(unsigned id) const { return id<allKinds && count[id]; }
    unsigned collected() const {
        unsigned n=0;
        for (unsigned i=0;i<allKinds;i++) if (!privatePet(i) && count[i]) ++n;
        return n;
    }
    Individual &current() { return pets[active][slot]; }
    const Individual &current() const { return pets[active][slot]; }
    // Tuning the level curve must not invalidate existing V3 records.
    void clampXP() {
        for (unsigned i=0;i<allKinds;i++) for (unsigned j=0;j<stock;j++) {
            unsigned level=pets[i][j].level;
            auto &xp=experience[i][j];
            if (level>=99) xp=0;
            else if (xp>=requiredXP(level)) xp=requiredXP(level)-1;
        }
    }
    bool valid() const {
        if (format!=version || gymBadges>=(1u<<gymCount) || tokens>tokenLimit || walked>steps || redeemed>minutes ||
            active>=allKinds || slot>=stock || ((collected() || count[duckId] || count[pigId]) && slot>=count[active]) ||
            duration>=sizeof(durations) || remaining>durations[duration]*60000u ||
            limitedOverflow>1 || pending>=allKinds || pending==pigId ||
            (limitedOverflow && !kinds[pending].festive) ||
            (pending!=species && (count[pending]!=stock || !extra.valid(pending)))) return false;
        if (learning!=emptyMove && (!has(active) || !known(learning) || equipped().has(learning) ||
            equipped().has(emptyMove) || pending!=species)) return false;
        if (uint64_t(seen)>>moveCount) return false;
        for (unsigned i=0;i<32;i++) if (inventory[i] && !known(i)) return false;
        for (auto n:eggs) if (n>99) return false;
        unsigned gifted=0;
        for (auto &g:gifts) if (g.pet<species && (claimed&(1u<<g.bit))) ++gifted;
        if (uint64_t(hatched)+gifted<collected() || !town.valid() || !care.valid()) return false;
        for (unsigned i=0;i<allKinds;i++) {
            if (count[i]>stock) return false;
            for (unsigned j=0;j<count[i];j++) {
                auto item=worn[i][j];
                if (item && !owns(item-1)) return false;
                if (experience[i][j]>=requiredXP(pets[i][j].level) || !pets[i][j].valid(i) ||
                    !skills[i][j].valid() || !names[i][j].valid()) return false;
                for (auto m:skills[i][j].id) if (m!=emptyMove && !known(m)) return false;
            }
        }
        return true;
    }
    bool migrate(const Legacy &s) {
        if (s.format!=0x50585001 || s.active>=8 || s.owned>255 || s.tokens>999999) return false;
        for (unsigned i=0;i<8;i++)
            if (bool(s.owned&(1u<<i))!=(s.level[i]!=0) || s.level[i]>99) return false;
        steps=s.steps; walked=s.walked; minutes=s.minutes; redeemed=s.redeemed; hatched=s.hatched;
        wins=s.wins; sessions=s.sessions; remaining=s.remaining; duration=s.duration;
        tokens=s.tokens; eggs[0]=s.eggs; active=s.active;
        Random rng(0x32a15ed^s.steps^s.wins);
        for (unsigned i=0;i<8;i++) if (s.level[i]) {
            pets[i][0]=newborn(i,rng); pets[i][0].level=s.level[i]; count[i]=1; initMoves(i,0,v3MoveCount);
        }
        return valid();
    }
    uint32_t stepCredit() const { return (steps-walked)/stepRate; }
    uint64_t focusCredit() const { return uint64_t(minutes-redeemed)*minuteReward; }
    uint32_t exchangeUnits(bool focus) const {
        if (tokens>=tokenLimit) return 0;
        uint64_t room=((tokenLimit-tokens)*100-care.fraction)/((focus?minuteReward:1)*rate());
        uint32_t units=focus?minutes-redeemed:stepCredit();
        return units>room?room:units;
    }
    uint64_t exchange(bool focus) {
        uint32_t units=exchangeUnits(focus);
        if (!units) return 0;
        if (focus) redeemed+=units;
        else walked+=units*stepRate;
        return credit(uint64_t(units)*(focus?minuteReward:1));
    }
    bool knock() {
        if (!has(active) || tokens>=tokenLimit) return false;
        credit(knockBase());
        if (knocks<UINT32_MAX && ++knocks%snackEvery==0 && care.qty[0]<255) ++care.qty[0];
        return true;
    }
    bool buy(unsigned tier) {
        if (tier>=3 || tokens<prices[tier] || eggs[tier]>=99) return false;
        tokens-=prices[tier]; ++eggs[tier]; return true;
    }
    bool choose(unsigned id,unsigned index=0) {
        if (learning!=emptyMove || id>=allKinds || index>=count[id]) return false;
        active=id; slot=index; return true;
    }
    bool hatch(unsigned egg,Random &rng) {
        if (learning!=emptyMove || pending!=species || egg>=3 || !eggs[egg]) return false;
        --eggs[egg];
        unsigned tier=quality(egg,rng.below(100)),id=drawKind(tier,rng);
        if (egg==0 && tier==2) add(lucky,1);
        if (egg==2 && tier==0) add(unlucky,1);
        return receivePet(id,rng,false);
    }
    unsigned dressPool(unsigned event,uint8_t *ids,bool missingOnly) const {
        if (!event || event>festivalCount) return 0;
        unsigned n=0;
        for (unsigned i=0;i<outfitCount;i++)
            if (outfits[i].event==event && (!missingOnly || !owns(i+hatCount))) ids[n++]=i;
        return n;
    }
    Purchase drawDress(unsigned event,const FestivalDay &day,Random &rng,unsigned &id) {
        if (!event || !day.open(event)) return Purchase::Closed;
        uint8_t ids[6];
        unsigned n=dressPool(event,ids,true);
        if (!n) return Purchase::Owned;
        if (tokens<dressPrice) return Purchase::Poor;
        id=ids[rng.below(n)];
        tokens-=dressPrice;
        collection[id/8]|=1u<<(id%8);
        return Purchase::Ok;
    }
    bool festivalDraw(unsigned event,const FestivalDay &day,Random &rng) {
        if (!event || !day.open(event) || learning!=emptyMove || pending!=species || tokens<festivalPrice) return false;
        unsigned id=festivalChoice(event,rng.below(100));
        if (id>=allKinds) return false;
        tokens-=festivalPrice;
        return receivePet(id,rng,true);
    }
private:
    bool receivePet(unsigned id,Random &rng,bool limited) {
        add(hatched,1);
        auto pet=newborn(id,rng);
        if (count[id]==stock) {pending=id; extra=pet;limitedOverflow=limited;}
        else {
            unsigned index=count[id]++;
            pets[id][index]=pet; initMoves(id,index); choose(id,index);
        }
        return true;
    }
public:
    bool resolve(unsigned index) {
        if (pending==species || pending>=allKinds || index>stock) return false;
        if (index==stock) {
            uint32_t amount=limitedOverflow?festivalRefund:salvage[kinds[pending].tier];
            if (tokens==tokenLimit || income(amount)>tokenLimit-tokens) return false;
            credit(amount);
        } else {
            pets[pending][index]=extra; initMoves(pending,index); choose(pending,index);
        }
        extra=Individual{}; pending=species;limitedOverflow=0;
        return true;
    }
    bool reroll(Random &rng) {
        if (!has(active) || tokens<natureCost) return false;
        auto &a=current();
        a.nature=(a.nature+1+rng.below(natures-1))%natures;
        tokens-=natureCost;
        return true;
    }
    bool train(unsigned j) {
        if (!has(active) || j>=6 || tokens<trainingCost) return false;
        auto &a=current();
        if (a.training[j]>=63 || a.trained()>=127 || UINT32_MAX-a.spent<trainingCost) return false;
        tokens-=trainingCost; a.spent+=trainingCost; ++a.training[j];
        return true;
    }
    bool pairable(unsigned id,unsigned a,unsigned b) const {
        return id<allKinds && a<count[id] && b<count[id] && pets[id][a].female!=pets[id][b].female;
    }
    bool breed(unsigned id,unsigned a,unsigned b,Random &rng) {
        if (learning!=emptyMove || pending!=species || !pairable(id,a,b)) return false;
        auto &group=pets[id];
        uint64_t refund=uint64_t(group[a].spent)+group[b].spent;
        if (refund>tokenLimit-tokens) return false;
        auto child=offspring(id,group[a],group[b],rng);
        unsigned low=a<b?a:b,high=a<b?b:a;
        group[low]=child; initMoves(id,low);
        for (unsigned i=high;i+1<count[id];i++) {
            names[id][i]=names[id][i+1]; worn[id][i]=worn[id][i+1];
            care.fullness[petSlot(id,i)]=care.fullness[petSlot(id,i+1)];
            care.hearts[petSlot(id,i)]=care.hearts[petSlot(id,i+1)];
            experience[id][i]=experience[id][i+1];
            group[i]=group[i+1]; skills[id][i]=skills[id][i+1];
        }
        experience[id][count[id]-1]=0;
        care.fullness[petSlot(id,count[id]-1)]=0;
        care.hearts[petSlot(id,count[id]-1)]={};
        names[id][count[id]-1]={}; worn[id][count[id]-1]=0;
        skills[id][count[id]-1]=SkillSet{};
        group[--count[id]]=Individual{};
        choose(id,low); tokens+=refund; add(births,1);
        return true;
    }
};
static_assert(sizeof(Save)==16832,"Check save6 migration and storage budget.");

struct Focus {
    bool running=false;
    uint32_t last=0;
    void start(Save &s,uint32_t now) {
        if (!s.remaining) s.remaining=durations[s.duration]*60000u;
        last=now;
        running=true;
    }
    bool tick(Save &s,uint32_t now) {
        if (!running) return false;
        uint32_t delta=now-last;
        last=now;
        uint32_t before=(s.remaining+59999)/60000;
        s.remaining=delta<s.remaining ? s.remaining-delta : 0;
        add(s.minutes,before-(s.remaining+59999)/60000);
        if (s.remaining) return false;
        running=false;
        add(s.sessions,1);
        return true;
    }
};

struct Condition {
    Effect effect=Effect::None;
    uint8_t percent=0,left=0;
    unsigned strength(Effect type) const {return effect==type?percent:0;}
    void tick() {
        if (left && !--left) *this={};
    }
    void apply(unsigned id,bool positive) {
        if (id>=moveCount || !moves[id].turns) return;
        auto &m=moves[id];
        if (positive==(m.effect==Effect::Boost || m.effect==Effect::Guard))
            *this={m.effect,m.percent,m.turns};
    }
};
struct Fighter {
    Individual a;
    SkillSet skills;
    unsigned hp=0,pp[4]{};
    Condition buff,debuff;
    unsigned healed=0,poisoned=0,tower[5]{};
    void start(const Individual &v,const SkillSet &set) {
        for (auto &v:tower) v=0;
        buff={}; debuff={}; healed=poisoned=0;
        a=v; skills=set; hp=a.stat(0);
        for (int i=0;i<4;i++) pp[i]=skills.id[i]<moveCount?moves[skills.id[i]].pp:0;
    }
    bool usable() const {return pp[0]||pp[1]||pp[2]||pp[3];}
    unsigned use(unsigned index) {
        if (!usable()) return emptyMove;
        --pp[index];
        return skills.id[index];
    }
    // Convert HP to a comparable scale for vitality-based moves.
    unsigned force(unsigned axis) const {
        if (axis>=1 && axis<=4) return (a.stat(axis)*(100+tower[axis])+50)/100;
        return axis?a.stat(axis):a.stat(0)-a.level-5;
    }
    unsigned speed() const {return a.stat(5)*(100-debuff.strength(Effect::Slow));}
    // Resolve both actions with the same round's modifiers. A new condition
    // refreshes/replaces its slot. Poison ticks immediately, then once per round.
    unsigned finishRound(unsigned own,unsigned incoming) {
        buff.tick();
        if (debuff.effect!=Effect::Poison) debuff.tick();
        buff.apply(own,true);
        debuff.apply(incoming,false);
        if (debuff.effect!=Effect::Poison) return 0;
        poisoned=(a.stat(0)*debuff.percent+99)/100;
        if (poisoned>hp) poisoned=hp;
        hp-=poisoned;
        debuff.tick();
        return poisoned;
    }
    unsigned strike(Fighter &target,unsigned move,Random &rng) {
        unsigned damage=1;
        if (move<moveCount) {
            const auto &m=moves[move];
            if (!m.power) return 0;
            unsigned ratio=force(m.attack)*100/target.force(m.resist);
            ratio=ratio<60?60:ratio>160?160:ratio;
            unsigned bonus=a.nature==m.nature?110:100;
            unsigned spread=95+rng.below(11);
            // Power 20 removes about one fifth of a peer's HP.
            uint64_t hit=uint64_t(a.stat(0))*m.power*ratio*bonus*spread;
            hit=hit*(100+buff.strength(Effect::Boost))/100;
            hit=hit*(100-debuff.strength(Effect::Weaken))/100;
            hit=hit*(100-target.buff.strength(Effect::Guard))/100;
            damage=(hit+50000000)/100000000;
            if (!damage) damage=1;
        }
        if (damage>target.hp) damage=target.hp;
        target.hp-=damage;
        if (move<moveCount && moves[move].effect==Effect::Drain && hp<a.stat(0)) {
            healed=(damage*moves[move].percent+99)/100;
            if (healed>a.stat(0)-hp) healed=a.stat(0)-hp;
            hp+=healed;
        }
        return damage;
    }
};
struct Duel {
    Fighter me,foe;
    Encounter match;
    unsigned earned=0;
    bool promoted=false,firstMine=false,secondActed=false;
    unsigned rival=0,round=0,dealt=0,taken=0,lastMine=emptyMove,lastFoe=emptyMove,learned=emptyMove;
    bool over() const { return !me.hp || !foe.hp; }
    bool start(const Save &s,Random &rng,Encounter choice={}) {
        *this=Duel{};
        if (!s.has(s.active) || s.learning!=emptyMove || !choice.available(s.gymBadges)) return false;
        match=choice;
        me.start(s.current(),s.equipped());
        for (unsigned j=1;j<=4;j++) me.tower[j]=s.town.bonus(j);
        Individual enemy;
        rival=match.spawn(enemy,me.a.level,rng);
        SkillSet set;set.atLevel(enemy.level);
        foe.start(enemy,set);
        return true;
    }
    bool play(Save &s,unsigned index,Random &rng) {
        if (!s.has(s.active) || s.learning!=emptyMove || over() || index>=4 ||
            (me.usable()? !me.pp[index] : index!=0)) return false;
        unsigned options[4],n=0;
        for(unsigned i=0;i<4;i++) if (foe.pp[i]) options[n++]=i;
        unsigned other=n?options[rng.below(n)]:0;
        ++round; dealt=taken=0; lastMine=lastFoe=emptyMove;
        me.healed=foe.healed=me.poisoned=foe.poisoned=0;
        auto attack=[&]() {
            lastMine=me.use(index); dealt=me.strike(foe,lastMine,rng);
        };
        auto reply=[&]() {
            lastFoe=foe.use(other); s.discover(lastFoe); taken=foe.strike(me,lastFoe,rng);
        };
        firstMine=me.speed()>=foe.speed();
        if (firstMine) attack(); else reply();
        secondActed=!over();
        if (secondActed) {if (firstMine) reply(); else attack();}
        if (!over()) {
            taken+=me.finishRound(lastMine,lastFoe);
            dealt+=foe.finishRound(lastFoe,lastMine);
        }
        if (!foe.hp && me.hp) {
            add(s.wins,1);
            if (match.mode==Match::Gym) s.gymBadges|=1u<<match.location;
            earned=victoryXP(me.a.level,rival,foe.a.level,match.mode);
            auto &xp=s.experience[s.active][s.slot];
            xp+=earned;
            if (xp>=requiredXP(me.a.level)) {
                xp-=requiredXP(me.a.level); promoted=true;
                learned=s.levelUp();
                if (s.current().level==99) xp=0;
            }
            add(s.streak,1);
            if (s.streak%10==0) add(s.tens,1);
        } else if (!me.hp) s.streak=0;
        return true;
    }
};

enum Metric { Eggs, Dogs, Steps, Minutes, Sessions, Wins, Lucky, Unlucky, TenWins };
struct Badge {
    const char *title;
    Metric metric;
    uint32_t goal;
    uint32_t value(const Save &s) const {
        switch (metric) {
            case Eggs: return s.hatched;
            case Dogs: return s.collected();
            case Steps: return s.steps;
            case Minutes: return s.minutes;
            case Sessions: return s.sessions;
            case Wins: return s.wins;
            case Lucky: return s.lucky;
            case Unlucky: return s.unlucky;
            case TenWins: return s.streak;
        }
        return 0;
    }
    unsigned times(const Save &s) const {
        if (metric==TenWins) return s.tens;
        return metric==Dogs ? unsigned(value(s)>=goal) : value(s)/goal;
    }
};
constexpr Badge badges[]={
    {"初次见面",Eggs,1}, {"小小旅人",Steps,1000},
    {"心无旁骛",Minutes,25}, {"旗开得胜",Wins,1},
    {"三位伙伴",Dogs,3}, {"专注达人",Sessions,10},
    {"万步足迹",Steps,10000}, {"全员到齐",Dogs,species},
    {"我是欧皇",Lucky,1}, {"我是黑鬼",Unlucky,1},
    {"一夫当关",TenWins,10}, {"百战百胜",Wins,100}
};
constexpr unsigned badgeCount=sizeof(badges)/sizeof(Badge);
constexpr int frameRank(unsigned n) { return !n?-1:n<10?0:n<50?1:n<100?2:3; }
inline unsigned unlocked(const Save &s) {
    unsigned n=0;
    for (auto &badge:badges) if (badge.times(s)) ++n;
    return n;
}

inline __attribute__((noinline)) bool selfTest() {
    std::unique_ptr<Save> scratch(new(std::nothrow) Save);
    if (!scratch) return false;
    auto &s=*scratch;
    Random rng(1127);
    if (!s.valid() || !s.hatch(0,rng) || s.hatch(0,rng) || s.buy(0)) return false;
    s.care.fullness[s.index()]=moodStarts[3];
    Walker w;
    for (unsigned t=1000;t<106000;t+=500) {
        w.sample(11.9f,t);
        add(s.steps,w.sample(8.f,t+120));
    }
    if (s.steps!=210 || s.exchange(false)!=21*s.rate()/100 || s.exchange(false) || s.walked!=210) return false;
    for (unsigned i=0;i<79;i++) {
        auto expected=s.tokens+s.income(1+i/knockStep);
        if (!s.knock() || s.tokens!=expected) return false;
    }
    s.tokens=prices[0];
    if (!s.buy(0) || !s.hatch(0,rng) || s.tokens || s.hatched!=2) return false;
    Focus f;
    s.care.fullness[s.index()]=moodStarts[3];
    s.duration=0;
    f.start(s,UINT32_MAX-999);
    auto reward=s.income(minuteReward);
    if (f.tick(s,58999) || !f.tick(s,59000) || f.tick(s,61000) ||
        s.exchange(true)!=reward || s.exchange(true) || s.redeemed!=1) return false;
    Duel d; d.start(s,rng); d.foe.hp=1;
    if (d.play(s,3,rng) || !d.play(s,0,rng)) return false;
    return s.valid() && s.wins==1 && !d.play(s,0,rng) && unlocked(s)>=2;
}
} // namespace pixpet
