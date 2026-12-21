#include "startup.hpp"
#include "pomodoro.hpp"
#include "qmi8658.hpp"
using namespace factory;

namespace {
struct TestPort {
    int failures = 0, firstError = 0, mounts = 0, tries = 0, erases = 0;
    int warnings = 0, installed = 0, step = 0;
    bool ready = false;
    constexpr bool startDisplay() const { return true; }
    constexpr bool showLoading(Text, Text, Text) const { return true; }
    constexpr bool displayOn() const { return true; }
    constexpr int nvsInit() { return tries++ == 0 ? firstError : 0; }
    constexpr int nvsErase() { ++erases; return 0; }
    constexpr void warn(Text) { ++warnings; }
    constexpr int mountSpiffs() const { return mounts; }
    constexpr bool startAudio() const { return failures != 1; }
    constexpr bool createPhone() const { return true; }
    constexpr bool addTheme(Text t) const { return t == "466x466 Dark"; }
    constexpr bool beginPhone() const { return true; }
    constexpr bool initRegistry() const { return true; }
    // Feed the three known entries plus a synthetic Gravitysphere to exercise both filters.
    constexpr auto registryNames() const {
        return std::array<Text,4>{"Button Test","Crosshair","Motion","Gravitysphere"};
    }
    constexpr int install(Text name) {
        constexpr Text expected[] = {"Button Test","Crosshair","Calculator","DrawPanel","SpecAnalyzer",
                                     "Pomodoro","Motion","MusicPlayer","Settings","AIChats"};
        if (name != expected[installed] || (failures == 2 && name == "Pomodoro")) return 0;
        return ++installed;
    }
    constexpr bool startStatusMonitor(int period) const { return period == 1000; }
    constexpr void stage(Text, int pct) {
        constexpr int seq[] = {14,34,42,52,62,72,82,91,96,100};
        if (step >= 0 && pct == seq[step]) ++step;
        else step = -1;
    }
    constexpr void finishLoading(Text name, int pct) { if (name == "Ready") stage(name,pct); }
    constexpr bool refreshFirstFrame() const { return true; }
    constexpr void logReady() { ready = true; }
    constexpr bool startDiagnostics() const { return ready; }
};

constexpr bool testBoot() {
    TestPort p{1,0x110d,0x103};
    if (app_main(p) != BootResult::Ready || !p.ready || p.warnings != 1 || p.tries != 2 ||
        p.erases != 1 || p.step != 10 || p.installed != 10) return false;
    TestPort q{2,0x1110,1};
    if (app_main(q) != BootResult::Install || q.ready || q.warnings != 1 ||
        q.installed != 5 || q.erases != 1) return false;
    TestPort r{0,0x102};
    return app_main(r) == BootResult::Nvs && !r.erases && !r.ready;
}

struct TestBus {
    uint8_t regs[0x41]{};
    constexpr bool write(unsigned reg, uint8_t value) {
        regs[reg] = value;
        return true;
    }
    constexpr bool read(unsigned reg, uint8_t* dst, unsigned n) const {
        for (unsigned i = 0; i < n; ++i) dst[i] = regs[reg+i];
        return true;
    }
};
constexpr bool testImu() {
    TestBus bus;
    MotionSensor imu;
    MotionSensor::Sample out;
    if (imu.init(bus)) return false;
    bus.regs[0] = 5;
    if (!imu.init(bus) || bus.regs[2] != 0x60 || bus.regs[3] != 0x24 ||
        bus.regs[4] != 0x43 || bus.regs[6] != 3 || bus.regs[8] != 3) return false;
    bus.regs[0x30] = 0xfe;
    bus.regs[0x31] = bus.regs[0x32] = 0xff;
    bus.regs[0x33] = 128;
    bus.regs[0x34] = 25;
    bus.regs[0x36] = 0x10;
    bus.regs[0x3b] = 0xc0;
    bus.regs[0x3c] = 0xff;
    if (!imu.read(bus,out) || out.timestamp != 0xfffffe || out.celsius != 25.5f ||
        out.accel[0] != 9.807f || out.gyro[0] != -1.f) return false;
    bus.regs[0x30] = 1;
    bus.regs[0x31] = bus.regs[0x32] = 0;
    return imu.read(bus,out) && out.timestamp == 0x1000001;
}

constexpr bool testTimer() {
    Pomodoro p({4,3601,3600});
    if (p.durations()[0]!=1500 || p.durations()[1]!=300 || p.durations()[2]!=3600) return false;
    p.setSeconds(Focus,0,100);
    p.button(4,true,200);
    if (p.durations()[0]!=6 || p.takeDirty(1500100) || p.takeDirty(1500200)!=1) return false;
    p.start(2000000);
    p.select(Long);
    p.setSeconds(Focus,42,2500000);
    p.pause(3000100);
    if (p.snapshot(3000100).remainingMs != 4999 || p.displaySeconds(4999) != 5) return false;
    p.button(1,false,4000000);
    if (p.snapshot(4000000).remainingMs != 6000) return false;
    p.button(4,false,5000000);
    p.setSeconds(Short,9999,6000000);
    return p.durations()[0]==66 && p.durations()[1]==3600 && p.takeDirty(7500000)==3;
}
static_assert(testBoot());
static_assert(testImu());
static_assert(testTimer());

// Compile actual C++ results into a dedicated section for comparison on the host.
struct Case {
    uint32_t skip;
    Pomodoro::Durations seconds;
    TimerState before, after;
};
static_assert(sizeof(Case) == 72);
constexpr auto vectors() {
    std::array<Case, 96> result{};
    size_t j = 0;
    for (auto times : {Pomodoro::defaults, Pomodoro::Durations{5,61,3600}})
        for (int rounds = 0; rounds < 4; ++rounds)
            for (Phase phase : {Focus,Short,Long})
                for (unsigned run = 0; run < 2; ++run)
                    for (unsigned skip = 0; skip < 2; ++skip) {
                        Pomodoro p(times);
                        for (int k = 0; k < rounds; ++k) {
                            p.start(0);
                            p.onTimeout();
                            p.skip();
                        }
                        p.select(phase);
                        if (run) p.start(0);
                        auto before = p.snapshot(0);
                        if (skip) p.skip(); else p.onTimeout();
                        result[j++] = Case{skip,times,before,p.snapshot(0)};
                    }
    return result;
}
__attribute__((used, section(".timer_cases"))) constexpr auto matrix = vectors();
} // namespace
