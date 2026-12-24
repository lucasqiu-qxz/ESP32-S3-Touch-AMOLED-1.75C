#pragma once
#include "rules.hpp"

namespace pixpet {
constexpr unsigned lots=6, buildingCount=sizeof(buildings)/sizeof(*buildings);
struct Town {
    uint8_t type[lots]{},level[lots]{};
    uint32_t seconds[lots]{},work[lots]{};
    unsigned price(unsigned i) const {return landPrice+landStep*i;}
    const Stage &stage(unsigned i) const {
        return buildings[type[i]].stages[level[i]?level[i]-1:0];
    }
    unsigned nextLevel(unsigned i,unsigned id) const {return type[i]==id?level[i]+1:1;}
    bool build(unsigned i,unsigned id,uint64_t &money) {
        if (i>=lots || id>=buildingCount || work[i] || (type[i]?id<2:id!=1)) return false;
        unsigned next=nextLevel(i,id);
        if (next>maxBuildingLevel) return false;
        const auto &plan=buildings[id].stages[next-1];
        unsigned cost=id==1?price(i):plan.fee;
        if (money<cost) return false;
        money-=cost;
        if (id!=type[i]) {type[i]=id;level[i]=0;seconds[i]=0;}
        work[i]=plan.seconds;
        return true;
    }
    unsigned bonus(unsigned axis) const {
        unsigned value=0;
        for (unsigned i=0;i<lots;i++)
            if (axis && level[i] && buildings[type[i]].axis==axis) value+=stage(i).bonus;
        return value;
    }
    uint64_t daily() const {
        uint64_t result=0;
        for (unsigned i=0;i<lots;i++) {
            auto period=buildings[type[i]].period;
            if (period && level[i] && !work[i]) result+=uint64_t(stage(i).output)*(86400/period);
        }
        return result;
    }
    // Wall time carries through completion. A tap only shortens the active timer.
    bool produce(unsigned i,unsigned dt,uint64_t &money) {
        if (i>=lots || type[i]<2) return false;
        bool done=false;
        if (work[i]) {
            if (dt<work[i]) {work[i]-=dt;return false;}
            dt-=work[i];work[i]=0;
            ++level[i];done=true;
        }
        auto period=buildings[type[i]].period;
        if (!period) return done;
        uint64_t total=uint64_t(seconds[i])+dt;
        seconds[i]=total%period;
        uint64_t pay=(total/period)*stage(i).output;
        money+=pay>tokenLimit-money?tokenLimit-money:pay;
        return done || pay;
    }
    bool accelerate(unsigned i,uint64_t &money) {
        if (i>=lots) return false;
        return produce(i,work[i] && work[i]<tapSeconds?work[i]:tapSeconds,money);
    }
    bool valid() const {
        for (unsigned i=0;i<lots;i++) {
            if (type[i]>=buildingCount || level[i]>maxBuildingLevel || work[i]>10000000 ||
                (work[i] && level[i]>=maxBuildingLevel)) return false;
            if ((type[i]>=2)!=bool(level[i] || work[i])) return false;
            auto period=buildings[type[i]].period;
            if (seconds[i] && (!level[i] || seconds[i]>=period)) return false;
        }
        return true;
    }
    void retune() {
        for (unsigned i=0;i<lots;i++) if (type[i]<buildingCount) {
            if (level[i]>maxBuildingLevel) level[i]=maxBuildingLevel;
            if (level[i]==maxBuildingLevel) work[i]=0;
            auto period=buildings[type[i]].period;
            if (period && seconds[i]>=period) seconds[i]=period-1;
        }
    }
};
} // namespace pixpet
