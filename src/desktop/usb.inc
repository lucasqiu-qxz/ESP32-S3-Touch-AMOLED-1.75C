// Optional bench interface, compiled inside desk in main.cpp.
// '@x y x2 y2' uses the exact same touch state machine as CST9217.
void status() {
    Serial.printf("UI app=%s page=%d pages=%d apps=%d busy=%d light=%d dim=%d touch=%s display=%d heap=%lu psram=%lu up=%lu\n",
        active ? active->id : "home", home.page+1, layout.pages(), layout.size(), home.busy(), light(),
        amoled::dimmed, amoled::touchReady ? amoled::touch.getModelName() : "offline",
        amoled::displayReady, ESP.getFreeHeap(), ESP.getFreePsram(), millis());
    Serial.printf("HOME edit=%d te=%lu period=%lu sync=%lu miss=%lu errors=%lu txus=%lu order=",
        home.editing,vsync::ticks,vsync::period,home.scan.synced,home.scan.missed,home.scan.errors,home.scan.duration);
    for (int i=0;i<layout.size();++i) Serial.printf("%s%s",i ? "," : "",apps[layout.at(i)].id);
    Serial.println();
    focus::report("status");
    if (active && &active->app == &motionViewer) motionViewer.report();
    if (active && &active->app == &audioPlayer) audioPlayer.report();
    if (active && &active->app == &animation) animation.report();
    if (active && &active->app == &speedometer) speedometer.report();
    if (active && &active->app == &album) album.report();
    if (phone.up()) phone.report();
    if (active && &active->app == &farm) farm.report();
    if (active && &active->app == &pet) pet.report();
    Serial.println("END");
}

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
            phone.poll(trip);
            int n=recv(fd,block,sizeof(block),0);
            if (n>0) Serial.write(reinterpret_cast<uint8_t *>(block),n);
            else if (!n || errno!=EWOULDBLOCK) break;
            delay(1);
        }
    }
    if (fd>=0) close(fd);
    Serial.println("\r\nHTTP-END");
}

// Use independent RAM objects so these tests cannot hatch or heal the user's pet.
bool testCompanion() {
    buddy::Walker w;
    buddy::Game g;
    unsigned t=1000;
    for (int i=0;i<3000;i++,t+=500) {
        w.sample(11.9f,t);
        int n=w.sample(8.f,t+120);
        if (g.pet.walk(n)!=(i==2999)) return false;
    }
    if (!g.pet.hatched() || g.pet.hp!=g.pet.maxHP()) return false;
    int sum=0;
    for (auto v:g.pet.stats) sum+=v;
    if (sum!=320 || g.pet.gain(36)<0 || g.pet.level!=2) return false;
    for (int trial=0;trial<2;++trial) {
        if (!g.start(t)) return false;
        if (trial==0) {
            g.myTurn=true; g.foe=1;
            for (auto &i:g.pet.skills) i=3;
            g.pet.hp-=4;
            auto hp=g.pet.hp;
            if (!g.advance(t+=900) || g.outcome!=buddy::Game::Win || g.pet.hp!=hp || !g.pet.xp) return false;
        } else {
            g.myTurn=false; g.pet.hp=1;
            if (!g.advance(t+=900) || g.outcome!=buddy::Game::Loss || g.pet.hp || g.start(t)) return false;
            if (g.heal(t+59999) || !g.heal(t+60000) || g.pet.hp!=g.pet.maxHP()) return false;
        }
    }
    return true;
}

void usbCommand(const char *line) {
    if (!strcmp(line, "?")) { status(); return; }
    if ((home.busy() && line[0]!='@') || gesture.down) { Serial.println("BUSY"); return; }
    if (!strcmp(line,"CHECK PET")) {
        Serial.println(testCompanion() ? "PET PASS" : "PET FAIL");
    } else if (!strncmp(line,"MEDIA ",6) && active && &active->app==&album && phone.up()) {
        unsigned n=strtoul(line+6,nullptr,10);
        auto data=n && n<=262144?static_cast<uint8_t *>(ps_malloc(n)):nullptr;
        if (!data) { Serial.println("NO SPACE");return; }
        Serial.println("SEND");
        if (Serial.readBytes(data,n)==n) queryPhone("/media",data,n);
        else Serial.println("SHORT");
        free(data);
    } else if (!strncmp(line,"GET /",5) && active && &active->app == &speedometer && speedometer.linkUp()) {
        queryPhone(line+4);
    } else if (line[0] == '@') {
        Point a{}, b{};
        int hold=0, edge=0;
        if (sscanf(line+1, "%d %d %d %d %d %d", &a.x, &a.y, &b.x, &b.y,&hold,&edge) < 4) return;
        gesture.point(a);
        if (hold) gesture.hold(millis()+constrain(hold,0,1000));
        gesture.point(b);
        if (edge) gesture.hold(millis()+constrain(edge,0,1000));
        gesture.release();
        Serial.println("INPUT");
    } else if (!strcmp(line, "T") && !focus::testing &&
               !focus::timer.snapshot(esp_timer_get_time()).running) {
        focus::normalSession = focus::timer;
        focus::timer = factory::Pomodoro({5,5,5});
        focus::testing = true;
        pomodoro.invalidate();
        focus::report("test");
    } else if (!strcmp(line, "N") && focus::testing) {
        focus::timer = focus::normalSession;
        focus::testing = false;
        pomodoro.invalidate();
        focus::report("normal");
    } else if ((!strcmp(line, "!") || !strncmp(line,"!pet ",5)) && amoled::displayReady) {
        // Small blocks keep the diagnostic frame readable over USB Serial/JTAG.
        if (line[1]) { PetApp::preview(strtoul(line+5,nullptr,10)); repaint(); }
        else if (!active) home.snapshot();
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
