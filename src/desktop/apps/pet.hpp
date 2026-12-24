#pragma once
#include "../app.hpp"
#include "../volume.hpp"
#include <esp_crc.h>
#include "desktop_features.hpp"
#if DESK_ALBUM
#include "../phone.hpp"
#endif
#include "../../motion.hpp"
#include "../../../lib/pixpet/ui.hpp"
#include "../../../lib/pixpet/storage.hpp"
#include <Preferences.h>
#include <new>
#include <memory>

namespace desk {
class PetApp final : public App {
    pixpet::Interface ui;
    pixpet::Walker walker;
    uint32_t sampled=0, painted=0, wrote=0;
    bool dirtySave=false, readOnly=false;
    uint32_t productionAt=0,checkpoint=0;
    pixpet::FestivalDay shownDate{};
    // Most saves fit directly in NVS. A large collection uses alternating
    // files, with the NVS pointer committed only after a verified write.
    struct FileRef {uint32_t slot,size,checksum;};
    static const char *savePath(unsigned slot) {return slot?"/pixpet6-b.bin":"/pixpet6-a.bin";}
    static bool readFile(const FileRef &ref,pixpet::Storage &data) {
        if (ref.slot>1 || ref.size>data.capacity || !SharedVolume::mount()) return false;
        auto f=LittleFS.open(savePath(ref.slot),"r");
        return f && f.size()==ref.size && f.read(data.bytes,ref.size)==ref.size &&
            esp_crc32_le(0,data.bytes,ref.size)==ref.checksum;
    }
    static bool writeSave(Preferences &nv,pixpet::Storage &data,unsigned size) {
        if (size<=2800 && nv.putBytes("save6",data.bytes,size)==size) return true;
        FileRef ref{};
        if (nv.getBytesLength("save6")==sizeof(ref)) {
            if (nv.getBytes("save6",&ref,sizeof ref)!=sizeof ref || ref.slot>1) return false;
            ref.slot^=1;
        }
        if (!SharedVolume::prepare()) return false;
        ref.size=size;
        ref.checksum=esp_crc32_le(0,data.bytes,size);
        auto f=LittleFS.open(savePath(ref.slot),"w");
        if (!f || f.write(data.bytes,size)!=size) return false;
        f.close();
        return readFile(ref,data) && nv.putBytes("save6",&ref,sizeof ref)==sizeof ref;
    }
    static bool readSave(Preferences &nv,pixpet::Storage &data,unsigned size,pixpet::Save &state) {
        if (size==sizeof(FileRef)) {
            FileRef ref{};
            return nv.getBytes("save6",&ref,sizeof ref)==sizeof ref && readFile(ref,data) && data.unpack(state,ref.size);
        }
        return size<=data.capacity && nv.getBytes("save6",data.bytes,size)==size && data.unpack(state,size);
    }
#ifdef DESKTOP_USB_TEST
    bool testing=false, originalDirty=false;
    pixpet::Interface original;
    unsigned beatFrames=0,peakGap=0,mealFrames=0,mealGap=0,enterFrames=0;
    uint32_t lastDraw=0,lastMeal=0;
#endif
    void save() {
#ifdef DESKTOP_USB_TEST
        if (testing) return;
#endif
        if (readOnly) return;
        wrote=millis();
        Preferences nv;
        dirtySave=true;
        std::unique_ptr<pixpet::Storage> data(new(std::nothrow) pixpet::Storage);
        if (data && nv.begin("pixpet")) {
            auto size=data->pack(ui.state);
            dirtySave=!writeSave(nv,*data,size);
            nv.end();
        }
        if (dirtySave) {
            Serial.println("PIX save failed");
            ui.show("保存失败",wrote);
        }
    }
    void restore() {
        Preferences nv;
        if (nv.begin("pixpet",true)) {
            auto n=nv.getBytesLength("save6");
            if (n) {
                std::unique_ptr<pixpet::Storage> data(new(std::nothrow) pixpet::Storage);
                bool ok=data && readSave(nv,*data,n,ui.state);
                nv.end();
                if (!ok) {new (&ui.state) pixpet::Save;readOnly=true;Serial.println("PIX unknown packed save");}
                else if (ui.state.care.finish(false)) save();
                return;
            }
            n=nv.getBytesLength("save5");
            if (n) {
                auto old=new(std::nothrow) pixpet::Save5;
                bool ok=old && n==sizeof(*old) && nv.getBytes("save5",old,n)==n && ui.state.import5(*old);
                delete old;
                nv.end();
                if (ok) {ui.state.care.finish(false);save();}
                else {new (&ui.state) pixpet::Save;readOnly=true;Serial.println("PIX unknown v5 save");}
                return;
            }
            using Old=pixpet::OldSave;
            const char *keys[]={"save2","save3","save4"};
            constexpr size_t sizes[]={offsetof(Old,skills),offsetof(Old,names),sizeof(Old)};
            for (int i=2;i>=0;--i) {
                n=nv.getBytesLength(keys[i]);
                if (!n) continue;
                Old *old=new(std::nothrow) Old;
                bool ok=old && n==sizes[i] && nv.getBytes(keys[i],old,n)==n && ui.state.importOld(*old,i+2);
                delete old;
                nv.end();
                if (ok) save();
                else {new (&ui.state) pixpet::Save;readOnly=true;Serial.println("PIX legacy import failed");}
                return;
            }
            n=nv.getBytesLength("save");
            if (n) {
                pixpet::Legacy old{};
                bool ok=n==sizeof(old) && nv.getBytes("save",&old,n)==n && ui.state.migrate(old);
                nv.end();
                if (ok) save();
                else {new (&ui.state) pixpet::Save; readOnly=true; Serial.println("PIX unknown v1 save");}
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
        float magnitude=sqrtf(a[0]*a[0]+a[1]*a[1]+a[2]*a[2]);
        if (ui.page==pixpet::Feeding && ui.dining.phase==pixpet::Dining::Challenge) {
            ui.dining.shake.sample(magnitude,now);
            return;
        }
        unsigned n=walker.sample(magnitude,now);
        if (!n) return;
        pixpet::add(ui.state.steps,n);
        dirtySave=true;
        if (ui.state.steps%50<n) save();
        if (ui.page==pixpet::Bank) invalidate();
    }
public:
    void begin() override {
        restore();
        checkpoint=productionAt=millis();
        motion::imuReady=motion::imu.init(motion::motionBus);
    }
    void enter() override {
        ui.open(pixpet::Room);
        if (!motion::imuReady) motion::imuReady=motion::imu.init(motion::motionBus);
        ui.sensor=motion::imuReady;
        if (readOnly) ui.show("存档异常",millis());
    }
    void leave() override {
#if DESK_ALBUM
        if (ui.page==pixpet::PhotoLink) stopLink();
#endif
        if (ui.state.care.finish(false)) dirtySave=true;
        if (ui.page==pixpet::Feeding) ui.open(pixpet::Room);
        if (dirtySave || ui.clock.running || ui.state.knocks>=pixpet::unlockAt) save();
    }
    void icon(Point p) override { pixpet::dog(p.x,p.y,5,0); }
    void mealFrame() {
        if (ui.dining.phase==pixpet::Dining::Happy) invalidateArea(108,16,312,264);
        else if (ui.state.hat()) invalidateArea(114,16,238,264);
        else if (ui.dining.phase==pixpet::Dining::Entering || ui.dining.phase==pixpet::Dining::Exiting)
            invalidateArea(126,44,214,236);
        else invalidateArea(138,44,190,236);
    }
    void foodChanged() {
        painted=millis();
        invalidateArea(76,184,314,224);
    }
    void drag(Point from,Point to,bool first) override {
        if (!readOnly && ui.drag(from,to,first,millis())) {
            if (ui.page==pixpet::Feeding && !ui.message) foodChanged();
            else invalidate();
        }
    }
    void tap(Point p) override {
        auto previous=ui.page;
        auto oldFood=ui.dining.food;
        if (previous==pixpet::Feeding && ui.dining.phase!=pixpet::Dining::Select) return;
        bool drum=ui.page==pixpet::Drum;
        auto balanceBefore=ui.state.tokens;
        if (readOnly) ui.show("存档只读",millis());
        else if (ui.tap(p,millis(),esp_random())) {
            if (ui.page==pixpet::City && ui.state.tokens==balanceBefore && !ui.message) dirtySave=true;
            else if (ui.page==pixpet::Drum && ui.state.knocks!=pixpet::unlockAt) {
                dirtySave=true; // batch rapid taps
                painted=ui.rhythm.last;
#ifdef DESKTOP_USB_TEST
                beatFrames=peakGap=0;
#endif
            }
            else {
                save();
                if (ui.page==pixpet::Feeding && ui.dining.phase==pixpet::Dining::Prepare)
                    ui.dining.at=millis();
            }
        }
#if DESK_ALBUM
        if (previous!=ui.page && ui.page==pixpet::PhotoLink) startLink();
        if (previous==pixpet::PhotoLink && ui.page!=previous) stopLink();
#endif
        if (previous==pixpet::Feeding && ui.page==previous && !ui.message && ui.dining.eating()) {
            painted=millis();
            mealFrame();
        } else if (previous==pixpet::Feeding && ui.page==previous && !ui.message && oldFood!=ui.dining.food)
            foodChanged();
        else if (drum && ui.page==pixpet::Drum && !ui.message) invalidateArea(76,62,314,288);
        else invalidate();
    }
    void tick(uint32_t now,bool active) override {
#ifdef DESKTOP_USB_TEST
        if (!testing)
#endif
            sample(now);
        auto &s=ui.state;
        unsigned dt=(now-productionAt)/1000;
        if (dt) {
            productionAt+=dt*1000;
            bool paid=false,producing=false;
            for (unsigned i=0;i<pixpet::lots;i++) {
                if (s.town.work[i] || pixpet::buildings[s.town.type[i]].period) producing=true;
                paid|=s.produce(i,dt);
            }
            if (s.care.decay(dt)) {
                dirtySave=true;
                if (active) invalidate();
            }
            if (paid) save();
            if (active && ui.page==pixpet::FestivalShop) {
                auto day=pixpet::Dining::calendar();
                if ((!ui.poolEvent && day.active) || !day.open(ui.poolEvent)) ui.cycleEvent(true);
                invalidate();
            }
            if (active && ui.page==pixpet::Market) {
                auto day=pixpet::Dining::calendar();
                if (day.active!=ui.marketDay.active || day.next!=ui.marketDay.next) {
                    ui.marketDay=day;ui.sheet=0;invalidate();
                }
            }
            if (active && ui.page==pixpet::Feeding) {
                auto day=pixpet::Dining::calendar();
                if (day.next!=shownDate.next || day.left!=shownDate.left) invalidate();
                shownDate=day;
            }
            if (active && (ui.page==pixpet::City || paid)) invalidate();
            if (now-checkpoint>=300000) {
                checkpoint=now;
                if (producing || s.care.fed()) dirtySave=true;
            }
        }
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
#if DESK_ALBUM
        if (ui.page==pixpet::PhotoLink) phone.poll();
#endif
        bool fighting=ui.page==pixpet::Arena && ui.fx.playing;
        bool dining=ui.page==pixpet::Feeding;
        if (fighting || dining) {
            auto phase=ui.dining.phase;
            if (ui.advance(now)) save();
            bool eating=phase>=pixpet::Dining::Prepare && phase<=pixpet::Dining::Happy;
            bool nextEating=ui.dining.eating();
            if ((fighting && !ui.fx.playing) || (dining && phase!=ui.dining.phase && !(eating && nextEating))) invalidate();
            else if (fighting?now-painted>=36:ui.dining.needsFrame(now,painted)) {
                painted=now;
                if (fighting) invalidateArea(16,20,434,332);
                else if (phase==pixpet::Dining::Challenge || phase==pixpet::Dining::Result)
                    invalidateArea(74,62,318,286);
                else mealFrame();
            }
        }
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
        if (ui.page==pixpet::Room && ui.state.hidden() && now-painted>=100) {
            painted=now;invalidateArea(128,88,210,188);
        }
        if (now-painted>=300 && (ui.page==pixpet::Room || ui.page==pixpet::Shop ||
            (ui.page==pixpet::Timer && ui.clock.running))) {
            painted=now;
            invalidate();
        }
    }
    bool opaque() const override { return true; }
    void draw() override {
        auto now=millis();
        if (ui.page==pixpet::Feeding && paintArea().h==LCD_HEIGHT) shownDate=pixpet::Dining::calendar();
#if DESK_ALBUM
        if (ui.page==pixpet::PhotoLink) {
            screen.fillScreen(base);
            pairPage(true);
            return;
        }
#endif
#ifdef DESKTOP_USB_TEST
        if (testing && ui.page==pixpet::Feeding) {
            if (ui.dining.phase==pixpet::Dining::Entering) {
                if (paintArea().h==LCD_HEIGHT) enterFrames=0;
                ++enterFrames;
            }
            if (ui.dining.eating()) {
                if (ui.dining.at!=lastMeal) {mealFrames=mealGap=0;lastMeal=ui.dining.at;}
                if (mealFrames && now-lastDraw>mealGap) mealGap=now-lastDraw;
                lastDraw=now;
                ++mealFrames;
            }
        }
        if (ui.page==pixpet::Drum && ui.animating && testing) {
            if (beatFrames && now-lastDraw>peakGap) peakGap=now-lastDraw;
            lastDraw=now; ++beatFrames;
        }
#endif
        ui.draw(now,motion::imuReady,paintArea());
    }
#ifdef DESKTOP_USB_TEST
    void testMode(bool on) {
        if (on==testing || (on && ui.clock.running)) return;
        if (on) {
            original=ui; originalDirty=dirtySave; dirtySave=false;
            // Reconstruct in place. A temporary Interface plus a Save exhausts loopTask.
            new (&ui) pixpet::Interface;
            ui.sensor=motion::imuReady;ui.state.steps=1015;
            ui.state.duration=0;
        } else {
            ui=original; dirtySave=originalDirty;
        }
        checkpoint=productionAt=millis();
        testing=on;
        invalidate();
    }
    void shakeTest() {
        if (testing && ui.page==pixpet::Feeding && ui.dining.phase==pixpet::Dining::Challenge) {
            auto now=millis();
            ui.dining.shake.sample(9.f,now);
            ui.dining.shake.sample(14.f,now);
        }
    }
    void fixture() {
        if (!testing) return;
        pixpet::Random r(34567);
        auto &s=ui.state;
        new (&s) pixpet::Save;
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
        s.hatched=72; s.knocks=999; s.choose(0); s.wins=101; s.streak=10; s.tens=1;
        s.steps=11000; s.minutes=1375;
        ui.open(pixpet::Room); invalidate();
    }
    static void preview(unsigned mode) {
        std::unique_ptr<pixpet::Interface> scratch(new(std::nothrow) pixpet::Interface);
        if (!scratch) return;
        auto &sample=*scratch;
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
            unsigned(s.hatched),s.valid(),pixpet::Dining::calendar().active!=0);
        if (testing) Serial.printf("PET claims=%u hat=%u phase=%u food=%u qty=%u full=%u love=%u tries=%u energy=%d action=%d lot0=%u elapsed=%u photo=%u bond=%u work=%u built=%u\n",
            unsigned(s.claimed),s.hat(),unsigned(ui.dining.phase),ui.dining.food,ui.dining.food==pixpet::freeFood?0:s.care.qty[ui.dining.food],
            s.care.fullness[s.index()],s.bond().xp,s.care.attempts,ui.dining.shake.energy,
            ui.fx.playing,s.town.type[0],unsigned(s.town.seconds[0]),pixpet::photo.ready,s.bond().level,unsigned(s.town.work[0]),s.town.level[0]);
        if (testing) Serial.printf("PET beatframes=%u peakgap=%u mealframes=%u mealgap=%u enterframes=%u\n",beatFrames,peakGap,mealFrames,mealGap,enterFrames);
        if (testing) Serial.printf("PET rate=%u fraction=%u base=%llu sort=%u desc=%d pool=%u dress=%d\n",
            s.rate(),s.care.fraction,(unsigned long long)s.knockBase(),unsigned(ui.sortBy),ui.descending,ui.poolEvent,ui.dressMode);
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
