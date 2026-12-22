#pragma once
#include "../app.hpp"
#include "clips.hpp"

namespace desk {
// TIFF uses MSB-first LZW and changes code width one entry earlier than GIF.
class Lzw {
    uint16_t prefix[4096];
    uint8_t suffix[4096], stack[4096];
public:
    bool decode(const clips::Strip &strip, int bits, bool tiff, uint8_t *dst) {
        const int clear = 1<<bits;
        int width = bits+1, next = clear+2, last = -1;
        uint8_t first = 0;
        uint32_t pos = 0, out = 0;
        while (pos+width <= strip.size*8) {
            unsigned index = pos/8;
            uint32_t a = strip.bytes[index], b = index+1 < strip.size ? strip.bytes[index+1] : 0;
            uint32_t c = index+2 < strip.size ? strip.bytes[index+2] : 0;
            uint32_t word = tiff ? ((a<<16)|(b<<8)|c) >> (24-width-(pos&7))
                                 : (a|(b<<8)|(c<<16)) >> (pos&7);
            int code = word & ((1<<width)-1);
            pos += width;
            if (code == clear) { width = bits+1; next = clear+2; last = -1; continue; }
            if (code == clear+1) break;
            if (code > next || (last < 0 && code >= clear)) return false;
            int cur = code, depth = 0;
            if (cur == next) { stack[depth++] = first; cur = last; }
            while (cur >= clear) {
                if (cur < clear+2 || cur >= next || depth >= 4095) return false;
                stack[depth++] = suffix[cur];
                cur = prefix[cur];
            }
            first = cur;
            stack[depth++] = first;
            if (out+depth > strip.pixels) return false;
            while (depth) dst[out++] = stack[--depth];
            if (last >= 0 && next < 4096) {
                prefix[next] = last;
                suffix[next++] = first;
                if (width < 12 && next + int(tiff) == (1<<width)) ++width;
            }
            last = code;
            if (out == strip.pixels) return true;
        }
        return out == strip.pixels;
    }
};

class AnimationApp final : public App {
    static constexpr int size = 240;
    Lzw *decoder = nullptr;
    uint8_t *indices = nullptr;
    bool gif = false, playing = true, ok = false;
    unsigned frame = 0, loops = 0;
    uint32_t nextAt = 0, hash = 2166136261u, complete = 0;
    const clips::Frame &current() const { return gif ? clips::gif[frame] : clips::tiff[frame]; }
    unsigned length() const { return gif ? std::size(clips::gif) : std::size(clips::tiff); }
    void unpack() {
        const auto &f = current();
        unsigned pos = 0;
        ok = decoder && indices;
        for (unsigned i=0; i<f.count && ok; ++i) {
            auto &s = f.strips[i];
            ok = s.pixels <= size*size-pos && decoder->decode(s, f.bits, !gif, indices+pos);
            pos += s.pixels;
        }
        if (!ok || pos != size*size) {
            ok = playing = false;
            Serial.printf("CLIP decode failed format=%s frame=%u\n", gif?"GIF":"TIF", frame);
        } else if (!loops) {
            for (int i=0; i<size*size; ++i) hash = (hash ^ indices[i])*16777619u;
            if (frame+1 == length()) complete = hash;
        }
    }
    void select(bool useGif) {
        gif = useGif;
        playing = true;
        frame = loops = complete = 0;
        hash = 2166136261u;
        unpack();
        nextAt = millis() + current().ms;
        invalidate();
    }
public:
    void icon(Point p) override {
        screen.fillCircle(p.x,p.y,35,white);
        screen.fillTriangle(p.x-9,p.y-18,p.x-9,p.y+18,p.x+19,p.y,0x72FD);
    }
    void enter() override {
        decoder = new (std::nothrow) Lzw;
        indices = static_cast<uint8_t *>(ps_malloc(size*size));
        select(false);
    }
    void leave() override {
        delete decoder;
        decoder = nullptr;
        free(indices);
        indices = nullptr;
    }
    void tap(Point p) override {
        if (near(p, 122, 363, 47, 31)) select(false);
        else if (near(p, 344, 363, 47, 31)) select(true);
        else if (ok && (near(p, cx, 363, 51, 31) || near(p, cx, 200, 120, 120))) {
            playing = !playing;
            nextAt = millis()+current().ms;
            invalidate();
        }
    }
    void tick(uint32_t now, bool active) override {
        if (!active || !playing || int32_t(now-nextAt)<0) return;
        if (++frame == length()) { frame = 0; ++loops; }
        unpack();
        nextAt = now+current().ms;
        if (ok) invalidateArea(112, 78, 242, 246);
        else invalidate();
    }
    void report() const {
        Serial.printf("CLIP format=%s frame=%u loops=%u playing=%d ok=%d checksum=%08lx\n",
                      gif?"GIF":"TIF", frame, loops, playing, ok, (unsigned long)complete);
    }
    void draw() override {
        label(cx, 46, gif ? "彩带" : "星环");
        if (ok) {
            auto fb = screen.getFramebuffer();
            auto colors = current().palette;
            for (int y=0; y<size; ++y) {
                auto row = fb + (y+80)*LCD_WIDTH + cx - size/2;
                auto src = indices + y*size;
                for (int x=0; x<size; ++x) row[x] = colors[src[x]];
            }
            screen.fillRect(113, 321, (frame+1)*size/length(), 3, cyan);
        } else label(cx, 200, "解码失败", pink);
        pill(122, 363, 92, "TIF", gif ? tile : cyan);
        pill(cx, 363, 102, playing ? "暂停" : "播放");
        pill(344, 363, 92, "GIF", gif ? cyan : tile);
    }
};
} // namespace desk
