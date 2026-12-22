#pragma once
#include "app.hpp"
#include <algorithm>
#include <LittleFS.h>
#include <Preferences.h>
#include <esp_partition.h>
#include <esp32s3/rom/tjpgd.h>

namespace desk {
// Album files consist of up to 96 length-prefixed baseline JPEG frames.
// A temporary file is only published after the complete stream is checked.
class Gallery {
    struct Decoder {
        const uint8_t *input;
        uint32_t left;
        uint16_t *pixels;
        int size;
        static UINT read(JDEC *j, BYTE *out, UINT n) {
            auto &d=*static_cast<Decoder *>(j->device);
            n=min(n,unsigned(d.left));
            if (out) memcpy(out,d.input,n);
            d.input+=n; d.left-=n;
            return n;
        }
        static UINT write(JDEC *j, void *bitmap, JRECT *r) {
            auto &d=*static_cast<Decoder *>(j->device);
            auto p=static_cast<const uint8_t *>(bitmap);
            if (r->right>=d.size || r->bottom>=d.size) return 0;
            for (int y=r->top;y<=r->bottom;++y) {
                auto row=d.pixels+y*d.size;
                for (int x=r->left;x<=r->right;++x,p+=3)
                    row[x]=RGB565(p[0],p[1],p[2]);
            }
            return 1;
        }
    };
    uint8_t *work=nullptr;
    uint16_t *wall=nullptr;
    bool ready=false;
    uint32_t wallpaper=0, nextId=1;
    static String path(uint32_t id) { return String("/d")+String(id)+".frm"; }
    bool mount() {
        if (ready) return true;
        auto part=esp_partition_find_first(ESP_PARTITION_TYPE_DATA,ESP_PARTITION_SUBTYPE_DATA_SPIFFS,"spiffs");
        if (!part || part->address!=0x1000000 || part->size!=0xff0000) return false;
        ready=LittleFS.begin(false,"/album",4,"spiffs");
        return ready;
    }
    bool prepare() {
        if (ready) return true;
        auto p=esp_partition_find_first(ESP_PARTITION_TYPE_DATA,ESP_PARTITION_SUBTYPE_DATA_SPIFFS,"spiffs");
        if (!p || p->address!=0x1000000 || p->size!=0xff0000) return false;
        // Never format an unrecognized or damaged volume.
        auto b=static_cast<uint32_t *>(malloc(4096));
        if (!b) return false;
        bool blank=true;
        for (size_t off=0;off<p->size && blank;off+=4096) {
            if (esp_partition_read(p,off,b,4096)!=ESP_OK) blank=false;
            for (int i=0;blank && i<1024;++i) if (b[i]!=UINT32_MAX) blank=false;
            if (!(off%131072)) delay(1);
        }
        free(b);
        return blank && (ready=LittleFS.begin(true,"/album",4,"spiffs"));
    }
    bool jpeg(const uint8_t *data, uint32_t len, int size, uint16_t *pixels) {
        if (len<4 || data[0]!=255 || data[1]!=216 || data[len-2]!=255 || data[len-1]!=217) return false;
        if (!work) work=static_cast<uint8_t *>(malloc(4096));
        Decoder stream{data,len,pixels,size};
        JDEC dec{};
        if (!work || jd_prepare(&dec,Decoder::read,work,4096,&stream)!=JDR_OK ||
            dec.width!=size || dec.height!=size) return false;
        return !pixels || jd_decomp(&dec,Decoder::write,0)==JDR_OK;
    }
    bool index(const uint8_t *bytes, uint32_t len, uint32_t *offsets, unsigned &count) {
        uint32_t pos=0;
        count=0;
        while (pos<len) {
            if (count>=96 || len-pos<4) return false;
            uint32_t n;
            memcpy(&n,bytes+pos,4);
            pos+=4;
            if (!n || n>len-pos || n>512*1024) return false;
            offsets[count++]=pos;
            pos+=n;
        }
        return count>0;
    }
    bool setWallId(uint32_t value) {
        Preferences prefs;
        if (!prefs.begin("album")) return false;
        bool saved=prefs.putUInt("wall",value)==sizeof(value);
        prefs.end();
        if (saved) wallpaper=value;
        return saved;
    }
public:
    static constexpr unsigned maxBytes=3*1024*1024, capacity=96;
    uint32_t ids[capacity]{}, revision=0;
    unsigned count=0;
    void begin() {
        if (!mount()) return;
        auto dir=LittleFS.open("/");
        for (auto f=dir.openNextFile();f && count<capacity;f=dir.openNextFile()) {
            unsigned long id=0;
            if (sscanf(f.name(),"d%lu.frm",&id)!=1 || !id || path(id)!=f.path()) continue;
            ids[count++]=id;
            nextId=max(nextId,uint32_t(id+1));
        }
        std::sort(ids,ids+count);
        Preferences prefs;
        if (prefs.begin("album",true)) {
            wallpaper=prefs.getUInt("wall",0);
            prefs.end();
        }
        if (wallpaper) {
            auto f=LittleFS.open(path(wallpaper));
            if (!f || f.size()>512*1024+4 || f.size()<=4) return;
            auto raw=static_cast<uint8_t *>(ps_malloc(f.size()));
            auto dst=static_cast<uint16_t *>(ps_malloc(466*466*2));
            if (raw && dst && f.read(raw,f.size())==f.size() && jpeg(raw+4,f.size()-4,466,dst)) wall=dst;
            else free(dst);
            free(raw);
        }
    }
    bool save(const uint8_t *bytes,uint32_t len) {
        if (count>=capacity || !len || len>maxBytes) return false;
        uint32_t starts[96];
        unsigned n;
        if (!index(bytes,len,starts,n)) return false;
        auto tmp=static_cast<uint16_t *>(ps_malloc(466*466*2));
        if (!tmp) return false;
        bool valid=true;
        for (unsigned i=0;i<n && valid;++i) {
            uint32_t end=i+1<n ? starts[i+1]-4 : len;
            valid=jpeg(bytes+starts[i],end-starts[i],n==1?466:240,i==0?tmp:nullptr);
        }
        free(tmp);
        if (!valid || !prepare()) return false;
        if (LittleFS.exists("/dial.tmp")) LittleFS.remove("/dial.tmp");
        if (LittleFS.totalBytes()<LittleFS.usedBytes()+len+65536 || LittleFS.exists(path(nextId))) return false;
        auto f=LittleFS.open("/dial.tmp","w");
        if (!f) return false;
        bool ok=true;
        for (size_t pos=0;pos<len && ok;pos+=16384) {
            size_t nbytes=min(size_t(16384),size_t(len-pos));
            ok=f.write(bytes+pos,nbytes)==nbytes;
            delay(1);
        }
        f.close();
        if (!ok || !LittleFS.rename("/dial.tmp",path(nextId))) {
            LittleFS.remove("/dial.tmp");
            return false;
        }
        ids[count++]=nextId++;
        ++revision;
        return true;
    }
    uint8_t *load(unsigned slot,uint32_t &len,uint32_t *starts,unsigned &frames) {
        if (slot>=count || !ready) return nullptr;
        auto f=LittleFS.open(path(ids[slot]));
        if (!f || !f.size() || f.size()>maxBytes) return nullptr;
        len=f.size();
        auto p=static_cast<uint8_t *>(ps_malloc(len));
        if (p && f.read(p,len)==len && index(p,len,starts,frames)) return p;
        free(p);
        return nullptr;
    }
    bool frame(const uint8_t *data,uint32_t len,uint32_t *starts,unsigned n,unsigned i,uint16_t *dst) {
        if (!dst || !data || i>=n) return false;
        uint32_t end=i+1<n ? starts[i+1]-4 : len;
        return jpeg(data+starts[i],end-starts[i],n==1?466:240,dst);
    }
    bool isWall(unsigned i) const { return i<count && ids[i]==wallpaper; }
    bool setWall(unsigned i,const uint16_t *pixels) {
        if (i>=count) return false;
        if (pixels && !wall) wall=static_cast<uint16_t *>(ps_malloc(466*466*2));
        if ((pixels && !wall) || !setWallId(pixels ? ids[i] : 0)) return false;
        if (pixels) memcpy(wall,pixels,466*466*2);
        else { free(wall); wall=nullptr; }
        layoutChanged();
        return true;
    }
    bool remove(unsigned i) {
        if (i>=count || (isWall(i) && !setWall(i,nullptr)) || !LittleFS.remove(path(ids[i]))) return false;
        for (unsigned j=i+1;j<count;++j) ids[j-1]=ids[j];
        --count; ++revision;
        return true;
    }
    bool background() const {
        if (!wall || !wallpaper) return false;
        auto dst=screen.getFramebuffer();
        for (int i=0;i<466*466;++i) {
            unsigned a=wall[i];
            dst[i]=((a>>1)&0x7bef)+((a>>2)&0x39e7);
        }
        return true;
    }
};
inline Gallery gallery;
} // namespace desk
