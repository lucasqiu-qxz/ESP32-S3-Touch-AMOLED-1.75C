#include "home.hpp"
#include <Preferences.h>

namespace desk {
Home home;
Entry const *active = nullptr;
bool saveLight = false;
void layoutChanged() { home.refresh(); }
uint8_t brightness = amoled::brightness;
uint32_t editedAt = 0;
const char *notice = nullptr;
uint32_t noticeAt = 0;

void wake() {
    if (amoled::displayReady && amoled::dimmed) amoled::panel.setBrightness(brightness);
    amoled::dimmed = false;
    amoled::lastActivity = millis();
}
uint8_t light() { return brightness; }
void changeExit() {
    bool next=!tapExit;
    if (!storeReady || !prefs.putBool("tapExit",next)) { notify("退出方式未保存"); return; }
    tapExit=next;
    repaint();
}
void setLight(uint8_t value) {
    brightness = constrain(value, 24, 220);
    if (amoled::displayReady) amoled::panel.setBrightness(brightness);
    editedAt = millis();
    saveLight = true;
}
void repaint() {
    if (active) active->app.invalidate();
    else home.dirty = true;
}
void notify(const char *message) {
    notice = message;
    noticeAt = millis();
    repaint();
}

void openApp(int index) {
    if (active || index < 0 || index >= count) return;
    active = &apps[index];
    active->app.enter();
    active->app.invalidate();
    Serial.printf("OPEN %s\n", active->id);
}
void goHome() {
    if (!active) return;
    Serial.printf("EXIT %s\n", active->id);
    active->app.leave();
    active = nullptr;
    home.dirty = true;
}

void render() {
    if (!amoled::displayReady) return;
    Area damage;
    if (active) {
        if (!active->app.takeDirty(damage)) return;
        if (!active->app.opaque()) screen.fillScreen(base);
        active->app.draw();
        if (tapExit) screen.fillRoundRect(cx-54,428,108,9,4,white);
        else for (int i=0;i<4;i++) {
            screen.drawLine(cx-21,440+i,cx,428+i,white);
            screen.drawLine(cx,428+i,cx+21,440+i,white);
        }
    } else {
        if (!home.dirty) return;
        if (!notice || home.busy() || home.editing) { home.draw(false); return; }
        home.draw(true);
    }
    if (notice) pill(cx, 76, 202, notice, gold);
    home.present(damage);
}

// A drag cannot turn into a tap even if the finger returns to the origin.
class Gesture {
    Point first{}, last{};
    bool moved = false, paging = false, interrupted = false;
    uint32_t lastSeen = 0, began = 0;
public:
    bool down = false;
    void hold(uint32_t now) {
        if (!down || active || interrupted || paging) return;
        if (!moved && !home.holding() && now-began>=520) home.pick(first);
        if (home.holding()) home.carry(last,now);
    }
    void point(Point p) {
        if (p.x < 0 || p.y < 0 || p.x >= LCD_WIDTH || p.y >= LCD_HEIGHT) return;
        wake();
        lastSeen=millis();
        if (!down) {
            down=true;
            interrupted=home.busy();
            if (interrupted) home.finishSlide();
            moved=paging=false;
            first=last=p;
            began=lastSeen;
            return;
        }
        int dx=p.x-first.x, dy=p.y-first.y;
        if (!moved && abs(dx)<13 && abs(dy)<13) return;
        if (!active) {
            if (!moved && home.editing && !home.holding()) home.pick(first);
            if (home.holding()) home.carry(p,lastSeen);
            else {
                if (abs(dx)>abs(dy) && abs(dx)>=18) paging=true;
                if (paging) home.drag(dx);
            }
        } else if (first.y<412) active->app.drag(last,p,!moved);
        moved=true;
        last=p;
    }
    void release() {
        if (!down) return;
        down=false;
        int dx=last.x-first.x, dy=last.y-first.y;
        Serial.printf("GESTURE x=%d y=%d dx=%d dy=%d\n", first.x, first.y, dx, dy);
        if (!active) {
            if (home.holding()) home.drop(moved);
            else if (paging) home.release(abs(dx)>abs(dy) ? dx : 0);
            else if (!moved && !interrupted) {
                if (home.editing) home.editTap(first);
                else openApp(layout.at(home.hit(first)));
            }
        } else if (first.y>=412) {
            if (tapExit ? (!moved && near(first,cx,433,64,16))
                        : (dy<=-56 && -dy>abs(dx))) goHome();
        } else if (!moved) active->app.tap(first);
    }
    void poll() {
        if (!amoled::touchReady) return;
        if (amoled::touchPending) {
            amoled::touchPending=false;
            int16_t x[2],y[2];
            if (amoled::touch.getPoint(x,y,2)) point({x[0],y[0]});
            else release();
        }
        // A controller reset or a lost release IRQ must not strand a drag.
        if (down && millis()-lastSeen>=160) release();
        else if (down) hold(millis());
    }
} gesture;

#ifdef DESKTOP_USB_TEST
#include "usb.inc"
#endif

void begin() {
    Serial.begin(115200);
    amoled::touchReady = amoled::startTouch();
    Wire.setClock(400000);
    storeReady = prefs.begin("desktop");
    tapExit = storeReady && prefs.getBool("tapExit",false);
    if (storeReady) brightness = constrain(prefs.getUChar("brightness", brightness), 24, 220);
    layout.begin();
#if DESK_ALBUM
    gallery.begin();
#endif
    amoled::displayReady = screen.begin();
    if (amoled::displayReady) {
        amoled::panel.setBrightness(brightness);
        screen.setTextWrap(false);
        home.begin();
    }
    for (const auto &entry : apps) entry.app.begin();
    wake();
    Serial.printf("DESKTOP apps=%d pages=%d display=%d touch=%d\n",
                  layout.size(), layout.pages(), amoled::displayReady, amoled::touchReady);
}

void update() {
    gesture.poll();
    uint32_t now = millis();
    for (const auto &entry : apps) entry.app.tick(now, &entry == active);
    if (notice && millis() - noticeAt >= 2800) {
        notice = nullptr;
        repaint();
    }
    if (saveLight && millis() - editedAt >= 1200) {
        if (!storeReady || !prefs.putUChar("brightness", brightness)) Serial.println("NVS brightness error");
        saveLight = false;
    }
    // Allow extra time to grant Android permissions and focus on the QR.
    uint32_t timeout = 60000;
#if DESK_PHONE
    if (phone.up()) timeout = 180000;
#endif
    if (!amoled::dimmed && amoled::displayReady && millis() - amoled::lastActivity >= timeout) {
        amoled::panel.setBrightness(16);
        amoled::dimmed = true;
    }
    render();
    if (!active && !notice && !gesture.down) home.warmNeighbors();
#ifdef DESKTOP_USB_TEST
    pollUsb();
#endif
    // The strip upload uses nearly one 60 Hz period. Avoid adding a scheduler
    // tick between frames when the TE pulse is already pacing the transition.
    if (!home.busy()) delay(3);
    else if (!home.scan.available() || !vsync::period) delay(1);
}
} // namespace desk

void setup() { desk::begin(); }
void loop() { desk::update(); }
