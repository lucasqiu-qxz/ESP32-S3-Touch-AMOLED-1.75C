#pragma once
#include "amoled.hpp"
#include <Preferences.h>
#include <esp_timer.h>
#include "pomodoro.hpp"

namespace focus {
using namespace amoled;
using factory::Pomodoro;
using factory::TimerState;
inline Pomodoro timer;
inline Pomodoro normalSession;
inline Preferences settings;
inline bool storageReady = false;
inline bool testing = false;
inline bool redraw = true;
inline unsigned pendingSave = 0;
inline uint32_t taps = 0;
constexpr const char *phases[] = {"FOCUS", "SHORT BREAK", "LONG BREAK"};

inline void loadSettings() {
    auto durations = Pomodoro::defaults;
    if (storageReady) {
        for (size_t i = 0; i < durations.size(); ++i)
            durations[i] = settings.getInt(Pomodoro::keys[i], durations[i]);
    }
    timer = Pomodoro(durations);
}

inline void saveSettings(int64_t now) {
    if (testing || !storageReady) return;
    static int64_t retryAt = 0;
    pendingSave |= timer.takeDirty(now);
    if (!pendingSave || now < retryAt) return;
    for (size_t i = 0; i < timer.durations().size(); ++i) {
        const unsigned bit = 1u << i;
        if (!(pendingSave & bit)) continue;
        int value = timer.durations()[i];
        if (settings.putInt(Pomodoro::keys[i], value) == sizeof(int)) {
            pendingSave &= ~bit;
            Serial.printf("SAVED %s=%d\n", Pomodoro::keys[i], value);
        } else {
            Serial.printf("SAVE_FAILED %s\n", Pomodoro::keys[i]);
            retryAt = now + 5000000;
        }
    }
}

constexpr int controlsY = 300;
constexpr int sideOffset = 113;
constexpr uint16_t surface = RGB565(32, 37, 47);
constexpr uint16_t muted = RGB565(167, 179, 198);

inline void drawTimer(const TimerState &state, uint32_t seconds) {
    const auto rgb = Pomodoro::rgb[state.phase];
    const uint16_t accent = RGB565(rgb >> 16, rgb >> 8, rgb & 255);
    screen.fillScreen(RGB565_BLACK);
    screen.fillArc(cx, cy, 228, 220, 0, 360, surface);
    const float angle = 360.f * state.remainingMs / state.totalMs;
    if (angle > 0) screen.fillArc(cx, cy, 228, 220, 270, 270 + angle, accent);
    for (unsigned i = 0; i < 4; ++i) {
        const int x = cx - 42 + i * 28;
        if (i < state.rounds || state.phase == factory::Long)
            screen.fillCircle(x, 60, 6, accent);
        else
            screen.drawCircle(x, 60, 6, muted);
    }
    centered(phases[state.phase], 87, 4, accent);
    char timeText[12];
    snprintf(timeText, sizeof(timeText), "%02u:%02u", unsigned(seconds / 60), unsigned(seconds % 60));
    centered(timeText, 135, 11, RGB565_WHITE);
    const char *status = state.running ? "RUNNING" :
        state.remainingMs < state.totalMs ? "PAUSED" : "READY";
    centered(testing ? "TEST MODE" : status, 229, 2, muted);

    for (int sign : {-1, 1}) {
        int x = cx + sign * sideOffset;
        uint16_t ink = state.running ? 0x5B0E : RGB565_WHITE;
        screen.fillCircle(x, controlsY, 34, surface);
        screen.fillRoundRect(x - 14, controlsY - 3, 29, 7, 3, ink);
        if (sign > 0) screen.fillRoundRect(x - 3, controlsY - 14, 7, 29, 3, ink);
    }
    screen.fillCircle(cx, controlsY, 44, accent);
    if (state.running) {
        for (int x : {cx - 15, cx + 5})
            screen.fillRoundRect(x, controlsY - 17, 10, 35, 3, RGB565_BLACK);
    } else {
        screen.fillTriangle(cx - 10, controlsY - 19, cx - 10, controlsY + 19,
                            cx + 19, controlsY, RGB565_BLACK);
    }
    screen.fillRoundRect(cx - 121, 359, 114, 48, 24, surface);
    screen.fillRoundRect(cx + 7, 359, 114, 48, 24, surface);
    screen.setTextColor(RGB565_WHITE);
    screen.setCursor(cx - 94, 376);
    screen.print("RESET");
    screen.setCursor(cx + 40, 376);
    screen.print("SKIP");
}

inline void report(const char *event) {
    auto t = timer.snapshot(esp_timer_get_time());
    Serial.printf("TIMER %s phase=%u run=%u left=%u total=%u rounds=%u done=%u test=%d taps=%u up=%lu\n",
                  event, unsigned(t.phase), unsigned(t.running), unsigned(t.remainingMs),
                  unsigned(t.totalMs), unsigned(t.rounds), unsigned(t.completions),
                  testing, unsigned(taps), millis());
}

inline unsigned buttonAt(int x, int y) {
    unsigned id = 0;
    if (abs(y - controlsY) <= 46) {
        if (abs(x - cx) <= 50) id = 3;
        else if (abs(x - cx + sideOffset) <= 45) id = 2;
        else if (abs(x - cx - sideOffset) <= 45) id = 4;
    } else if (y >= 352 && y <= 414 && abs(x - cx) <= 126 && abs(x - cx) > 4) {
        id = x < cx ? 1 : 5;
    }
    return id;
}
} // namespace focus
