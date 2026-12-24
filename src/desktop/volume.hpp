#pragma once
#include <LittleFS.h>
#include <esp_partition.h>

namespace desk {
// Share a single mount and the same blank-volume guard across both apps.
struct SharedVolume {
    inline static bool ready=false;
    static bool mount() {
        if (ready) return true;
        auto part=esp_partition_find_first(ESP_PARTITION_TYPE_DATA,ESP_PARTITION_SUBTYPE_DATA_SPIFFS,"spiffs");
        if (!part || part->address!=0x1000000 || part->size!=0xff0000) return false;
        ready=LittleFS.begin(false,"/album",4,"spiffs");
        return ready;
    }
    static bool prepare() {
        if (ready || mount()) return true;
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
};
} // namespace desk
