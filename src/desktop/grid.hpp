#pragma once

namespace desk {
struct Point { int x, y; };

// All coordinates refer to the same 466-pixel panel, including edit mode.
struct Grid {
    int items;
    constexpr int pages() const { return (items + 3) / 4; }
    constexpr int onPage(int page) const {
        int left = items - 4*page;
        return page < 0 || left <= 0 ? 0 : left > 4 ? 4 : left;
    }
    constexpr Point center(int slot) const {
        int n = onPage(slot / 4), i = slot % 4;
        bool single = n == 1 || (n == 3 && i == 2);
        return {single ? 233 : i%2 ? 324 : 142, n <= 2 ? 204 : i < 2 ? 124 : 294};
    }
    constexpr Point badge(int slot) const {
        auto p = center(slot);
        return {p.x+43, p.y-39};
    }
    int hit(int page, Point p) const {
        for (int i=0; i<onPage(page); ++i) {
            int slot = 4*page+i;
            auto c = center(slot);
            if (p.x>=c.x-73 && p.x<=c.x+73 && p.y>=c.y-62 && p.y<=c.y+100) return slot;
        }
        return -1;
    }
    int nearest(int page, Point p) const {
        int slotUnderFinger=hit(page,p);
        if (slotUnderFinger>=0) return slotUnderFinger;
        int found = -1, best = 2*466*466;
        for (int i=0; i<onPage(page); ++i) {
            int slot=page*4+i;
            auto c=center(slot);
            int x=c.x-p.x, y=c.y-p.y;
            int d=x*x+y*y;
            if (d<best) { best=d; found=slot; }
        }
        return found;
    }
};
} // namespace desk
