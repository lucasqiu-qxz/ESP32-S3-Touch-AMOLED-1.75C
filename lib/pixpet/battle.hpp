#pragma once
#include "skills.hpp"

namespace pixpet {
constexpr unsigned mapCount=sizeof(maps)/sizeof(Habitat);
constexpr unsigned gymCount=sizeof(gyms)/sizeof(Gym);
static_assert(mapCount==6 && gymCount==12);
enum class Match { Wild, Gym, PvP };
struct Encounter {
    Match mode=Match::Wild;
    unsigned location=0;
    bool available(uint16_t badges) const {
        if (mode==Match::Wild) return location<mapCount;
        if (mode==Match::Gym) return location<gymCount && (!location || badges&(1u<<(location-1)));
        return false; // No player transport in this release.
    }
    unsigned spawn(Individual &enemy,unsigned level,Random &rng) const {
        if (mode==Match::Gym) {
            auto &g=gyms[location];
            enemy=newborn(g.pet,rng);
            enemy.level=g.level; enemy.nature=g.nature;
            distribute(enemy,g.percent,rng);
            for (auto &v:enemy.training) v=g.training;
            return g.pet;
        }
        auto &map=maps[location];
        unsigned id=map.ids[rng.below(map.count)];
        enemy=newborn(id,rng);
        unsigned center=level<map.low?map.low:level>map.high?map.high:level;
        unsigned low=center>map.low+2u?center-2:map.low;
        unsigned high=center+1<map.high?center+1:map.high;
        enemy.level=low+rng.below(high-low+1);
        return id;
    }
};
constexpr unsigned requiredXP(unsigned level) { return xpCurve.threshold+xpCurve.perLevel*level; }
constexpr unsigned victoryXP(unsigned level,unsigned rival,unsigned enemyLevel,Match mode) {
    if (level>=99 || mode==Match::PvP) return 0;
    auto &c=xpCurve;
    unsigned ratio=100*(enemyLevel+c.smoothing)/(level+c.smoothing);
    ratio=ratio<c.minRatio?c.minRatio:ratio>c.maxRatio?c.maxRatio:ratio;
    uint64_t base=c.reward+c.perEnemy*enemyLevel;
    unsigned value=base*kinds[rival].reward*ratio*(mode==Match::Gym?c.gymBonus:100)/1000000;
    return value>requiredXP(level)?requiredXP(level):value?value:1;
}
} // namespace pixpet
