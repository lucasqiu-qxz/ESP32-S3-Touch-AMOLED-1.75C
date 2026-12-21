#pragma once
#include <array>
#include <cstddef>
#include <cstdint>

namespace factory {
// 字段名来自行为推断。布局由 0x4202CB40 的 28 字节拷贝及对各偏移的访问确定。
enum Phase : uint32_t { Focus = 0, Short = 1, Long = 2 };
struct TimerState {
    Phase phase = Focus;
    uint32_t running = 0;    // 原程序只读写偏移 4 的低字节，其余 3 字节为填充
    uint32_t remainingMs = 0;
    uint32_t totalMs = 0;
    uint32_t rounds = 0;
    uint32_t completions = 0;
    Phase lastFinished = Focus;
};
static_assert(sizeof(TimerState) == 28 && offsetof(TimerState, lastFinished) == 24);

class Pomodoro {
public:
    using Durations = std::array<int32_t, 3>;
    static constexpr Durations defaults{1500, 300, 900};   // DROM 0x3C2BD9B8
    static constexpr Durations maxima{7200, 3600, 3600};   // DROM 0x3C2BD9AC
    static constexpr const char* keys[] = {"focus_s", "short_s", "long_s"};
    static constexpr uint32_t rgb[] = {0xff6b57, 0x3cc48e, 0x4f8bff}; // 0x3C2BD9A0
    static constexpr const char* nvsNamespace = "pomodoro";
    static constexpr int64_t saveDelayUs = 1500000;        // 0x4202CE2C

    // 0x4202CA68，缺失或越界的配置回退到默认值。与手动编辑的截断行为不同。
    constexpr explicit Pomodoro(Durations saved = defaults) {
        for (size_t i = 0; i < 3; ++i)
            if (saved[i] >= 5 && saved[i] <= maxima[i]) seconds_[i] = saved[i];
        reset();
    }

    constexpr const Durations& durations() const { return seconds_; }

    // 0x4202CB40，读取快照时不修改定时器。到期事件由 onTimeout 单独处理。
    constexpr TimerState snapshot(int64_t nowUs) const {
        auto out = state_;
        if (out.running)
            out.remainingMs = deadlineUs_ > nowUs ? (deadlineUs_ - nowUs) / 1000 : 0;
        return out;
    }
    static constexpr uint32_t displaySeconds(uint32_t ms) { return (ms + 999) / 1000; }

    constexpr void start(int64_t nowUs) {                   // 0x4202CBB0
        if (state_.running || !state_.remainingMs) return;
        state_.running = 1;
        deadlineUs_ = nowUs + int64_t(state_.remainingMs) * 1000;
    }
    constexpr void pause(int64_t nowUs) {                   // 0x4202CC30
        state_ = snapshot(nowUs);
        state_.running = 0;
    }
    constexpr void reset() {                                // 0x4202CCA0
        state_.running = 0;
        state_.totalMs = state_.remainingMs = seconds_[state_.phase] * 1000;
    }
    constexpr void select(Phase phase) {                    // 0x4202CD48
        if (phase > Long || state_.running) return;
        state_.phase = phase;
        reset();
    }
    constexpr void onTimeout() {                            // 0x4202CA08
        if (!state_.running) return;
        state_.lastFinished = state_.phase;
        ++state_.completions;
        advance();
    }
    constexpr void skip() { advance(); }                    // 0x4202CCE8

    constexpr void setSeconds(Phase phase, int32_t value, int64_t nowUs) {
        if (phase > Long || state_.running) return;         // 0x4202CDA0
        if (value < 5) value = 5;
        if (value > maxima[phase]) value = maxima[phase];
        if (seconds_[phase] == value) return;
        seconds_[phase] = value;
        dirtyMask_ |= 1u << phase;
        if (phase == state_.phase) reset();
        saveAtUs_ = nowUs + saveDelayUs;
    }

    // 0x4202C8CC，按钮对象的 ID 和调时步长。界面如何选择秒/分由调用者提供。
    constexpr void button(unsigned id, bool secondsMode, int64_t nowUs) {
        const int step = secondsMode ? 1 : 60;
        const auto phase = state_.phase;
        switch (id) {
        case 1: reset(); break;
        case 2: setSeconds(phase, seconds_[phase] - step, nowUs); break;
        case 3: if (state_.running) pause(nowUs); else start(nowUs); break;
        case 4: setSeconds(phase, seconds_[phase] + step, nowUs); break;
        case 5: skip(); break;
        }
    }

    // 模拟原程序 0x4202C9A8 的延迟保存，调用者按掩码写入并提交 NVS。
    constexpr unsigned takeDirty(int64_t nowUs) {
        if (nowUs < saveAtUs_) return 0;
        const auto mask = dirtyMask_;
        dirtyMask_ = 0;
        return mask;
    }
private:
    constexpr void advance() {
        if (state_.phase != Focus) state_.phase = Focus;
        else if (++state_.rounds < 4) state_.phase = Short;
        else { state_.rounds = 0; state_.phase = Long; }
        reset();  // 进入下一阶段后等待用户启动
    }
    TimerState state_{};
    Durations seconds_ = defaults;
    int64_t deadlineUs_ = 0;
    int64_t saveAtUs_ = 0;
    unsigned dirtyMask_ = 0;
};
} // namespace factory
