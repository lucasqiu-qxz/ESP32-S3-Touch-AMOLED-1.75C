#pragma once
#include "app.hpp"
#include "desktop_features.hpp"
#include <WiFi.h>
#include <esp_netif.h>
#include <esp_timer.h>
#include <esp_wifi.h>
#include <esp_wifi_ap_get_sta_list.h>
#include <atomic>
#include <lwip/sockets.h>
#include <Preferences.h>
#if DESK_ALBUM
#include "gallery.hpp"
#if DESK_PET
#include "../../lib/pixpet/meal_photo.hpp"
#endif
#endif
#if DESK_SPEED
#include "trip.hpp"
#endif
#include <qrcode.h>
#include "phone_profile.hpp"

namespace desk {
#if DESK_SPEED
inline Trip trip;
#endif
class PhoneLink {
    // The phone may switch between a saved network and an app-specific MAC.
    // Do not let an old association occupy the only slot during that switch.
    static constexpr int maxStations=3;
    inline static std::atomic<unsigned> joins{0}, grants{0}, leaves{0}, lastReason{0};
    static void onWifiEvent(arduino_event_id_t id,arduino_event_info_t info) {
        if (id==ARDUINO_EVENT_WIFI_AP_STACONNECTED) ++joins;
        if (id==ARDUINO_EVENT_WIFI_AP_STAIPASSIGNED) ++grants;
        if (id==ARDUINO_EVENT_WIFI_AP_STADISCONNECTED) {
            ++leaves;
            lastReason=info.wifi_ap_stadisconnected.reason;
        }
    }
    unsigned stations=0, addressed=0, repairs=0, handshakes=0;
    uint32_t checked=0,waiting=0,seen=0,repairedAt=0;
    bool recovered=false, remote=false, linked=false;
    // Local time is independent of location quality and trip history.
    int64_t clockAt=-1;
    unsigned secondsOfDay=0;
    bool syncClock(const char *digits,bool minutesOnly=false) {
        if (!*digits) return false;
        unsigned value=0;
        for (;*digits;++digits) {
            if (*digits<'0' || *digits>'9') return false;
            value=value*10+(*digits-'0');
            if (value>=(minutesOnly?1440u:86400u)) return false;
        }
        // Legacy fixes carry only HH:MM. Don't restart the minute on every fix.
        if (minutesOnly && minute()==value) return true;
        secondsOfDay=minutesOnly ? value*60 : value;
        clockAt=esp_timer_get_time();
        return true;
    }
    static bool dhcpRunning() {
        esp_netif_dhcp_status_t state;
        auto *ap=WiFi.AP.netif();
        return ap && esp_netif_is_netif_up(ap) &&
            esp_netif_dhcps_get_status(ap,&state)==ESP_OK && state==ESP_NETIF_DHCP_STARTED;
    }
    static bool configureDhcp() {
        auto *ap=WiFi.AP.netif();
        if (!ap) return false;
        // Changing the SSID restarts the AP asynchronously. The old interface
        // can still report "up" just before AP_STOP is delivered. Require a
        // stable interface before configuring the pool and verify it afterwards.
        const IPAddress ip(192,168,4,1);
        int stable=0;
        for (int i=0;i<80;++i) {
            delay(10);
            if (!esp_netif_is_netif_up(ap)) { stable=0; continue; }
            if (++stable<5) continue;
            if (WiFi.softAPConfig(ip,ip,IPAddress(255,255,255,0),IPAddress(192,168,4,10))) {
                delay(20);
                if (dhcpRunning() && WiFi.softAPIP()==ip) return true;
            }
            stable=0;
        }
        Serial.println("WIFI DHCP did not become ready");
        return false;
    }
    void checkLink(uint32_t now) {
        if (now-checked<500) return;
        checked=now;
        wifi_sta_list_t clients{};
        if (esp_wifi_ap_get_sta_list(&clients)!=ESP_OK) return;
        wifi_sta_mac_ip_list_t ips{};
        if (clients.num && esp_wifi_ap_get_sta_list_with_ip(&clients,&ips)!=ESP_OK) return;
        unsigned count=0;
        for (int i=0;i<ips.num;++i) if (ips.sta[i].ip.addr) ++count;
        bool active=clients.num && handshakes && now-seen<18000;
        if (clients.num!=stations || count!=addressed || active!=linked) {
            stations=clients.num; addressed=count; linked=active;
            if (!stations) handshakes=0;
            if (stations) wake();
            repaint();
        }
        bool stalled=stations && !addressed && !linked && client<0;
        if (!stalled) { waiting=0; recovered=false; }
        else if (!waiting) waiting=now;
        // At most one lease-pool reset per stalled association. Never reset a
        // healthy client's lease just because a second phone is joining.
        if ((!dhcpRunning() && (!repairs || now-repairedAt>=5000)) ||
            (stalled && !recovered && now-waiting>=8000)) {
            ++repairs;
            repairedAt=now;
            recovered=true;
            Serial.printf("WIFI DHCP restart=%d\n",configureDhcp());
            repaint();
        }
    }
    int server=-1, client=-1;
    uint32_t since=0;
    char request[1200]{}, block[768]{}, header[240]{};
    const char *body=nullptr;
    unsigned used=0, pending=0, cursor=0, limit=0;
    const char *out=nullptr;
#if DESK_SPEED
    bool csv=false;
#endif

#if DESK_ALBUM
    bool mealUpload=false;
    uint8_t *upload=nullptr;
    unsigned length=0,received=0;
    void finishUpload() {
#if DESK_PET
        if (mealUpload) {
            bool ok=pixpet::photo.receive(upload,length);
            free(upload);upload=nullptr;
            reply("text/plain",ok?"saved":"invalid","",ok);
            if (ok) notify("拍照餐已就绪");
            return;
        }
#endif
        bool ok=gallery.save(upload,length);
        free(upload); upload=nullptr;
        reply("text/plain",ok?"saved":"failed","",ok);
        notify(ok ? "已存入相册" : "未能保存");
    }
#endif
    void closeClient() {
        if (client>=0) close(client);
        client=-1;
        used=pending=0;
        out=body=nullptr;
#if DESK_SPEED
        csv=false;
#endif
#if DESK_ALBUM
        free(upload); upload=nullptr;
        received=length=0;
#endif
    }
    void reply(const char *type, const char *payload, const char *extra="", bool ok=true) {
        pending=snprintf(header,sizeof(header),
            "HTTP/1.1 %s\r\nConnection: close\r\nCache-Control: no-store\r\nContent-Type: %s\r\n%s\r\n",
            ok?"200 OK":"404 Not Found",type,extra);
        body=payload;
        out=header;
    }
    void dispatch() {
#if DESK_ALBUM
        mealUpload=false;
#if DESK_PET
        mealUpload=!strncmp(request,"POST /meal HTTP/",16);
#endif
        if (mealUpload || !strncmp(request,"POST /media HTTP/",17)) {
            char *start=strstr(request,"\r\n\r\n")+4;
            const char *field=strcasestr(request,"\r\nContent-Length:");
            if (field && field<start) length=strtoul(field+17,nullptr,10);
            received=used-(start-request);
            if (!length || length>Gallery::maxBytes || received>length) {
                return reply("text/plain","invalid","",false);
            }
            // The old preview file can be 3 MiB. Release it before reserving
            // the incoming file, even for a single-packet transfer.
#if DESK_PET
            if (mealUpload && length!=sizeof(pixpet::photo.pixels))
                return reply("text/plain","invalid","",false);
#endif
            if (!mealUpload && receiver) receiver->prepareUpload();
            upload=static_cast<uint8_t *>(ps_malloc(length));
            if (!upload) return reply("text/plain","no memory","",false);
            memcpy(upload,start,received);
            if (received==length) finishUpload();
            return;
        }
#endif
        char *end=strchr(request,'\r');
        if (end) *end=0;
        char *path=request+4;
        if (!strncmp(request,"GET ",4) && (end=strchr(path,' '))) {
            *end=0;
            if (!strcmp(path,"/")) return reply("text/html; charset=utf-8",profile);
            if (!strcmp(path,"/device")) {
                if (remote) { ++handshakes; seen=millis(); }
                return reply("text/plain",ssid);
            }
            if (!strcmp(path,"/info")) return reply("text/plain","DIAL/1");
            if (!strncmp(path,"/date?d=",8)) {
                bool ok=localCalendar.parse(path+8,esp_timer_get_time());
                return reply("text/plain",ok?"ok":"ignored");
            }
            if (!strncmp(path,"/clock?s=",9)) {
                bool ok=syncClock(path+9);
                return reply("text/plain",ok?"ok":"ignored");
            }
#if DESK_SPEED
            if (!strcmp(path,"/ride.csv")) {
                csv=trip.samples;
                limit=trip.ride.fixes;
                cursor=limit>Trip::capacity ? limit-Trip::capacity : 0;
                return reply("text/csv","elapsed_s,kmh,accuracy_m\r\n",
                    "Content-Disposition: attachment; filename=ride.csv\r\n");
            }
            if (!strncmp(path,"/fix?",5)) {
                char *clock=strstr(path+5,"&m=");
                if (clock) *clock=0;
                bool accepted=trip.ingest(path+5,millis());
                if (accepted && clock) syncClock(clock+3,true);
                return reply("text/plain",accepted ? "ok" : "ignored");
            }
#endif
        }
        reply("text/plain","unknown","",false);
    }
    bool advance() {
        if (body) {
            out=body;
            pending=strlen(body);
            body=nullptr;
            return true;
        }
#if DESK_SPEED
        if (!csv || cursor>=limit || trip.ride.fixes<limit) return false;
        while (cursor<limit && pending+64<sizeof(block)) {
            auto s=trip.samples[cursor++%Trip::capacity];
            pending+=snprintf(block+pending,sizeof(block)-pending,"%lu.%03lu,%u.%u,%u\r\n",
                s.elapsedMs/1000,s.elapsedMs%1000,s.tenths/10,s.tenths%10,s.accuracy);
        }
        out=block;
        return true;
#else
        return false;
#endif
    }
public:
    bool connected() const { return linked || addressed; }
    const char *linkStatus() const {
        if (!dhcpRunning()) return "热点恢复中";
        if (linked) return "助手已连接";
        if (addressed) return "已分配 IP";
        if (stations) return recovered ? "正在重试" : "正在分配 IP";
        return "扫码配对";
    }
    void report() const {
        Serial.printf("NET ip=%s dhcp=%d sta=%u addressed=%u joins=%u grants=%u leaves=%u reason=%u repairs=%u checks=%u linked=%d\n",
            WiFi.softAPIP().toString().c_str(),dhcpRunning(),stations,addressed,joins.load(),grants.load(),
            leaves.load(),lastReason.load(),repairs,handshakes,linked);
    }
    unsigned minute() const {
        if (clockAt<0) return 1440;
        return (secondsOfDay+(esp_timer_get_time()-clockAt)/1000000)/60%1440;
    }
    bool assistantLinked() const { return linked; }
#if DESK_ALBUM
    App *receiver=nullptr;
    int progress() const { return upload ? int(received*100/length) : -1; }
#endif
    char ssid[24]{}, password[16]{};
    bool up() const { return server>=0; }
    void start() {
        if (up()) return;
        WiFi.persistent(false);
        snprintf(ssid,sizeof(ssid),"DIAL-%04X",unsigned(ESP.getEfuseMac()>>32)&0xffff);
        Preferences nv;
        bool saved=nv.begin("ride");
        uint32_t key=saved ? nv.getUInt("ap_key",0) : 0;
        if (!key) {
            key=esp_random()%900000000+100000000;
            if (saved) nv.putUInt("ap_key",key);
        }
        if (saved) nv.end();
        snprintf(password,sizeof(password),"%09lu",key);
        static const auto events=WiFi.onEvent(onWifiEvent);
        (void)events;
        joins=0; leaves=0; grants=0; lastReason=0;
        stations=addressed=repairs=handshakes=checked=waiting=seen=0;
        linked=recovered=false;
        if (!WiFi.softAP(ssid,password,6,0,maxStations)) {
            Serial.println("WIFI AP start failed"); stop(); return;
        }
        WiFi.softAPbandwidth(WIFI_BW20);
        if (!configureDhcp()) { stop(); return; }
        server=socket(AF_INET,SOCK_STREAM,IPPROTO_TCP);
        if (server<0) { stop(); return; }
        sockaddr_in addr{};
        addr.sin_family=AF_INET;
        addr.sin_port=htons(80);
        int yes=1;
        setsockopt(server,SOL_SOCKET,SO_REUSEADDR,&yes,sizeof(yes));
        if (bind(server,reinterpret_cast<sockaddr *>(&addr),sizeof(addr))<0 ||
            listen(server,3)<0 || fcntl(server,F_SETFL,O_NONBLOCK)<0) { stop(); return; }
        Serial.printf("WIFI AP %s ip=%s\n",ssid,WiFi.softAPIP().toString().c_str());
    }
    void stop() {
        closeClient();
        clockAt=-1;
        if (server>=0) close(server);
        server=-1;
        WiFi.mode(WIFI_OFF);
    }
    void poll() {
        if (!up()) return;
        checkLink(millis());
        if (client<0) {
            sockaddr_in peer{};
            socklen_t size=sizeof(peer);
            client=accept(server,reinterpret_cast<sockaddr *>(&peer),&size);
            if (client<0) return;
            remote=peer.sin_addr.s_addr!=htonl(INADDR_LOOPBACK);
            if (fcntl(client,F_SETFL,O_NONBLOCK)<0) { closeClient(); return; }
            since=millis();
        }
        uint32_t timeout=2000;
#if DESK_ALBUM
        if (upload) timeout=10000;
#endif
        if (millis()-since>timeout) { closeClient(); return; }
#if DESK_ALBUM
        if (upload) {
            int n=recv(client,upload+received,min(16384u,length-received),0);
            if (n<0 && errno==EWOULDBLOCK) return;
            if (n<=0) { closeClient(); return; }
            received+=n; since=millis();
            if (received<length) return;
            finishUpload();
        } else
#endif
        if (!out) {
            int n=recv(client,request+used,sizeof(request)-used-1,0);
            if (!n || (n<0 && errno!=EWOULDBLOCK)) { closeClient(); return; }
            if (n<0) return;
            used+=n;
            request[used]=0;
            if (!strstr(request,"\r\n\r\n")) return;
            dispatch();
            if (!out) return;
        }
        for (int round=0; round<4; ++round) {
            int n=send(client,out,pending,0);
            if (n<0 && errno==EWOULDBLOCK) break;
            if (n<=0) { closeClient(); return; }
            pending-=n;
            out+=n;
            since=millis();
            if (pending) break;
            if (!advance()) { closeClient(); return; }
        }
    }
};
inline PhoneLink phone;
inline void startLink() {
#if DESK_SPEED
    if (!trip.samples)
        trip.samples=static_cast<Trip::Sample *>(ps_malloc(Trip::capacity*sizeof(Trip::Sample)));
#endif
    phone.start();
    if (!phone.up()) notify("热点启动失败");
}
inline void stopLink() {
    if (phone.up()) phone.stop();
#if DESK_SPEED
    trip.disconnect();
#endif
}
inline void pairPage(bool meal=false) {
    label(cx,42,meal?"拍照餐  扫码连接":phone.up()?phone.linkStatus():"扫码配对",white,meal?1:2);
    if (!phone.up()) { label(cx,190,"热点未开启",pink); return; }
    char code[94];
    snprintf(code,sizeof(code),"WIFI:T:WPA;S:%s;P:%s;;",phone.ssid,phone.password);
    esp_qrcode_config_t config{};
    config.max_qrcode_version=5;
    config.qrcode_ecc_level=ESP_QRCODE_ECC_MED;
    config.display_func=[](esp_qrcode_handle_t qr) {
        int w=esp_qrcode_get_size(qr),s=264/(w+8);
        screen.fillRoundRect(cx-132,62,264,264,14,white);
        for (int y=0;y<w;++y) for (int x=0;x<w;++x)
            if (esp_qrcode_get_module(qr,x,y)) screen.fillRect(cx-w*s/2+x*s,194-w*s/2+y*s,s,s,0);
    };
    esp_qrcode_generate(&config,code);
    snprintf(code,sizeof(code),"%s  %s",phone.ssid,phone.password);
    text(cx,346,code,2,cyan);
    text(cx,369,"192.168.4.1",2,soft);
    label(cx,397,meal?"浏览器打开上方地址  点此返回":"点击返回",white,1);
}
} // namespace desk
