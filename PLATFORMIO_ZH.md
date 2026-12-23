# ESP32-S3-Touch-AMOLED-1.75C 桌面与单项测试

[项目主页](README_ZH.md) · [手机助手](mobile/README.md) · [自动构建](https://github.com/lucasqiu-qxz/ESP32-S3-Touch-AMOLED-1.75C/actions/workflows/build.yml) · [本地同步](#本地版本管理)

在 VS Code 中用 **打开文件夹** 打开包含 [platformio.ini](platformio.ini) 的仓库根目录。
默认环境为 `amoled_desktop`，只包含相册、我的宠物、码表和设置。修改 `custom_apps` 可[选择应用和检查内存](docs/ai/BUILD.md)。在 PlatformIO 中选择 **Build** 编译，选择 **Upload** 烧录，选择 **Monitor** 查看串口。见[桌面使用与添加应用](docs/DESKTOP_ZH.md)、[手机 GPS 码表](docs/DESKTOP_ZH.md#手机-gps-码表)。
更换设备或原有固件时，先备份 Flash。烧录会更换引导程序和分区表。

## 在 Windows 上运行

下面的 PowerShell 命令从仓库根目录执行。本机实测串口为 `COM9`，换 USB 接口后可用 `device list` 核对端口。

```powershell
$pio = "$HOME\.platformio\penv\Scripts\pio.exe"
& $pio device list
& $pio run -e amoled_desktop
```

确认端口和备份后，关闭正在占用该串口的程序，再执行烧录和监视。按 Ctrl+C 退出监视。

```powershell
& $pio run -e amoled_desktop -t upload --upload-port COM9
& $pio device monitor --port COM9 --baud 115200
```

## 三色块独立测试

把上面两处环境名称改为 `amoled_175c` 就能单独运行原始三色块程序。桌面清单中加入 `touch` 并重新编译后，也能在“触摸”中查看三色块与坐标。

圆屏从左到右显示红、绿、蓝三个色块。触摸后白边圆点跟随手指，屏幕显示最后一次坐标。
闲置 60 秒会调低亮度，触摸可恢复。串口每 3 秒输出状态，`samples` 是有效坐标采样数，同一次触摸可能产生多个样本。

2026-12-21 实机已完成编译、USB 烧录和写入校验。屏幕颜色、触点及坐标变化经目视确认。
以下为一次从左至右的实测摘录。

```text
TOUCH x=135 y=173
TOUCH x=233 y=185
TOUCH x=342 y=181
up=57s flash=32MiB psram=8MiB CO5300=frame-sent touch=CST9217 samples=18 x=342 y=181
```

`frame-sent` 表示程序已发送画面。若屏幕有异常，请同时检查实际画面和串口输出。
若出现 `touch=offline`，请检查触摸复位脚和 I²C 总线。本次未测试麦克风、扬声器、IMU 和电池管理。

## 番茄钟实机测试

独立测试环境 `amoled_pomodoro` 使用同一分区表和[圆屏与触控驱动](src/amoled.hpp)，在 [src/pomodoro.cpp](src/pomodoro.cpp) 中调用[番茄钟](reverse/20261031/src/pomodoro.hpp)和 [QMI8658](reverse/20261031/src/qmi8658.hpp)。下述命令适用于独立版。桌面版请运行 [test_desktop.py](scripts/test_desktop.py)。

先按下文核对分区与备份。以下命令在仓库根目录执行，Upload 会同时写入引导程序、分区表、启动选择数据和应用。已烧录番茄钟时只需执行最后一行。先关闭串口监视器，等待计时停止，测试期间不要触屏。

```powershell
$pio = "$HOME\.platformio\penv\Scripts\pio.exe"
$py = "$HOME\.platformio\penv\Scripts\python.exe"
& $pio run -e amoled_pomodoro
& $pio run -e amoled_pomodoro -t upload --upload-port COM9
& $py .\scripts\test_pomodoro.py COM9
```

- 正常模式默认专注 25 分钟、短休息 5 分钟、长休息 15 分钟。中央圆钮开始或暂停，左右减号和加号在停止计时时调整当前阶段，每次 1 分钟。RESET 重置当前阶段，SKIP 跳到下一阶段。每次到期需手动启动下一段。修改时长 1.5 秒后保存到测试分区的 NVS。
- [串口测试](scripts/test_pomodoro.py)用 `T` 暂存已停止的会话，切到每段 5 秒的内存测试模式。它检查调整、暂停、继续、重置、8 次真实到期和跳过，再用 `N` 恢复原会话。中途断开时可发送 `N` 返回。串口数字 `1` 到 `5` 依次对应 RESET、减、开始或暂停、加、SKIP。正常模式下这组命令也会生效。
- 在 115200 波特率下发送 `?` 可读取计时、显示初始化、触控识别、NVS 和六轴数据。阶段 `0/1/2` 依次为专注、短休息、长休息。串口按键测试不涵盖实际触摸和显示效果。点按时检查 `TOUCH` 坐标、按键号和屏幕状态是否一致。

### 2026-12-22 实机记录

COM9 上原有测试分区表与本次构建一致。已先备份 8–10 MiB 区域，随后只向 `0x810000` 写入 417,024 字节应用并通过写入校验。首次刷写、分区不一致时请按本文的备份和完整上传步骤操作。

8 段各设 5 秒，按板端 `millis()` 从开始到到期事件依次为 5004、5005、5002、5001、5004、5002、5004、5004 毫秒。第四轮专注到期切到长休息，长休息到期回到专注。之后两次手动跳过，累计到期次数仍是 8。退出测试后恢复原会话。这一结果只覆盖短时调度，未测整段 25 分钟的时钟漂移。

另已目视确认圆屏显示正常，触摸日志记录了开始、暂停、加减时长和重置。专注时长写入 NVS，复位后保留。六轴数据与时间戳均有变化。串口测试脚本沿用 `DTR=1`、`RTS=0`，避免关闭串口时复位。重新连接后板端运行时间连续增长。

## 工程结构

- [桌面入口](src/desktop/main.cpp)、[应用列表](scripts/desktop_profile.py)、[独立三色块入口](src/main.cpp) 和 [独立番茄钟入口](src/pomodoro.cpp) 使用 Arduino 框架、CO5300 和 CST9217。完整帧缓冲占用约 424 KiB。
- [pin_config.h](examples/arduino/libraries/board_config/pin_config.h) 提供板级引脚。屏幕使用 QSPI 和 6 列偏移，触控使用 SDA 15、SCL 14、INT 11、RST 2，地址为 `0x5A`。
- 实测使用 PlatformIO Core 6.2.0、Espressif32 9.0.0、Arduino-ESP32 4.0.0、GFX 1.6.4 和 SensorLib 0.3.3。[驱动选择脚本](scripts/select_drivers.py) 只编译当前屏幕需要的 GFX 源文件，避开旧版并口驱动的 GPIO 类型错误。换用其他显示驱动时需同步更新该列表。
- [硬件参考示例](examples/README.md)包含 7 个 Arduino 草图和 5 个 ESP-IDF 工程。项目直接使用本仓库的驱动、[ES8311 源码](examples/arduino/examples/07_ES8311/es8311.c)和 [20261031 出厂镜像](firmware/README_ZH.md)中的图标。请保留这些文件。

## 自动编译和产物

推送到 `main`、推送 `v*` 标签、提交拉取请求或在 [Actions](https://github.com/lucasqiu-qxz/ESP32-S3-Touch-AMOLED-1.75C/actions/workflows/build.yml) 手动运行时，[构建流程](.github/workflows/build.yml)会检出本次提交并执行两个任务。

- **PlatformIO** 在 Linux 上用 Python 3.11 和 PlatformIO Core 6.2.0 编译三个环境，检查分区容量。桌面从随仓库提供的 Unifont 提取所需汉字，Windows 本地编译使用 Microsoft YaHei UI。不同系统生成的字形和固件大小会有差异。
- **RoundLink** 在 Windows 上用 JDK 17 和 Android SDK 35 重建 APK、验证临时签名并运行通信、二维码和裁剪测试。这个任务不会改写仓库里的 APK，也不读取本机签名密钥。

从成功运行的 Artifacts 下载 `amoled-firmware`。各环境有独立子目录，`boot_app0.bin`、`partitions.csv` 和本文在包的根目录。下表用于核对文件，日常烧录建议使用上面的 PlatformIO Upload。

| 文件 | 写入地址 | 内容 |
| --- | --- | --- |
| `环境名/bootloader.bin` | `0x0` | 引导程序 |
| `环境名/partitions.bin` | `0x8000` | 分区表 |
| `boot_app0.bin` | `0xE000` | 启动选择数据 |
| `环境名/firmware.bin` | `0x810000` | 对应应用 |

桌面产物还包含 `amoled_desktop/memory.html` 与 `memory.json`，用于核对编译清单和内存。各分区文件不能拼接后直接从零地址写入。自动编译不会连接实物，显示、触控和手机配对仍需[板上测试](docs/DESKTOP_ZH.md#板上回归)。

## 分区和备份

本次实测设备的原镜像在 8–10 MiB 区间为空。为避开已用数据，[分区表](partitions.csv) 把测试用 NVS 放在 `0x800000`，应用放在 `0x810000`，应用上限为 2,031,616 字节。修改应用起始地址时也要修改 `board_upload.offset_address`。

烧录还会写入 `0x0` 的引导程序、`0x8000` 的分区表和 `0xE000` 的启动选择数据。当前只有一个应用分区。其他固件的布局可能不同，不能假设这些位置仍为空。请使用 PlatformIO Upload，单独的 `firmware.bin` 不能从地址零烧录。

### 首次上传前备份

先编译一次以安装工具链，然后在仓库根目录执行以下 PowerShell 命令。关闭串口监视器并替换端口号。读取后请把镜像和同名 `.sha256` 文件一并妥善保存。备份可能含照片、配对信息和设置。Git 会忽略 `backups/`、`.pio/` 和 `.tools/`。

```powershell
$tool = "$HOME\.platformio\packages\tool-esptool\esptool.exe"
$port = 'COM9'
New-Item -ItemType Directory -Force -Path .\backups | Out-Null
$backup = ".\backups\before-upload-$(Get-Date -Format yyyyMMdd-HHmmss).bin"
& $tool --chip esp32s3 --port $port --baud 921600 read-flash 0x0 0x2000000 $backup
if ($LASTEXITCODE -ne 0 -or (Get-Item -LiteralPath $backup -ErrorAction Stop).Length -ne 33554432) {
    throw 'Incomplete backup'
}
(Get-FileHash -Algorithm SHA256 -LiteralPath $backup -ErrorAction Stop).Hash |
    Set-Content -LiteralPath "$backup.sha256" -Encoding ascii
```

### 恢复本机的备份

**仅在需要回退时执行。恢复会覆盖整片 Flash，包括测试程序和备份之后的设置。**
请连接原来那块板，核实端口并退出串口监视器。以下命令使用 esptool 5.4.0，先检查文件再写回，完成后自动复位。

```powershell
$backup = Read-Host '输入原板备份 .bin 文件路径'
$tool = "$HOME\.platformio\packages\tool-esptool\esptool.exe"
$port = 'COM9'
$expected = ((Get-Content -LiteralPath "$backup.sha256" -ErrorAction Stop) -split '\s+')[0]
if ((Get-Item -LiteralPath $backup -ErrorAction Stop).Length -ne 33554432 -or
    (Get-FileHash -LiteralPath $backup -Algorithm SHA256 -ErrorAction Stop).Hash -ne $expected) {
    throw 'Backup size or checksum mismatch'
}
& $tool --chip esp32s3 --port $port --baud 921600 write-flash --flash-size keep --flash-mode keep --flash-freq keep 0x0 $backup
if ($LASTEXITCODE -ne 0) { throw 'Flash restore failed' }
```

## 本地版本管理

唯一远端为 [lucasqiu-qxz/ESP32-S3-Touch-AMOLED-1.75C](https://github.com/lucasqiu-qxz/ESP32-S3-Touch-AMOLED-1.75C)。`main` 跟踪 `origin/main`，拉取与推送均使用 `https://github.com/lucasqiu-qxz/ESP32-S3-Touch-AMOLED-1.75C.git`。保留的硬件代码随本项目维护，无需添加其他远端。

首次在其他机器上操作，请使用支持 SHA-256 的新版 Git 直接克隆。已有本地副本可跳过这一步。

```powershell
git clone https://github.com/lucasqiu-qxz/ESP32-S3-Touch-AMOLED-1.75C.git
cd ESP32-S3-Touch-AMOLED-1.75C
```

日常工作先确认分支、远端和工作区状态。使用本机便携 Git 时可以在 PowerShell 中临时加入 PATH。工作区干净时再拉取，若分支已分叉，`--ff-only` 会停止，便于先核对双方提交。

```powershell
if (Test-Path .\.tools\cmd\git.exe) { $env:Path = "$PWD\.tools\cmd;$env:Path" }
git status -sb
git remote -v
git rev-parse --show-object-format
git pull --ff-only origin main
```

编译通过后，只暂存本次要提交的文件。假设这次修改了桌面入口，可以这样同步。

```powershell
git add -- src/desktop/main.cpp
git diff --cached
git commit -m "Update desktop startup"
git push origin main
git fetch origin
git rev-list --left-right --count main...origin/main
```

最后一行返回 `0  0` 表示两边没有独有提交。再用 `git status -sb` 检查工作区，并在 [Actions](https://github.com/lucasqiu-qxz/ESP32-S3-Touch-AMOLED-1.75C/actions/workflows/build.yml) 核对本次构建。若出现 `mismatched algorithms`，请确认对象格式为 `sha256`。新建自动化工作目录时需先执行 `git init --object-format=sha256`，不要手动修改已有仓库的对象格式。
