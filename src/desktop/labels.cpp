#include "app.hpp"
#include "desktop_glyphs.hpp"
#include <miniz.h>

#if !DESKTOP_GLYPHS
#define U8G2_USE_LARGE_FONTS
#define U8G2_FONT_SECTION(name)
#include <font/u8g2_font_unifont_h_chinese4.h>
#endif

namespace {
using namespace desk;
const Glyph *findGlyph(unsigned code) {
    static auto glyphs=[]() -> Glyph * {
        size_t n=sizeof(packedGlyphs),size=DESKTOP_GLYPHS*sizeof(Glyph);
        auto dst=static_cast<uint8_t *>(ps_malloc(size));
        auto state=static_cast<tinfl_decompressor *>(ps_malloc(sizeof(tinfl_decompressor)));
        if (!state || !dst || !size) { free(state); free(dst); return nullptr; }
        tinfl_init(state);
        auto result=tinfl_decompress(state,packedGlyphs,&n,dst,dst,&size,
            TINFL_FLAG_PARSE_ZLIB_HEADER|TINFL_FLAG_USING_NON_WRAPPING_OUTPUT_BUF);
        free(state);
        if (result!=TINFL_STATUS_DONE || size!=DESKTOP_GLYPHS*sizeof(Glyph)) { free(dst); return nullptr; }
        return reinterpret_cast<Glyph *>(dst);
    }();
    if (!glyphs) return nullptr;
    int lo=0,hi=DESKTOP_GLYPHS;
    while (lo<hi) {
        int mid=(lo+hi)/2;
        if (glyphs[mid].code==code) return glyphs+mid;
        if (glyphs[mid].code<code) lo=mid+1;
        else hi=mid;
    }
    return nullptr;
}

uint16_t over(uint16_t a, uint16_t b, int k) {
    // 4-bit coverage. Interpolate the three RGB565 channels separately.
    int r = ((a >> 11)*(15-k) + (b >> 11)*k)/15;
    int g = (((a>>5)&63)*(15-k) + ((b>>5)&63)*k)/15;
    int bl = ((a&31)*(15-k) + (b&31)*k)/15;
    return (r<<11) | (g<<5) | bl;
}

bool smooth(int x, int y, const char *s, uint16_t color, int scale) {
    const Glyph *run[40];
    int n = 0, width = 0;
    auto p = reinterpret_cast<const uint8_t *>(s);
    while (*p) {
        unsigned ch = *p++;
        if (ch >= 128) {
            if (ch < 0xe0 || ch >= 0xf0 || !p[0] || !p[1]) return false;
            ch = ((ch & 15)<<12) | ((p[0]&63)<<6) | (p[1]&63);
            p += 2;
        }
        auto g = findGlyph(ch);
        if (!g || n == 40) return false;
        run[n++] = g;
        width += (g->width*scale+1)/2;
    }
    x -= width/2;
    y -= 9*scale;
    auto pixels = screen.getFramebuffer();
    for (int i=0; i<n; ++i) {
        const auto &g = *run[i];
        int w = (g.width*scale+1)/2;
        for (int row=0; row<18*scale; ++row) {
            if (unsigned(y+row) >= LCD_HEIGHT) continue;
            for (int col=0; col<w; ++col) {
                if (unsigned(x+col) >= LCD_WIDTH) continue;
                int pos = row*2/scale*32 + col*2/scale;
                int k = (g.data[pos/2] >> ((pos&1) ? 0 : 4)) & 15;
                if (scale == 1) {
                    k += (g.data[pos/2]&15) + (g.data[pos/2+16]>>4) + (g.data[pos/2+16]&15);
                    k = (k+2)/4;
                }
                if (!k) continue;
                auto &dst = pixels[(y+row)*LCD_WIDTH+x+col];
                dst = k == 15 ? color : over(dst,color,k);
            }
        }
        x += w;
    }
    return true;
}
} // namespace

void desk::label(int x, int y, const char *s, uint16_t color, int scale) {
#if DESKTOP_GLYPHS
    if (scale==10 && strlen(s)<=3 && strspn(s,"0123456789")==strlen(s)) {
        int total=0;
        for (auto p=s;*p;++p) total+=digitWidth[*p-'0'];
        x-=total/2;
        if (x>=0 && x+total<=LCD_WIDTH && y>=90 && y+90<=LCD_HEIGHT) {
            for (;*s;++s) {
                const uint8_t *run=digits[*s-'0'];
                int w=digitWidth[*s-'0'];
                for (int row=0;row<180;++row) {
                    auto dst=screen.getFramebuffer()+(y-90+row)*LCD_WIDTH+x;
                    for (int col=0;col<w;) {
                        int end=col+*run++,a=*run++;
                        if (!a) col=end;
                        while (col<end) { dst[col]=over(dst[col],color,a); ++col; }
                    }
                }
                x+=w;
            }
            return;
        }
        x+=total/2;
    }
#endif
    if (smooth(x, y, s, color, scale)) return;
#if DESKTOP_GLYPHS
    text(x,y,s,scale,color);
#else
    int width = 0;
    for (const unsigned char *c = reinterpret_cast<const unsigned char *>(s); *c; ++c)
        if (*c < 128) width += 8;
        else if (*c >= 192) width += 16;
    screen.setFont(u8g2_font_unifont_h_chinese4);
    screen.setUTF8Print(true);
    screen.setTextColor(color);
    screen.setTextSize(scale);
    screen.setCursor(x - width * scale / 2, y + 6 * scale);
    screen.print(s);
    screen.setFont();
#endif
}
