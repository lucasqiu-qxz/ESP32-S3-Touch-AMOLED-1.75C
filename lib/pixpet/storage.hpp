#pragma once
#include "game.hpp"

namespace pixpet {
// Compare with the preceding four bytes to compress unused skill and bond
// records. Blocks contain 1..128 repeated (high bit set) or literal bytes.
struct Storage {
    static constexpr unsigned capacity=sizeof(Save)+(sizeof(Save)+127)/128;
    uint8_t bytes[capacity];
    unsigned pack(const Save &s) {
        auto p=reinterpret_cast<const uint8_t *>(&s);
        unsigned i=0,n=0;
        while (i<sizeof s) {
            unsigned begin=i;
            auto run=[&]() {return i>=4 && i+2<sizeof s && !memcmp(p+i,p+i-4,3);};
            bool zero=run();
            while (i<sizeof s && i-begin<128 && (zero?p[i]==p[i-4]:!run())) ++i;
            bytes[n++]=(zero?128:0)|(i-begin-1);
            if (!zero) {memcpy(bytes+n,p+begin,i-begin);n+=i-begin;}
        }
        return n;
    }
    bool unpack(Save &s,unsigned n) const {
        if (n>capacity) return false;
        auto p=reinterpret_cast<uint8_t *>(&s);
        unsigned i=0,w=0;
        while (i<n) {
            unsigned tag=bytes[i++],count=(tag&127)+1;
            if (count>sizeof s-w) return false;
            if (tag&128) {
                if (w<4) return false;
                for (unsigned j=0;j<count;j++) p[w+j]=p[w+j-4];
            }
            else {
                if (count>n-i) return false;
                memcpy(p+w,bytes+i,count);i+=count;
            }
            w+=count;
        }
        if (w!=sizeof s) return false;
        if (s.format==0x50585006) {
            s.care.fraction=0;
            s.care.hungerElapsed=0;
            s.format=version;
        }
        if (s.format!=version) return false;
        s.care.hungerElapsed%=hungerSeconds;
        s.clampXP();
        s.town.retune();
        for (auto &b:s.care.hearts) {
            if (!b.level || b.level>30) return false;
            if (b.level>bondCap) b.level=bondCap;
            b.earn(0);
        }
        return s.valid();
    }
};
} // namespace pixpet
