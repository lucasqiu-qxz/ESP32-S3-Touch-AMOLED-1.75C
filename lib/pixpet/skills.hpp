#pragma once
#include "rules.hpp"

namespace pixpet {
struct SkillSet {
    uint8_t id[4]={0,emptyMove,emptyMove,emptyMove};
    bool has(unsigned m) const {
        for (auto x:id) if (x==m) return true;
        return false;
    }
    bool valid() const {
        if (id[0]>=moveCount) return false;
        for (unsigned i=0;i<4;i++) {
            if (id[i]==emptyMove) continue;
            if (id[i]>=moveCount) return false;
            for (unsigned j=0;j<i;j++) if (id[i]==id[j]) return false;
        }
        return true;
    }
    bool put(unsigned m) {
        if (m>=moveCount || has(m)) return false;
        for (auto &x:id) if (x==emptyMove) {x=m; return true;}
        return false;
    }
    void atLevel(unsigned level,unsigned count=moveCount) {
        *this=SkillSet{};
        for (unsigned lv=2;lv<=level;lv++)
            for (unsigned i=1;i<count;i++) if (moves[i].level==lv && !put(i)) {
                for (unsigned j=0;j<3;j++) id[j]=id[j+1];
                id[3]=i;
            }
    }
};
inline unsigned drawSkill(unsigned tier,Random &rng) {
    unsigned pool[moveCount],n=0;
    for (unsigned i=1;i<moveCount;i++) if (moves[i].tier==tier) pool[n++]=i;
    return n?pool[rng.below(n)]:emptyMove;
}
// The mallet lands once per accepted tap. Velocity is measured between
// successful hits, so a rejected touch never prolongs the cooldown.
struct Rhythm {
    static constexpr unsigned interval=260, comboWindow=700;
    uint32_t last=0,spoken=0;
    unsigned combo=0,blocked=0;
    bool started=false,warning=false;
    const char *line=nullptr;
    bool tap(uint32_t now,unsigned nature,Random &rng) {
        auto dt=now-last;
        if (started && dt<interval) {
            ++blocked;
            if (!warning || !line || now-spoken>=500) {warning=true;line=speech[nature][10+rng.below(3)];spoken=now;}
            return false;
        }
        combo=started && dt<=comboWindow ? combo+1 : 1;
        last=now; started=true;
        if ((!line || now-spoken>1300) && rng.below(100)<28) {
            warning=false; line=speech[nature][rng.below(10)]; spoken=now;
        }
        return true;
    }
};
} // namespace pixpet
