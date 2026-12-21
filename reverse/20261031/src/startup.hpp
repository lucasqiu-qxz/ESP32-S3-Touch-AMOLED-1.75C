#pragma once
#include <cstddef>
#include <string_view>

namespace factory {
using Text = std::string_view;

// 0x420210E2..0x42021146，原代码先比长度，再逐字节比较名称。
constexpr bool useRegistryEntry(Text name) {
    return name != "Gravitysphere" && name != "Motion";
}

enum class BootResult {
    Ready, Display, Nvs, Phone, Theme, Begin, Registry, Install, FirstFrame, Diagnostics
};

// 0x4201FE5C，原 main.cpp 日志行号 491..690。这里还原调用顺序和错误分支。
// Port 是用于隔离板级依赖的替代接口。LVGL 的控件构造、锁和清理细节已折叠。
// Port::install 返回原安装结果中的应用 ID，正数表示成功。
template<class Port>
constexpr BootResult app_main(Port& p) {
    if (!p.startDisplay()) return BootResult::Display;  // 0x4201FED1
    if (!p.showLoading("ESP32-S3", "LOADING", "Preparing display..."))
        p.warn("loading UI");
    if (!p.displayOn()) p.warn("display on");

    p.stage("Initializing settings...", 14);
    int err = p.nvsInit();                              // 0x420206D0
    if (err == 0x110d || err == 0x1110) {
        // 原固件的恢复分支。此处只调用测试接口，未链接任何擦写驱动。
        err = p.nvsErase();
        if (err == 0) err = p.nvsInit();
    }
    if (err) return BootResult::Nvs;

    p.stage("Mounting internal storage...", 34);
    err = p.mountSpiffs();
    if (err && err != 0x103) p.warn("SPIFFS");         // 0x42020781..89
    p.stage("Starting audio...", 42);
    if (!p.startAudio()) p.warn("audio");

    p.stage("Building home screen...", 52);
    if (!p.createPhone()) return BootResult::Phone;
    if (!p.addTheme("466x466 Dark")) return BootResult::Theme;
    if (!p.beginPhone()) return BootResult::Begin;

    p.stage("Loading application registry...", 62);
    if (!p.initRegistry()) return BootResult::Registry;
    for (auto name : p.registryNames()) {
        if (useRegistryEntry(name) && p.install(name) < 1) return BootResult::Install;
    }
    // 0x4202114B 起是独立的应用获取和安装调用。Motion 只在这里安装一次。
    p.stage("Loading tools...", 72);
    constexpr Text tools[] = {"Calculator", "DrawPanel", "SpecAnalyzer", "Pomodoro", "Motion"};
    for (auto name : tools) {
        if (p.install(name) < 1) return BootResult::Install;
    }
    p.stage("Loading media...", 82);
    if (p.install("MusicPlayer") < 1) return BootResult::Install;
    p.stage("Loading system apps...", 91);
    if (p.install("Settings") < 1 || p.install("AIChats") < 1) return BootResult::Install;

    p.stage("Starting status services...", 96);
    if (!p.startStatusMonitor(1000)) p.warn("battery/Wi-Fi");
    p.finishLoading("Ready", 100);                      // 单独写标签与进度条
    if (!p.refreshFirstFrame()) return BootResult::FirstFrame;
    p.logReady();                                      // 0x42021719
    return p.startDiagnostics() ? BootResult::Ready : BootResult::Diagnostics;
}
} // namespace factory
