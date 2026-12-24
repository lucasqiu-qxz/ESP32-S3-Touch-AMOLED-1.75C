#pragma once
#include "rules.hpp"
#include "../../src/desktop/calendar.hpp"

namespace pixpet {
constexpr unsigned festivalCount=sizeof(festivalNames)/sizeof(*festivalNames);
constexpr unsigned christmasEvent=16;
constexpr unsigned eventOf(unsigned id) {
    return id>=originalKinds ? festivalArt[id-originalKinds].event : kinds[id].festive ? christmasEvent : 0;
}
constexpr unsigned chance(unsigned id) {
    return festivalOdds[kinds[id].tier]/(id==8 || id==9?2:1);
}
inline unsigned festivalChoice(unsigned event,unsigned roll) {
    if (!event || event>festivalCount || roll>=100) return allKinds;
    auto &pool=festivalPools[event-1];
    for (unsigned i=0;i<pool.count;i++) {
        unsigned id=pool.ids[i];
        if (roll<chance(id)) return id;
        roll-=chance(id);
    }
    return allKinds;
}
struct FestivalDay {
    unsigned active=0, next=festivalCount, left=0;
    int month=0,day=0;
    bool open(unsigned event) const {
        return !event || (event<=festivalCount && (active & (1u<<(event-1))));
    }
    static FestivalDay on(desk::Date today) {
        FestivalDay result;
        if (!today.valid()) return result;
        int ordinal=today.day;
        auto d=today;
        while (--d.month>0) ordinal+=d.days();
        int days=365+(today.year%4==0);
        int until=days+1;
        for (unsigned i=0;i<festivalCount;i++) {
            // Jan 1 anchors the next year. Both events near the year boundary
            // have fixed dates, so circular distances handle Dec/Jan overlaps.
            int diff=(int(festivalOrdinal[today.year-2024][i])-ordinal+days)%days;
            if (diff<=int(eventLead) || days-diff<int(eventDays-eventLead))
                result.active|=1u<<i;
            if (diff<until) {until=diff;result.next=i;}
        }
        result.left=until;
        today.advance(uint64_t(until)*86400);
        result.month=today.month;result.day=today.day;
        return result;
    }
};
} // namespace pixpet
