#pragma once
#include "../app.hpp"
#include "../../focus.hpp"

namespace desk {
class FocusApp final : public App {
    uint32_t shown = 0;
public:
    void begin() override {
        focus::storageReady = focus::settings.begin(factory::Pomodoro::nvsNamespace);
        focus::loadSettings();
    }
    void tick(uint32_t, bool active) override {
        int64_t now = esp_timer_get_time();
        auto state = focus::timer.snapshot(now);
        if (state.running && state.remainingMs == 0) {
            focus::timer.onTimeout();
            focus::report("timeout");
            if (!active) notify(state.phase == factory::Focus ? "专注完成" : "休息结束");
            wake();
            invalidate();
        }
        focus::saveSettings(now);
        if (active && shown != factory::Pomodoro::displaySeconds(state.remainingMs))
            invalidate();
    }
    void tap(Point p) override {
        unsigned id = focus::buttonAt(p.x, p.y);
        if (!id) return;
        ++focus::taps;
        auto now = esp_timer_get_time();
        if (id == 1) {
            // The reconstructed reset only reloads the last edited duration.
            // On the desktop RESET restores this phase's original duration.
            auto phase = focus::timer.snapshot(now).phase;
            focus::timer.reset();
            focus::timer.setSeconds(phase, focus::testing ? 5 : factory::Pomodoro::defaults[phase], now);
            notify("已重置");
        } else {
            focus::timer.button(id, false, now);
        }
        focus::report("button");
        invalidate();
    }
    void draw() override {
        auto state = focus::timer.snapshot(esp_timer_get_time());
        shown = factory::Pomodoro::displaySeconds(state.remainingMs);
        focus::drawTimer(state, shown);
    }
};
} // namespace desk
