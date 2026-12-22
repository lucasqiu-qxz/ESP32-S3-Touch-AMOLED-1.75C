#pragma once
#include "layout.hpp"
#include "scanout.hpp"
#include <miniz.h>

namespace desk {
constexpr int frameBytes = LCD_WIDTH * LCD_HEIGHT * sizeof(uint16_t);

class Home {
    // Store pixels in the panel's byte order. A moving frame never passes
    // through the PSRAM canvas or the GFX per-pixel byte swap loop.
    static constexpr int slots = ((count+3)/4 < 3 ? (count+3)/4 : 3);
    uint16_t *cache[slots]{};
    int tags[slots]{};
    static constexpr int rows = 8;
    uint16_t *stripe = nullptr;
    int offset = 0, target = 0, start = 0;
    uint32_t began = 0;
    bool settling = false, partial = false;
    uint32_t samples = 0, firstFrame = 0;
    int held = -1, edge = 0, origin = -1;
    Point finger{};
    uint32_t edgeAt = 0;
    bool turned = false;

    static Point center(int slot) {
        return {cx + (slot % 2 ? 91 : -91), slot < 2 ? 124 : 294};
    }
    static Point badge(int slot) {
        auto p = center(slot);
        return {p.x+43, p.y-39};
    }
    static uint16_t blend(uint16_t a, uint16_t b, unsigned mix) {
        unsigned inv = 255 - mix;
        return ((((a >> 11) * inv + (b >> 11) * mix) / 255) << 11)
             | (((((a >> 5) & 63) * inv + ((b >> 5) & 63) * mix) / 255) << 5)
             | (((a & 31) * inv + (b & 31) * mix) / 255);
    }
    static void landscape() {
        if (gallery.background()) return;
        // Midnight sky, dusk and three layers of mountain silhouettes.
        for (int y = 0; y < LCD_HEIGHT; ++y) {
            uint16_t c = y < 166 ? blend(0x0086, 0x29D1, y*255/166)
                       : y < 262 ? blend(0x29D1, 0xB370, (y-166)*255/96) : 0xB370;
            screen.drawFastHLine(0, y, LCD_WIDTH, c);
        }
        unsigned seed = 319;
        for (int i = 0; i < 104; ++i) {
            seed = seed * 1664525u + 1013904223u;
            int x = seed % LCD_WIDTH, y = (seed >> 16) % 184;
            screen.drawPixel(x, y, soft);
            if (i % 11 == 0) screen.drawPixel(x+1, y, white);
        }
        screen.fillCircle(cx, 239, 22, RGB565(255, 199, 141));
        constexpr int ridge[][11] = {
            {226,212,230,249,242,257,237,223,241,215,227},
            {252,245,270,252,272,292,266,277,250,235,254},
            {310,282,293,315,303,328,306,280,297,277,314}
        };
        constexpr uint16_t color[] = {0x514F, 0x20EE, 0x0846};
        for (int i = 0; i < 3; ++i) {
            for (int x = 0; x < LCD_WIDTH; ++x) {
                int k = x/47, t = x%47;
                int y = (ridge[i][k]*(47-t) + ridge[i][k+1]*t)/47 + (x*17 % 7)/3;
                screen.drawFastVLine(x, y, LCD_HEIGHT-y, color[i]);
            }
        }
    }
    const uint32_t *images[count]{};
    void unpackIcons() {
        auto state=static_cast<tinfl_decompressor *>(ps_malloc(sizeof(tinfl_decompressor)));
        for (int i=0;i<count;++i) {
            auto &src=apps[i].icon;
            images[i]=src.pixels;
            if (!src.packed || !state) continue;
            size_t len=src.length, bytes=112*112*4;
            auto dst=static_cast<uint8_t *>(ps_malloc(bytes));
            if (!dst) continue;
            tinfl_init(state);
            auto result=tinfl_decompress(state,src.packed,&len,dst,dst,&bytes,
                TINFL_FLAG_PARSE_ZLIB_HEADER|TINFL_FLAG_USING_NON_WRAPPING_OUTPUT_BUF);
            if (result==TINFL_STATUS_DONE && bytes==112*112*4)
                images[i]=reinterpret_cast<const uint32_t *>(dst);
            else { free(dst); Serial.printf("ICON error %s\n",apps[i].id); }
        }
        free(state);
    }
    void icon(const Entry &entry, Point p) {
        auto pixels=images[&entry-apps];
        if (!pixels) {
            screen.fillRoundRect(p.x-54, p.y-54, 108, 108, 32, entry.color);
            if (entry.glyph) label(p.x, p.y, entry.glyph, white, 4);
            else entry.app.icon(p);
            return;
        }
        uint16_t *dst = screen.getFramebuffer();
        for (int y = -56; y < 56; ++y) {
            for (int x = -56; x < 56; ++x) {
                uint32_t argb = pixels[(y+56)*112+x+56];
                unsigned alpha = argb >> 24;
                if (!alpha) continue;
                auto &pixel = dst[(p.y+y)*LCD_WIDTH+p.x+x];
                uint16_t rgb = RGB565(argb >> 16, argb >> 8, argb & 255);
                pixel = alpha == 255 ? rgb : blend(pixel, rgb, alpha);
            }
        }
    }
    int dropAt() const {
        int tile = (finger.y >= 226 ? 2 : 0) + (finger.x >= cx);
        return min(page*4+tile,layout.size()-1);
    }
    void paint(int which, bool edit = false) {
        landscape();
        if (edit) {
            screen.fillRoundRect(cx-55,14,110,44,22,cyan);
            label(cx,36,"完成",base);
        } else label(cx, 37, "我的应用", white, 1);
        for (int i = 0; i < 4 && which*4+i < layout.size(); ++i) {
            int slot=which*4+i, index=layout.at(slot);
            auto &entry = apps[index];
            Point p = center(i);
            if (edit && held >= 0 && slot == dropAt())
                screen.fillRoundRect(p.x-67,p.y-62,134,127,38,cyan);
            if (edit && held==slot) {
                screen.fillRoundRect(p.x-55,p.y-54,110,108,32,tile);
                continue;
            }
            icon(entry, p);
            label(p.x, p.y+80, entry.name, base);
            label(p.x, p.y+79, entry.name);
            if (edit && !layout.locked(index)) {
                auto b=badge(i);
                screen.fillCircle(b.x,b.y,20,base);
                screen.fillCircle(b.x,b.y,18,0xE1C8);
                for(int k=-1;k<=1;++k) {
                    screen.drawLine(b.x-7+k,b.y-7,b.x+7+k,b.y+7,white);
                    screen.drawLine(b.x-7+k,b.y+7,b.x+7+k,b.y-7,white);
                }
            }
        }
        int pages=layout.pages();
        int step = min(40, 220 / pages);
        for (int i = 0; i < pages; ++i) {
            int x = cx + (2*i-pages+1)*step/2;
            if (i == which) screen.fillRoundRect(x-14, 423, 29, 11, 5, white);
            else screen.fillCircle(x, 428, 5, soft);
        }
        if (edit && held>=0) {
            Point p{constrain(finger.x,58,LCD_WIDTH-58),constrain(finger.y-18,58,LCD_HEIGHT-58)};
            screen.fillRoundRect(p.x-58,p.y-58,116,116,34,white);
            icon(apps[layout.at(held)],p);
        }
    }
    int adjacent(int dx) const {
        return (page + (dx < 0 ? 1 : layout.pages()-1)) % layout.pages();
    }
    uint16_t *lookup(int wanted) {
        for (int i=0; i<slots; ++i)
            if (tags[i] == wanted) return cache[i];
        // Keep the current page and both of its neighbors when possible.
        int use = 0;
        for (int i=0; i<slots; ++i) {
            if (tags[i] < 0) { use = i; break; }
            if (tags[i] != page && tags[i] != adjacent(-1) && tags[i] != adjacent(1)) {
                use = i; break;
            }
        }
        paint(wanted);
        auto fb = screen.getFramebuffer();
        for (int j = 0; j < LCD_WIDTH*LCD_HEIGHT; ++j) cache[use][j] = __builtin_bswap16(fb[j]);
        tags[use] = wanted;
        return cache[use];
    }
    void transfer(int shift, bool moving, bool finish) {
        const auto here = lookup(page);
        const auto next = shift ? lookup(adjacent(shift)) : here;
        const auto left = shift < 0 ? here : next;
        const auto right = shift < 0 ? next : here;
        const int split = shift < 0 ? LCD_WIDTH+shift : shift;
        const int top = moving ? 66 : 0, end = moving ? 392 : LCD_HEIGHT;
        auto copy = [&](uint16_t *dst, int y, int h) {
            if (!split) {
                memcpy(dst, right + y*LCD_WIDTH, h*LCD_WIDTH*2);
            } else {
                for (int line = 0; line < h; ++line, dst+=LCD_WIDTH) {
                    int row = (y+line)*LCD_WIDTH;
                    memcpy(dst, left + row + LCD_WIDTH - split, split*2);
                    memcpy(dst + split, right + row, (LCD_WIDTH-split)*2);
                }
            }
        };
        bool sent=false;
        if (moving && scan.available()) {
            auto errors=scan.errors;
            scan.send(top,end,copy);
            sent=scan.errors==errors;
        }
        if (!sent) for (int y=top;y<end;y+=rows) {
            int h=min(rows,end-y);
            copy(stripe,y,h);
            amoled::panel.draw16bitBeRGBBitmap(0,y,stripe,LCD_WIDTH,h);
        }
        if (finish) {
            // Only update the page dots. The title and footer never slide.
            for (int y=420; y<436; y+=rows) {
                memcpy(stripe,here+y*LCD_WIDTH,rows*LCD_WIDTH*2);
                amoled::panel.draw16bitBeRGBBitmap(0,y,stripe,LCD_WIDTH,rows);
            }
        }
    }
public:
    Scanout scan;
    int page = 0;
    bool dirty = true, editing = false;
    unsigned frameUs = 0;
    void refresh() {
        for (int &tag : tags) tag=-1;
        page=min(page,layout.pages()-1);
        dirty=true;
    }
    void begin() {
        unpackIcons();
        stripe = static_cast<uint16_t *>(heap_caps_malloc(rows*LCD_WIDTH*2, MALLOC_CAP_DMA | MALLOC_CAP_INTERNAL));
        for (int i=0; i<slots; ++i) {
            tags[i] = -1;
            cache[i] = static_cast<uint16_t *>(ps_malloc(frameBytes));
            if (!cache[i] || !stripe) {
                for (auto &ptr: cache) { free(ptr); ptr = nullptr; }
                free(stripe);
                stripe = nullptr;
                return;
            }
        }
        scan.begin();
        lookup(0);
        if (layout.pages() > 1) lookup(1);
        if (layout.pages() > 2) lookup(layout.pages()-1);
    }
    void snapshot() { paint(page, editing); }
    void present(Area rect) {
        if (!stripe) { screen.flush(); return; }
        auto fb = screen.getFramebuffer();
        int lines = (rows*LCD_WIDTH / rect.w) & ~1;
        for (int y = rect.y; y < rect.y+rect.h; y += lines) {
            int height = min(lines, rect.y+rect.h-y);
            for (int j=0; j<height; ++j) {
                auto src = fb + (y+j)*LCD_WIDTH + rect.x;
                auto dst = stripe + j*rect.w;
                for (int x=0; x<rect.w; ++x) dst[x] = __builtin_bswap16(src[x]);
            }
            amoled::panel.draw16bitBeRGBBitmap(rect.x,y,stripe,rect.w,height);
        }
    }
    int hit(Point p) const {
        for (int i = 0; i < 4 && page*4+i < layout.size(); ++i) {
            auto pos=center(i);
            if (near(p,pos.x,pos.y+15,73,78)) return page*4+i;
        }
        return -1;
    }
    bool busy() const { return settling; }
    bool holding() const { return held>=0; }
    bool pick(Point p) {
        int index=hit(p);
        if (index<0) return false;
        editing=dirty=true;
        held=index;
        origin=page;
        finger=p;
        edge=0;
        turned=false;
        return true;
    }
    void carry(Point p, uint32_t now) {
        if (held<0) return;
        if (p.x!=finger.x || p.y!=finger.y) dirty=true;
        finger=p;
        int dir = p.x<46 ? -1 : p.x>LCD_WIDTH-46 ? 1 : 0;
        if (dir!=edge) { edgeAt=now; edge=dir; }
        if (edge && layout.pages()>1 && now-edgeAt>=500) {
            page=adjacent(-edge);
            edgeAt=now;
            dirty=turned=true;
        }
    }
    void drop(bool moved) {
        if (held<0) return;
        int from=held;
        held=-1;
        if (moved || turned) layout.move(from,dropAt());
        else page=origin;
        dirty=true;
    }
    void editTap(Point p) {
        int slot=hit(p);
        if (slot>=0) {
            Point b=badge(slot%4);
            if (near(p,b.x,b.y,26,26)) layout.toggle(layout.at(slot));
        } else if (p.y>=400) {
            int step=min(40,220/layout.pages());
            for (int i=0;i<layout.pages();++i) {
                int x=cx+(2*i-layout.pages()+1)*step/2;
                if (abs(p.x-x)<=step/2) { page=i; break; }
            }
        } else editing=false;
        dirty=true;
    }
    void drag(int dx) {
        if (layout.pages()<2 || !stripe || editing) return;
        offset=constrain(dx,1-LCD_WIDTH,LCD_WIDTH-1)/2*2;
        partial=dirty=true;
    }
    void release(int dx) {
        if (layout.pages()<2) return;
        target = abs(dx)>=56 ? (dx<0 ? -LCD_WIDTH : LCD_WIDTH) : 0;
        if (!stripe || editing) {
            if (target) { page=adjacent(target); dirty=true; }
            return;
        }
        if (!target && !offset) return;
        start=offset;
        began=millis();
        samples=0;
        settling=partial=dirty=true;
    }
    void finishSlide() {
        if (!settling) return;
        if (target) page=adjacent(target);
        offset=0;
        settling=false;
        dirty=true;
        partial=false;
    }
    void draw(bool overlay) {
        dirty=false;
        bool finish=false;
        if (settling) {
            uint32_t us=micros();
            if (!samples) firstFrame=us;
            else frameUs=(us-firstFrame)/samples;
            ++samples;
            float t=min(1.f,(millis()-began)/190.f);
            offset=target+2*int((start-target)*(1-t)*(1-t)*.5f);
            if (t>=1) {
                finishSlide();
                partial=true;
                dirty=false;
                finish=true;
                Serial.printf("PAGE %d frames=%lu mean_us=%u tx_us=%lu\n",page+1,
                    (unsigned long)samples,frameUs,(unsigned long)scan.duration);
            } else dirty=true;
        }
        if (overlay || editing || !stripe) {
            paint(page, editing);
            if (!overlay) present({});
        } else transfer(offset,partial||settling,finish);
        partial=false;
    }
};
} // namespace desk
