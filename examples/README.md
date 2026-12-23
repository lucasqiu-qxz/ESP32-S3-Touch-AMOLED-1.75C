# 1.75C 硬件参考示例 · Standalone board examples

[圆屏桌面](../README_ZH.md) · [Desktop project](../README.md) · [编译与备份](../PLATFORMIO_ZH.md)

这里保留了 12 个独立的硬件示例和随板驱动。要运行带 RoundLink 的圆屏桌面，请在仓库根目录使用 `pio run -e amoled_desktop`。这些示例各有自己的入口和分区设置，烧录前先备份开发板。项目自动构建覆盖根目录的三个 PlatformIO 环境和安卓助手。

The 12 examples below are standalone hardware projects. The desktop uses the [bundled Arduino libraries](arduino/libraries/) and [ES8311 driver](arduino/examples/07_ES8311/es8311.c) directly. Keep these files in place. The versions below describe the original examples. The [desktop build](../platformio.ini) has its own toolchain and partition layout.

## Arduino

原示例环境为 Arduino-ESP32 3.3.11。打开对应草图并按各自说明配置开发板和库。

| 示例 · Sketch | 功能 · Purpose | 文档 · Guide |
| --- | --- | --- |
| 01_HelloWorld | 屏幕初始化 · Display initialization | [中文](arduino/examples/01_HelloWorld/README_ZH.md) · [EN](arduino/examples/01_HelloWorld/README.md) |
| 02_GFX_AsciiTable | 字符渲染 · Text rendering | [中文](arduino/examples/02_GFX_AsciiTable/README_ZH.md) · [EN](arduino/examples/02_GFX_AsciiTable/README.md) |
| 03_LVGL_AXP2101_ADC_Data | 电源数据 · Power telemetry | [中文](arduino/examples/03_LVGL_AXP2101_ADC_Data/README_ZH.md) · [EN](arduino/examples/03_LVGL_AXP2101_ADC_Data/README.md) |
| 04_LVGL_QMI8658_ui | 六轴数据 · IMU viewer | [中文](arduino/examples/04_LVGL_QMI8658_ui/README_ZH.md) · [EN](arduino/examples/04_LVGL_QMI8658_ui/README.md) |
| 05_LVGL_Widgets | 触摸交互 · Widgets and touch | [中文](arduino/examples/05_LVGL_Widgets/README_ZH.md) · [EN](arduino/examples/05_LVGL_Widgets/README.md) |
| 06_ES7210 | 麦克风 · Microphone input | [中文](arduino/examples/06_ES7210/README_ZH.md) · [EN](arduino/examples/06_ES7210/README.md) |
| 07_ES8311 | 音频输出 · Audio output | [中文](arduino/examples/07_ES8311/README_ZH.md) · [EN](arduino/examples/07_ES8311/README.md) |

## ESP-IDF

原示例配置针对 ESP-IDF 5.5.5 和 6.0.2。进入具体示例目录后执行 `idf.py set-target esp32s3 build`。部分工程需要联网下载组件。

| 示例 · Project | 功能 · Purpose | 文档 · Guide |
| --- | --- | --- |
| 01_AXP2101 | 电池和供电 · Battery and power | [中文](esp-idf/01_AXP2101/README_ZH.md) · [EN](esp-idf/01_AXP2101/README.md) |
| 02_lvgl_demo_v9 | 图形性能 · LVGL benchmark | [中文](esp-idf/02_lvgl_demo_v9/README_ZH.md) · [EN](esp-idf/02_lvgl_demo_v9/README.md) |
| 03_esp-brookesia | 应用界面 · ESP-Brookesia UI | [中文](esp-idf/03_esp-brookesia/README_ZH.md) · [EN](esp-idf/03_esp-brookesia/README.md) |
| 04_Immersive_block | 运动交互 · Motion graphics | [中文](esp-idf/04_Immersive_block/README_ZH.md) · [EN](esp-idf/04_Immersive_block/README.md) |
| 05_Spec_Analyzer | 麦克风频谱 · Spectrum analyzer | [中文](esp-idf/05_Spec_Analyzer/README_ZH.md) · [EN](esp-idf/05_Spec_Analyzer/README.md) |
