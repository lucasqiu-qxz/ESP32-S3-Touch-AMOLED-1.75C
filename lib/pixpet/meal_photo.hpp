#pragma once
#include <stdint.h>
#include <string.h>

namespace pixpet {
// One volatile cutout. Zero is transparent, other pixels are RGB332.
struct MealPhoto {
    static constexpr int side=24;
    uint8_t pixels[side*side]{};
    bool ready=false;
    bool receive(const uint8_t *data,unsigned len) {
        if (!data || len!=sizeof(pixels)) return false;
        for (unsigned i=0;i<len;i++) if (data[i]) {
            memcpy(pixels,data,len);
            return ready=true;
        }
        return false;
    }
};
inline MealPhoto photo;
} // namespace pixpet
