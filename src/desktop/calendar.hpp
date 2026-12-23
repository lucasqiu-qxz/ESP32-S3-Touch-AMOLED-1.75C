#pragma once
#include <stdint.h>

namespace desk {
// Civil time supplied by the user or the local phone. Do not infer a day
// from firmware timestamps or keep celebrating Dec 25 after a cold reboot.
struct Date {
    int year=2026,month=1,day=1,hour=0,minute=0,second=0;
    int days() const {
        constexpr int len[]={31,28,31,30,31,30,31,31,30,31,30,31};
        return len[month-1]+(month==2 && year%4==0 && (year%100 || year%400==0));
    }
    bool valid() const {
        return year>=2024 && year<=2099 && month>=1 && month<=12 && day>=1 && day<=days()
            && hour>=0 && hour<24 && minute>=0 && minute<60 && second>=0 && second<60;
    }
    void advance(uint64_t elapsed) {
        elapsed+=hour*3600+minute*60+second;
        second=elapsed%60;
        minute=elapsed/60%60;
        hour=elapsed/3600%24;
        for (auto left=elapsed/86400;left;--left) {
            if (++day<=days()) continue;
            day=1;
            if (++month>12) {month=1; ++year;}
        }
    }
    bool holiday() const { return month==12 && day==25; }
};
struct Calendar {
    Date date;
    bool known=false;
    uint64_t since=0;
    bool set(Date d,uint64_t now) {
        if (!d.valid()) return false;
        date=d; since=now; known=true;
        return true;
    }
    bool parse(const char *digits,uint64_t now) {
        int parts[7]{};
        int n=0;
        for (;*digits;++digits,++n) {
            if (n>=14 || *digits<'0' || *digits>'9') return false;
            parts[n/2]=parts[n/2]*10+(*digits-'0');
        }
        return n==14 && set({parts[0]*100+parts[1],parts[2],parts[3],parts[4],parts[5],parts[6]},now);
    }
    Date at(uint64_t now) const {
        Date d=date;
        if (known && now>=since) d.advance((now-since)/1000000);
        return d;
    }
};
inline Calendar localCalendar;
} // namespace desk
