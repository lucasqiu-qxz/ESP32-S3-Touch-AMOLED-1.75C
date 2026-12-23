#pragma once
#include <stdint.h>

namespace pixpet {
// Saved codes are ASCII or 128 + the index in this UTF-8 list. Append new
// pages without reordering the old ones. Each CJK glyph takes three bytes.
constexpr char nameChars[]=
    "小大阿宝贝仔白黑灰金银花豆糖球毛团子"
    "星月日光云雨雪风雷火水冰木山海空蓝夜"
    "萌甜开心乐欢笑福财吉安康喜美好天童真"
    "米奶茶布丁果桃橙橘莓梨瓜饼干包可咖啡"
    "旺汪狗犬喵猫熊虎狼龙兔鱼鸟鹿狐王胖帅"
    "一二三四五六七八九零圆点多奇梦灵彩虹";
constexpr unsigned nameCharCount=(sizeof(nameChars)-1)/3;
static_assert(nameCharCount<=128 && (sizeof(nameChars)-1)%54==0);
struct Nickname {
    uint8_t code[4]{};
    static bool supported(unsigned c) {
        return (c>='0' && c<='9') || (c>='a' && c<='z') ||
               (c>='A' && c<='Z') || (c>=128 && c<128+nameCharCount);
    }
    bool valid() const {
        bool end=false;
        for (auto c:code) {
            if (!c) end=true;
            else if (end || !supported(c)) return false;
        }
        return true;
    }
    bool append(unsigned c) {
        if (supported(c)) for (auto &v:code) if (!v) {v=c;return true;}
        return false;
    }
    void erase() {
        for (int i=3;i>=0;--i) if (code[i]) {code[i]=0;break;}
    }
    static int glyph(unsigned c,char *out) {
        if (!supported(c)) return 0;
        if (c<128) {out[0]=char(c);return 1;}
        for (int j=0;j<3;j++) out[j]=nameChars[(c-128)*3+j];
        return 3;
    }
    const char *display(char (&out)[13],const char *fallback) const {
        int n=0;
        for (auto c:code) n+=glyph(c,out+n);
        out[n]=0;
        return n?out:fallback;
    }
};
} // namespace pixpet
