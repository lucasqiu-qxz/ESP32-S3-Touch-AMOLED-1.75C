# 1.75C 出厂固件 20261031 的局部还原

[圆屏桌面](../../README_ZH.md) · [桌面资源生成脚本](../../scripts/desktop_assets.py) · [出厂镜像](../../firmware/README_ZH.md)

当前项目使用这里的计时与传感器模块，并依据 `evidence.json` 校验和提取八个桌面图标。编译桌面无需手动运行还原脚本。

分析对象为 [微雪发布的 16 MiB 合并镜像](../../firmware/ESP32-S3-Touch-AMOLED-1.75C_FactoryOnly_20261031.bin)。可先打开本地 `build/index.html`，点击应用图标查看函数和资源地址，再对比番茄钟两条执行路径。生成方法见下文。

三个 C++17 模块可以独立编译测试。原工程的局部变量名、注释、完整类型与构建配置无法从这份镜像精确恢复。函数名和接口按行为重建，LVGL 控件树、任务调度、音频和小智服务尚未完整还原。这里没有可直接烧录的整机工程。

在 1.75C 上测试番茄钟和 QMI8658 时，使用仓库根目录的 [amoled_pomodoro 测试程序](../../src/pomodoro.cpp) 和[实机步骤](../../PLATFORMIO_ZH.md#番茄钟实机测试)。界面和板级适配单独编写，直接调用此目录的计时与传感器模块。

| 入口 | 能核实的内容 |
| --- | --- |
| [src/startup.hpp](src/startup.hpp) | 启动顺序、错误分支、注册过滤与应用安装。用 Port 隔离板级调用 |
| [src/pomodoro.hpp](src/pomodoro.hpp) | 计时状态、按键、阶段切换、时长限制及延迟保存 |
| [src/qmi8658.hpp](src/qmi8658.hpp) | Motion 选择的寄存器设置、时间戳回绕和单位换算。用 Bus 接入 I²C |
| [evidence.json](evidence.json) | 分区、地址、应用、图标摘要、路径字符串及 SPIFFS 文件清单 |
| [recover.py](recover.py) · [verify.py](verify.py) · [tests/cases.cpp](tests/cases.cpp) | 提取证据、生成分析文件、编译测试、比较原始指令与还原代码 |

## 在本机复现

在仓库根目录运行以下 PowerShell 命令。需要 Python 3.9 或更新版及 PlatformIO 的 `toolchain-xtensa-esp-elf`。脚本也会在 PATH 中查找 `xtensa-esp-elf-objdump`、`objcopy` 和 `g++`。Python 仅用标准库。全程离线，不访问串口或写入设备。

```powershell
$py = "$HOME\.platformio\penv\Scripts\python.exe"
& $py .\reverse\20261031\recover.py
if ($LASTEXITCODE -ne 0) { throw "提取失败" }
& $py .\reverse\20261031\verify.py
if ($LASTEXITCODE -ne 0) { throw "验证失败" }
Invoke-Item .\reverse\20261031\build\index.html
```

`recover.py` 先核对整份文件的 SHA-256、引导程序和应用镜像的校验值，再按人工定位的指令地址解码。换版本时会停止，以免套用错误地址。它重建 `evidence.json` 和基础页面。已有证据文件时，单独运行 `verify.py` 即可重新验证并生成带对照表的完整页面。

`build/` 由 Git 忽略。里面的 `index.html` 内嵌 10 个图标的原始像素，`selected.asm` 按地址节选反汇编，`factory-analysis.elf` 以原始加载地址保存六段内容并添加人工符号。这个 ELF 仅供定位和反汇编，没有原始调试信息，**请勿烧录**。

## 如何从镜像定位应用

| 项目 | 读出的值 |
| --- | --- |
| 应用描述符 | `esp32-s3-touch-amoled-1-75c-fac`，`v1.0.1-12-g198d6b9-dirty` |
| 构建环境与时间 | ESP-IDF `v6.1`，`Oct 30 2026 17:42:27` |
| `model` | 镜像偏移 `0x110000`，模型 `wn9_nihaoxiaozhi_tts`，元数据含“你好小智” |
| `factory` | 镜像偏移 `0x200000`，分区 8 MiB，应用镜像含摘要共 5,624,096 字节 |
| `storage` | 镜像偏移 `0xA00000`，SPIFFS 共 18 个文件，含 3 个 MP3、12 个 OGG、2 个字体文件和 README |

下文地址均为 CPU 虚拟地址。IROM 的 `0x42000020` 对应文件偏移 `0x510020`，DROM 的 `0x3C230020` 对应 `0x200020`。例如 `app_main` 的文件偏移是 `0x510020 + (0x4201FE5C - 0x42000020) = 0x52FE5C`。

1. 镜像入口为 `0x40379B30`。IDF 主任务中，调用和返回日志之间的 `0x42009B8B` 执行 `call8 0x4201FE5C`。目标函数又引用了 `./main/main.cpp`、`app_main` 和行号 491。
2. 在该函数中，九组字符串和进度值传给 `0x4201F998`，依次是 14、34、42、52、62、72、82、91、96%。末尾单独设置 Ready 和 100%。每个调用点见 `stages[].call`。
3. 表 `0x3C537EC8` 中三个初始化入口引用 Button Test、Crosshair 和 Motion。注册与枚举代码引用同一容器 `0x3FCACC18`。循环在 `0x420210E2` 起比较名称，命中 Gravitysphere 或 Motion 时跳过 `0x4202111A` 的安装调用。前两个应用因此推断走公共安装路径。仅凭 Gravitysphere 的名称无法确定桌面存在这个应用。
4. 其余八次独立安装按以下顺序调用 `0x4201FA00`。Motion 在这一阶段安装。表格表示代码顺序，桌面排序和安装成功与否取决于实际运行。

| 应用 | 获取实例 | 安装调用点 |
| --- | --- | --- |
| Calculator | `0x42021AE0` | `0x42021162` |
| DrawPanel | `0x420230B0` | `0x4202119E` |
| SpecAnalyzer | `0x4202D8CC` | `0x420211DA` |
| Pomodoro | `0x4202BE60` | `0x42021216` |
| Motion | `0x4201C89C` | `0x42021252` |
| MusicPlayer | `0x4202488C` | `0x4202129E` |
| Settings | `0x4203D3A8` | `0x420212EA` |
| AIChats | `0x42031F08` | `0x42021326` |

## 番茄钟如何验证

`0x3FCACE28` 起的 28 字节保存七个字段。偏移 0 是阶段，偏移 4 的低字节是运行标记，偏移 8、12 分别是剩余和总毫秒数，偏移 16、20、24 分别记录周期内轮数、累计到期次数和上次到期阶段。每次切换阶段后等待用户再次启动。

以已经推进三轮、正在进行第四轮专注为例，两条路径都会进入 900 秒长休息并清零周期轮数。自然到期会把累计到期次数从 3 增至 4，手动跳过仍为 3。休息自然结束也计入累计到期次数。

- 默认专注、短休息、长休息分别为 1500、300、900 秒，表位于 `0x3C2BD9B8`。上限分别为 7200、3600、3600 秒，下限均为 5 秒。读出非法配置回退默认值，手动编辑则限制在有效范围。
- NVS 命名空间为 `pomodoro`，键为 `focus_s`、`short_s`、`long_s`。修改后延迟 1.5 秒保存。还原代码只返回待写字段的掩码。
- `verify.py` 用 Xtensa 编译器在编译期计算 C++ 前后状态，并通过 `.timer_cases` 导出。另一路从 BIN 取指令，经 objdump 解码，使用小型解释器分别执行到期块 `[0x4202CA16, 0x4202CA5D)` 和跳过块 `[0x4202CD01, 0x4202CD3E)`。
- 比较覆盖两套时长 × 四种轮数 × 三种阶段 × 两种运行状态 × 两种事件，共 96 例，每例核对七个字段。该测试直接触发事件，范围不含真实等待、锁、定时器调度、NVS 写入或界面刷新。启动与传感器另用模拟接口做编译期断言。

## 和官方示例交叉核对

- [03_esp-brookesia](../../examples/esp-idf/03_esp-brookesia/main/main.cpp) 提供 Phone、LVGL 锁和应用安装流程。[Manager::initAppFromRegistry](../../examples/esp-idf/03_esp-brookesia/components/brookesia_core/systems/base/esp_brookesia_base_manager.cpp) 展示了名称和实例的来源。出厂版的筛选、进度和独立安装顺序取自 BIN。
- [04_Immersive_block](../../examples/esp-idf/04_Immersive_block/main/main.c) 可对照 QMI8658 配置。出厂 Motion 在 `0x4201CA9C` 附近指定地址 `0x6B`，`0x4202B9E8` 读取时间戳和六轴数据。模拟测试覆盖设备 ID、寄存器终值、负数、单位换算和 24 位时间戳回绕。
- [05_Spec_Analyzer](../../examples/esp-idf/05_Spec_Analyzer/main/main.c) 使用 1024 点 FFT 与 Hann 窗。出厂版 `0x4202DC4A` 附近也有 1024 和相应日志。这里仅确认这一处理步骤，未推定两者的音频采集和绘制过程完全相同。
