#pragma once
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <cstring>

namespace desk {
struct Ride {
    double metres=0, seconds=0;
    float top=0;
    uint32_t fixes=0;
    float average() const { return seconds>0 ? metres*3.6/seconds : 0; }
};

class Trip {
    double stamp=-1;
    uint32_t arrived=0;
    bool valid=false;
public:
    struct Sample { uint32_t elapsedMs; uint16_t tenths; uint16_t accuracy; };
    static constexpr unsigned capacity=7200;
    Sample *samples=nullptr;
    Ride ride;
    float kmh=0;
    bool fresh(uint32_t now) const { return valid && now-arrived<3500; }
    void disconnect() { valid=false; stamp=-1; kmh=0; }
    void clear() { disconnect(); ride={}; }
    // Each timestamp represents one location fix, regardless of HTTP retries.
    // Do not interpolate through a pause, bad fix or disconnected phone.
    bool ingest(const char *query, uint32_t now) {
        double v=-1, t=-1, a=-1;
        unsigned mask=0;
        while (*query) {
            char key=*query++;
            if (*query++!='=') return false;
            char *end=nullptr;
            double value=strtod(query,&end);
            if (end==query || (*end && (*end!='&' || !end[1]))) return false;
            if (key=='v' && !(mask&1)) { v=value; mask|=1; }
            else if (key=='t' && !(mask&2)) { t=value; mask|=2; }
            else if (key=='a' && !(mask&4)) { a=value; mask|=4; }
            else return false;
            query=end;
            if (*query) ++query;
        }
        if (mask!=7 || !std::isfinite(t) || t<0 || t>1e8) return false;
        if (t==stamp || (t<stamp && now-arrived<3500)) return false;
        if (!std::isfinite(v) || !std::isfinite(a) || v<0 || v>100 || a<=0 || a>35) {
            valid=false;
            return false;
        }
        double dt=t-stamp;
        float next=v<0.5 ? 0.f : v*3.6;
        if (fresh(now) && dt>0 && dt<=3.5) {
            ride.metres+=(kmh+next)*dt/7.2;
            ride.seconds+=dt;
        }
        valid=true;
        stamp=t;
        arrived=now;
        kmh=next;
        if (next>ride.top) ride.top=next;
        if (samples) samples[ride.fixes%capacity]={
            uint32_t(ride.seconds*1000+0.5),uint16_t(kmh*10+0.5f),uint16_t(a+0.5)};
        ++ride.fixes;
        return true;
    }
};
} // namespace desk
