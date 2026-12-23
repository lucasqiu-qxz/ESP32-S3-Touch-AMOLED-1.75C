#pragma once
#include "../app.hpp"
#include "../../motion.hpp"
#include "../../../lib/pixpet/ui.hpp"
#include <Preferences.h>

namespace desk {
class PetApp final : public App {
    pixpet::Interface ui;
    pixpet::Walker walker;
    uint32_t sampled=0, painted=0, wrote=0;
    bool dirtySave=false, readOnly=false;
#ifdef DESKTOP_USB_TEST
    bool testing=false, originalDirty=false;
    pixpet::Interface original;
    unsigned beatFrames=0,peakGap=0;
    uint32_t lastDraw=0;
#endif
    void save() {
#ifdef DESKTOP_USB_TEST
        if (testing) return;
#endif
        if (readOnly) return;
        wrote=millis();
        Preferences nv;
        dirtySave=true;
        if (nv.begin("pixpet")) {
            dirtySave=nv.putBytes("save4",&ui.state,sizeof(ui.state))!=sizeof(ui.state);
            nv.end();
        }
        if (dirtySave) Serial.println("PIX save failed");
    }
    void restore() {
        Preferences nv;
        if (nv.begin("pixpet",true)) {
            auto n=nv.getBytesLength("save4");
            if (n) {
                bool ok=n==sizeof(ui.state) && nv.getBytes("save4",&ui.state,n)==n;
                if (ok) {ui.state.clampXP();ok=ui.state.valid();}
                nv.end();
                if (!ok) { ui.state=pixpet::Save{}; readOnly=true; Serial.println("PIX unknown v4 save"); }
                return;
            }
            n=nv.getBytesLength("save3");
            if (n) {
                bool ok=n==offsetof(pixpet::Save,names) && nv.getBytes("save3",&ui.state,n)==n &&
                        ui.state.migrateV3();
                nv.end();
                if (ok) save();
                else {ui.state=pixpet::Save{};readOnly=true;Serial.println("PIX unknown v3 save");}
                return;
            }
            n=nv.getBytesLength("save2");
            if (n) {
                bool ok=n==offsetof(pixpet::Save,skills) && nv.getBytes("save2",&ui.state,n)==n &&
                        ui.state.migrateV2();
                nv.end();
                if (ok) save();
                else {ui.state=pixpet::Save{};readOnly=true;Serial.println("PIX unknown v2 save");}
                return;
            }
            n=nv.getBytesLength("save");
            if (n) {
                pixpet::Legacy old{};
                bool ok=n==sizeof(old) && nv.getBytes("save",&old,n)==n && ui.state.migrate(old);
                nv.end();
                if (ok) save();
                else {ui.state=pixpet::Save{}; readOnly=true; Serial.println("PIX unknown v1 save");}
                return;
            }
            nv.end();
        }
        // Legacy duck v1 stored the step counter as the first little-endian u16.
        // Transfer the credit once, leaving the entire old record in place.
        if (nv.begin("duck",true)) {
            uint8_t old[20]{};
            if (nv.getBytesLength("pet")==sizeof(old) && nv.getBytes("pet",old,sizeof(old))==sizeof(old)) {
                unsigned steps=old[0]+256u*old[1];
                if (steps<=3000) ui.state.steps=steps;
            }
            nv.end();
        }
        save();
    }
    void sample(uint32_t now) {
        if (now-sampled<40 || !motion::imuReady) return;
        sampled=now;
        factory::MotionSensor::Sample s{};
        if (!motion::imu.read(motion::motionBus,s)) return;
        const auto &a=s.accel;
        unsigned n=walker.sample(sqrtf(a[0]*a[0]+a[1]*a[1]+a[2]*a[2]),now);
        if (!n) return;
        pixpet::add(ui.state.steps,n);
        dirtySave=true;
        if (ui.state.steps%50<n) save();
        if (ui.page==pixpet::Bank) invalidate();
    }
public:
    void begin() override {
        restore();
        motion::imuReady=motion::imu.init(motion::motionBus);
    }
    void enter() override {
        ui.open(pixpet::Room);
        if (!motion::imuReady) motion::imuReady=motion::imu.init(motion::motionBus);
        if (readOnly) ui.show("存档异常",millis());
    }
    void leave() override { if (dirtySave || ui.clock.running) save(); }
    void icon(Point p) override { pixpet::dog(p.x,p.y,5,0); }
    void drag(Point from,Point to,bool first) override {
        if (!readOnly && ui.drag(from,to,first)) invalidate();
    }
    void tap(Point p) override {
        bool drum=ui.page==pixpet::Drum;
        if (readOnly) ui.show("存档只读",millis());
        else if (ui.tap(p,millis(),esp_random())) {
            if (ui.page==pixpet::Drum) {
                dirtySave=true; // batch rapid taps
                painted=ui.rhythm.last;
#ifdef DESKTOP_USB_TEST
                beatFrames=peakGap=0;
#endif
            }
            else save();
        }
        if (drum && ui.page==pixpet::Drum && !ui.message) invalidateArea(76,62,314,288);
        else invalidate();
    }
    void tick(uint32_t now,bool active) override {
#ifdef DESKTOP_USB_TEST
        if (!testing)
#endif
            sample(now);
        auto before=ui.state.minutes;
        bool done=ui.clock.tick(ui.state,now);
        if (done || before!=ui.state.minutes) save();
        if (done) {
            if (active) ui.show("专注完成",now);
            else notify("专注完成");
            wake();
            invalidate();
        }
        if (dirtySave && now-wrote>=30000) save();
        if (!active) return;
        if (ui.page==pixpet::Drum) {
            auto &r=ui.rhythm;
            if (ui.animating && now-painted>=16) {
                painted=now;
                if (now-r.last>=240) ui.animating=false;
                invalidateArea(84,134,300,182);
            }
            if (r.combo && now-r.last>pixpet::Rhythm::comboWindow) {r.combo=0; invalidate();}
            if (r.line && now-r.spoken>=1600) {r.line=nullptr; invalidate();}
        }
        if (ui.message && now-ui.messageAt>=1500) { ui.message=nullptr; invalidate(); }
        if (now-painted>=300 && (ui.page==pixpet::Room || ui.page==pixpet::Shop ||
            (ui.page==pixpet::Timer && ui.clock.running))) {
            painted=now;
            invalidate();
        }
    }
    void draw() override {
        auto now=millis();
#ifdef DESKTOP_USB_TEST
        if (ui.page==pixpet::Drum && ui.animating && testing) {
            if (beatFrames && now-lastDraw>peakGap) peakGap=now-lastDraw;
            lastDraw=now; ++beatFrames;
        }
#endif
        ui.draw(now,motion::imuReady);
    }
#ifdef DESKTOP_USB_TEST
    void testMode(bool on) {
        if (on==testing || (on && ui.clock.running)) return;
        if (on) {
            original=ui; originalDirty=dirtySave; dirtySave=false;
            ui=pixpet::Interface{};
            ui.state.steps=1015;
            ui.state.duration=0;
        } else {
            ui=original; dirtySave=originalDirty;
        }
        testing=on;
        invalidate();
    }
    void fixture() {
        if (!testing) return;
        pixpet::Random r(34567);
        auto &s=ui.state;
        s=pixpet::Save{};
        s.tokens=11*pixpet::gold+120*pixpet::silver+999;
        for (unsigned id=0;id<pixpet::species;id++) {
            for (unsigned j=0;j<6;j++) {
                auto &a=s.pets[id][j];
                a=pixpet::newborn(id,r); a.female=j%2; a.level=j==2?11:30+j; a.shiny=j==1;
                s.initMoves(id,j);
                if (j==2) s.experience[id][j]=pixpet::requiredXP(a.level)-1;
            }
            s.count[id]=6;
        }
        s.hatched=72; s.choose(0); s.wins=101; s.streak=10; s.tens=1;
        s.steps=11000; s.minutes=1375;
        ui.open(pixpet::Room); invalidate();
    }
    static void preview(unsigned mode) {
        pixpet::Interface sample;
        pixpet::Random rng(1234);
        for (unsigned id=0;id<pixpet::species;id++) {
            sample.state.count[id]=1;
            sample.state.pets[id][0]=pixpet::newborn(id,rng);
        }
        sample.state.choose(mode>=14 && mode<14+pixpet::species?mode-14:0);
        sample.state.steps=2154;
        sample.state.minutes=28;
        sample.state.tokens=52;
        sample.state.hatched=pixpet::species;
        sample.open(mode<=10?pixpet::Page(mode):pixpet::Room);
        if (sample.page==pixpet::Arena) sample.duel.start(sample.state,rng);
        sample.draw(500,true);
    }
    void report() const override {
        auto &s=ui.state;
        Serial.printf("PET steps=%lu imu=%d screen=%u owned=%u current=%u tokens=%llu eggs=%u minutes=%lu remaining=%lu timing=%d wins=%lu badges=%u sheet=%u trial=%d saved=%d\n",
            (unsigned long)s.steps,motion::imuReady,unsigned(ui.page),s.collected(),s.active,
            (unsigned long long)s.tokens,s.eggs[0],(unsigned long)s.minutes,(unsigned long)s.remaining,
            ui.clock.running,(unsigned long)s.wins,pixpet::unlocked(s),ui.sheet,testing,!readOnly&&!dirtySave);
        Serial.printf("PET rare=%u epic=%u count=%u slot=%u pending=%u nature=%u shiny=%d spent=%u knocks=%u born=%u streak=%u grade=%u hatched=%u valid=%d festive=%d\n",
            s.eggs[1],s.eggs[2],s.count[s.active],s.slot,s.pending,s.current().nature,s.current().shiny,
            unsigned(s.current().spent),unsigned(s.knocks),unsigned(s.births),unsigned(s.streak),ui.grade,
            unsigned(s.hatched),s.valid(),ui.christmas());
        if (testing) Serial.printf("PET beatframes=%u peakgap=%u\n",beatFrames,peakGap);
        if (testing) Serial.printf("PET drawing=%d nickname=%u sheets=%u\n",ui.drawingSkills,
            s.names[s.active][s.slot].code[0],ui.sheets());
        auto &id=s.equipped().id;
        Serial.printf("PET books=%u seen=%u learn=%u level=%u rank=%u xp=%u gyms=%u skill0=%u skill1=%u skill2=%u skill3=%u\n",
            s.books(),unsigned(s.seen),s.learning,s.current().level,s.current().rank(),s.xp(),s.gymBadges,id[0],id[1],id[2],id[3]);
        Serial.printf("PET combo=%u blocked=%u round=%u pp=%u hp=%u enemy=%u foelevel=%u earned=%u move=%u male=%u female=%u\n",
            ui.rhythm.combo,ui.rhythm.blocked,ui.duel.round,ui.duel.me.pp[0],ui.duel.me.hp,ui.duel.foe.hp,
            ui.duel.foe.a.level,ui.duel.earned,ui.detailId,ui.male,ui.female);
    }
#endif
};
} // namespace desk
