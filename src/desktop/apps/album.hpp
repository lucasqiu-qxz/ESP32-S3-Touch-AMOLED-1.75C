#pragma once
#include "../phone.hpp"

namespace desk {
class AlbumApp final : public App {
    unsigned selected=0,frames=0,current=0;
    uint32_t offsets[96]{},length=0,revision=0,last=0;
    int progress=-1;
    uint8_t *data=nullptr;
    uint16_t *pixels=nullptr;
    bool ok=false,playing=false,pair=false,confirm=false,full=false;
    void release() { free(data); data=nullptr; frames=0; playing=ok=false; }
    void load(unsigned slot) {
        release();
        selected=slot;
        revision=gallery.revision;
        current=0;
        full=confirm=pair=false;
        if (gallery.count) {
            data=gallery.load(slot,length,offsets,frames);
            ok=gallery.frame(data,length,offsets,frames,0,pixels);
            playing=ok && frames>1;
        }
        invalidate();
    }
    void step(int d) {
        if (gallery.count) load((int(selected)+d+gallery.count)%gallery.count);
    }
public:
    void icon(Point p) override {
        screen.fillRoundRect(p.x-36,p.y-33,72,66,12,white);
        screen.fillCircle(p.x+16,p.y-16,8,gold);
        screen.fillTriangle(p.x-32,p.y+23,p.x-11,p.y-14,p.x+18,p.y+23,0x355E);
        screen.fillTriangle(p.x-4,p.y+23,p.x+15,p.y-1,p.x+31,p.y+23,0x54D7);
    }
    void enter() override {
        progress=-1;
        phone.receiver=this;
        pixels=static_cast<uint16_t *>(ps_malloc(466*466*2));
        load(gallery.count ? gallery.count-1 : 0);
        startLink();
    }
    void prepareUpload() override {
        release();
        progress=0;
        full=pair=confirm=false;
        invalidate();
    }
    void leave() override { phone.receiver=nullptr; release(); free(pixels); pixels=nullptr; stopLink(); }
    void tick(uint32_t now,bool active) override {
        if (!active) return;
        phone.poll();
        if (gallery.revision!=revision) load(gallery.count ? gallery.count-1 : 0);
        if (phone.progress()!=progress) {
            progress=phone.progress();
            if (progress>=0) { release(); pair=confirm=full=false; }
            else if (!data && gallery.count) load(selected);
            invalidate();
        }
        if (playing && !confirm && !pair && now-last>=125) {
            last=now;
            current=(current+1)%frames;
            ok=gallery.frame(data,length,offsets,frames,current,pixels);
            if (!ok) playing=false;
            invalidate();
        }
    }
    void tap(Point p) override {
        if (progress>=0) return;
        if (pair) pair=false;
        else if (confirm) {
            if (near(p,306,290,64,32) && !gallery.remove(selected)) notify("删除失败");
            confirm=false;
        } else if (!full && (p.y<95 || !gallery.count)) {
            if (!phone.up()) startLink();
            pair=true;
        } else if (full) full=false;
        else if (near(p,61,222,39,58)) step(-1);
        else if (near(p,405,222,39,58)) step(1);
        else if (near(p,313,368,61,30)) confirm=true;
        else if (near(p,157,368,80,30) && ok && frames==1) {
            bool clear=gallery.isWall(selected);
            if (!gallery.setWall(selected,clear?nullptr:pixels)) notify("设置失败");
            else notify(clear?"已恢复默认":"已设壁纸");
        } else if (frames>1 && ok) playing=!playing;
        else if (ok && p.y<338) full=true;
        invalidate();
    }
    void report() const {
        Serial.printf("ALBUM items=%u slot=%u frames=%u frame=%u decoded=%d wall=%d ap=%d\n",
           gallery.count,selected,frames,current,ok,gallery.isWall(selected),phone.up());
    }
    void draw() override {
        if (pair) return pairPage();
        if (confirm) {
            label(cx,159,"删除这条记录");
            label(cx,210,"删除后无法恢复",gold,1);
            pill(160,290,130,"取消"); pill(306,290,130,"删除",pink); return;
        }
        if (full && ok && frames==1) {
            memcpy(screen.getFramebuffer(),pixels,466*466*2); return;
        }
        if (progress>=0) {
            char s[30]; snprintf(s,sizeof(s),"接收中 %d%%",progress);
            label(cx,204,s); screen.fillRoundRect(93,258,280,12,6,tile);
            screen.fillRoundRect(93,258,max(12,progress*28/10),12,6,cyan);
            return;
        }
        label(cx,52,"手机投放",cyan);
        if (!gallery.count) {
            screen.fillRoundRect(cx-55,133,110,110,31,0x3A9A);
            icon({cx,188});
            label(cx,287,"相册还是空的");
            label(cx,328,"轻触屏幕扫码连接",soft,1);
            label(cx,364,"192.168.4.1",cyan,1); return;
        }
        char s[36];
        snprintf(s,sizeof(s),"%u / %u",selected+1,gallery.count);
        label(cx,85,s,soft,1);
        if (ok) {
            auto fb=screen.getFramebuffer();
            int w=frames>1 ? 240 : 466;
            for (int y=0;y<232;++y) {
                auto row=fb+(102+y)*466+117;
                auto src=pixels+(y*w/232)*w;
                for (int x=0;x<232;++x) row[x]=src[x*w/232];
            }
        } else label(cx,224,"读取失败",pink);
        text(61,222,"<",4); text(405,222,">",4);
        pill(157,368,156,frames>1?(playing?"暂停":"播放"):gallery.isWall(selected)?"恢复默认":"设为壁纸",cyan);
        pill(313,368,116,"删除");
    }
};
} // namespace desk
