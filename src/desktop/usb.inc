// Optional bench interface, compiled inside desk in main.cpp.
// '@x y x2 y2' uses the exact same touch state machine as CST9217.
void status() {
    auto date=localCalendar.at(esp_timer_get_time());
    Serial.printf("UI exit=%s date=%d\n",tapExit?"tap":"swipe",
        localCalendar.known ? date.year*10000+date.month*100+date.day : 0);
    Serial.printf("UI app=%s page=%d pages=%d apps=%d busy=%d light=%d dim=%d touch=%s display=%d heap=%lu psram=%lu up=%lu\n",
        active ? active->id : "home", home.page+1, layout.pages(), layout.size(), home.busy(), light(),
        amoled::dimmed, amoled::touchReady ? amoled::touch.getModelName() : "offline",
        amoled::displayReady, ESP.getFreeHeap(), ESP.getFreePsram(), millis());
    Serial.printf("HOME edit=%d te=%lu period=%lu sync=%lu miss=%lu errors=%lu txus=%lu order=",
        home.editing,vsync::ticks,vsync::period,home.scan.synced,home.scan.missed,home.scan.errors,home.scan.duration);
    for (int i=0;i<layout.size();++i) Serial.printf("%s%s",i ? "," : "",apps[layout.at(i)].id);
    Serial.println();
    Serial.printf("MEM heap_min=%lu heap_max=%lu psram_min=%lu psram_max=%lu compiled=%d\n",
        ESP.getMinFreeHeap(),ESP.getMaxAllocHeap(),ESP.getMinFreePsram(),ESP.getMaxAllocPsram(),count);
#if DESK_FOCUS
    focus::report("status");
#endif
    if (active) active->app.report();
#if DESK_PHONE
    if (phone.up()) phone.report();
#endif
    Serial.printf("MEM stack_min=%u\n",unsigned(uxTaskGetStackHighWaterMark(nullptr)));
    Serial.println("END");
}

#if DESK_PHONE
// Exercise the real HTTP server without switching the host PC's Wi-Fi network.
// Only the board's own loopback address is reachable from this command.
void queryPhone(const char *path,const uint8_t *payload=nullptr,unsigned bytes=0) {
    int fd=socket(AF_INET,SOCK_STREAM,IPPROTO_TCP);
    sockaddr_in addr{};
    addr.sin_family=AF_INET;
    addr.sin_port=htons(80);
    addr.sin_addr.s_addr=htonl(INADDR_LOOPBACK);
    char block[256];
    int len=snprintf(block,sizeof(block),"%s %s HTTP/1.1\r\nHost: 192.168.4.1\r\nContent-Length: %u\r\n\r\n",
        bytes?"POST":"GET",path,bytes);
    if (fd>=0 && connect(fd,reinterpret_cast<sockaddr *>(&addr),sizeof(addr))==0 &&
        send(fd,block,len,0)==len && fcntl(fd,F_SETFL,O_NONBLOCK)==0) {
        uint32_t start=millis();
        while (millis()-start<12000) {
            if (bytes) {
                int wrote=send(fd,payload,min(bytes,2048u),0);
                if (wrote>0) { payload+=wrote; bytes-=wrote; }
            }
            phone.poll();
            int n=recv(fd,block,sizeof(block),0);
            if (n>0) Serial.write(reinterpret_cast<uint8_t *>(block),n);
            else if (!n || errno!=EWOULDBLOCK) break;
            delay(1);
        }
    }
    if (fd>=0) close(fd);
    Serial.println("\r\nHTTP-END");
}

#endif

void usbCommand(const char *line) {
    if (!strcmp(line, "?")) { status(); return; }
    if ((home.busy() && line[0]!='@') || gesture.down) { Serial.println("BUSY"); return; }
    if (!strncmp(line,"DATE ",5)) {
        Serial.println(localCalendar.parse(line+5,esp_timer_get_time())?"DATE OK":"DATE INVALID");
        return;
    }
#if DESK_PET
    if (active && &active->app==&app_pet && !strcmp(line,"PET SHAKE")) {
        app_pet.shakeTest();
        Serial.println("PET PULSE");
        return;
    }
    if (active && &active->app==&app_pet && !strcmp(line,"PET FIXTURE")) {
        app_pet.fixture();
        Serial.println("PET DATA");
        return;
    }
    if (active && &active->app==&app_pet &&
        (!strcmp(line,"PET TEST") || !strcmp(line,"PET NORMAL"))) {
        app_pet.testMode(!strcmp(line,"PET TEST"));
        Serial.println("PET MODE");
        return;
    }
    if (!strcmp(line,"CHECK PET")) {
        Serial.println(pixpet::selfTest() ? "PET PASS" : "PET FAIL");
        return;
    }
#endif
#if DESK_ALBUM
#if DESK_PET
    if (!strcmp(line,"MEAL") && active && (&active->app==&app_album || &active->app==&app_pet) && phone.up()) {
        uint8_t cutout[sizeof(pixpet::photo.pixels)]{};
        for (int i=0;i<24;i++) for (int j=0;j<24;j++)
            if ((i-12)*(i-12)+(j-12)*(j-12)<100) cutout[i*24+j]=i<6?28:225;
        queryPhone("/meal",cutout,sizeof(cutout));
        return;
    }
#endif
    if (!strncmp(line,"MEDIA ",6) && active && &active->app==&app_album && phone.up()) {
        unsigned n=strtoul(line+6,nullptr,10);
        auto data=n && n<=262144?static_cast<uint8_t *>(ps_malloc(n)):nullptr;
        if (!data) { Serial.println("NO SPACE");return; }
        Serial.println("SEND");
        if (Serial.readBytes(data,n)==n) queryPhone("/media",data,n);
        else Serial.println("SHORT");
        free(data);
        return;
    }
#endif
#if DESK_SPEED
    if (!strncmp(line,"GET /",5) && active && &active->app == &app_speed && app_speed.linkUp()) {
        queryPhone(line+4);
        return;
    }
#endif
    if (line[0] == '@') {
        Point a{}, b{};
        int hold=0, edge=0;
        if (sscanf(line+1, "%d %d %d %d %d %d", &a.x, &a.y, &b.x, &b.y,&hold,&edge) < 4) return;
        gesture.point(a);
        if (hold) gesture.hold(millis()+constrain(hold,0,1000));
        gesture.point(b);
        if (edge) gesture.hold(millis()+constrain(edge,0,1000));
        gesture.release();
        Serial.println("INPUT");
#if DESK_FOCUS
    } else if (!strcmp(line, "T") && !focus::testing &&
               !focus::timer.snapshot(esp_timer_get_time()).running) {
        focus::normalSession = focus::timer;
        focus::timer = factory::Pomodoro({5,5,5});
        focus::testing = true;
        app_focus.invalidate();
        focus::report("test");
    } else if (!strcmp(line, "N") && focus::testing) {
        focus::timer = focus::normalSession;
        focus::testing = false;
        app_focus.invalidate();
        focus::report("normal");
#endif
    } else if (amoled::displayReady && (!strcmp(line, "!")
#if DESK_PET
                || !strncmp(line,"!pet ",5)
#endif
                )) {
        // Small blocks keep the diagnostic frame readable over USB Serial/JTAG.
#if DESK_PET
        if (line[1]) { PetApp::preview(strtoul(line+5,nullptr,10)); repaint(); }
        else
#endif
        if (!active) home.snapshot();
        Serial.printf("FRAME %d\n", frameBytes);
        auto pixels = reinterpret_cast<uint8_t *>(screen.getFramebuffer());
        for (int i=0; i<frameBytes; i+=512) {
            Serial.write(pixels+i, min(512, frameBytes-i));
            delay(2);
        }
        Serial.println("END");
    }
}

void pollUsb() {
    static char line[128];
    static size_t used = 0;
    while (Serial.available()) {
        int c = Serial.read();
        if (c == '\n') {
            line[used] = 0;
            usbCommand(line);
            used = 0;
            break;
        }
        if (c > 0 && c != '\r' && used < sizeof(line)-1) line[used++] = char(c);
    }
}
