#include "focus.hpp"
#include "motion.hpp"

using namespace amoled;
using namespace focus;
using namespace motion;

namespace {
void diagnostics() {
    MotionSensor::Sample s;
    bool ok = imuReady && imu.read(motionBus, s);
    Serial.printf("BOARD screen=%d touch=%s nvs=%d imu=%d ticks=%u a=%.2f,%.2f,%.2f g=%.2f,%.2f,%.2f temp=%.1f\n",
                  displayReady, touchReady ? touch.getModelName() : "offline", storageReady, ok,
                  unsigned(s.timestamp), s.accel[0], s.accel[1], s.accel[2],
                  s.gyro[0], s.gyro[1], s.gyro[2], s.celsius);
}

void wake() {
    if (dimmed && displayReady) panel.setBrightness(brightness);
    dimmed = false;
    lastActivity = millis();
}

// Same button IDs for the screen and the serial bench test.
void press(unsigned id) {
    timer.button(id, false, esp_timer_get_time());
    wake();
    redraw = true;
    report("button");
}

void handleTouch() {
    if (!touchReady || !touchPending) return;
    touchPending = false;
    static uint32_t lastPoint = 0;
    int16_t xs[2], ys[2];
    if (!touch.getPoint(xs, ys, 2)) return;
    uint32_t gap = millis() - lastPoint;
    lastPoint = millis();
    if (gap < 180) return;
    int x = xs[0], y = ys[0];
    if (x < 0 || x >= LCD_WIDTH || y < 0 || y >= LCD_HEIGHT) return;
    ++taps;
    wake();
    unsigned id = buttonAt(x, y);
    Serial.printf("TOUCH x=%d y=%d button=%u\n", x, y, id);
    if (id) press(id);
}

void handleSerial() {
    int c = Serial.read();
    if (c >= '1' && c <= '5') {
        press(c - '0');
    } else if (c == '?') {
        report("status");
        diagnostics();
    } else if (c == 'T' && !testing) {
        // Keep the real session (including unsaved edits) out of the short test.
        if (timer.snapshot(esp_timer_get_time()).running) return;
        normalSession = timer;
        testing = true;
        timer = Pomodoro({5, 5, 5});
        wake();
        redraw = true;
        report("test");
    } else if (c == 'N' && testing) {
        testing = false;
        timer = normalSession;
        wake();
        redraw = true;
        report("normal");
    }
}
}  // namespace

void setup() {
    Serial.begin(115200);
    touchReady = startTouch();
    Wire.setClock(400000);
    imuReady = imu.init(motionBus);
    storageReady = settings.begin(Pomodoro::nvsNamespace);
    loadSettings();
    displayReady = screen.begin();
    if (displayReady) panel.setBrightness(brightness);
    wake();
    report("boot");
}

void loop() {
    static uint32_t previousSeconds = 0;
    static uint32_t lastReport = 0;
    auto t = timer.snapshot(esp_timer_get_time());
    if (t.running && !t.remainingMs) {
        timer.onTimeout();
        wake();
        redraw = true;
        report("timeout");
    }
    handleTouch();
    if (Serial.available()) handleSerial();
    int64_t now = esp_timer_get_time();
    saveSettings(now);
    t = timer.snapshot(now);
    uint32_t seconds = Pomodoro::displaySeconds(t.remainingMs);
    if (displayReady && (redraw || previousSeconds != seconds)) {
        drawTimer(t, seconds);
        screen.flush();
        previousSeconds = seconds;
        redraw = false;
    }
    if (displayReady && !dimmed && millis() - lastActivity >= 60000) {
        panel.setBrightness(16);
        dimmed = true;
    }
    if (millis() - lastReport >= 3000) {
        lastReport = millis();
        report("periodic");
        diagnostics();
    }
    delay(5);
}
