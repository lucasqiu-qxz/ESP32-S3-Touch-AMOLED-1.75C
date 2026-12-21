# ESP32-S3-Touch-AMOLED-1.75C 圆屏和触摸测试

在 VS Code 中用 **打开文件夹** 打开包含 [platformio.ini](platformio.ini) 的仓库根目录。
在 PlatformIO 的 `amoled_175c` 环境中选择 **Build** 编译，选择 **Upload** 烧录，选择 **Monitor** 查看串口。
更换设备或原有固件时，先备份 Flash。烧录会更换引导程序和分区表。

## 在 Windows 上运行

下面的 PowerShell 命令从仓库根目录执行。本机实测串口为 `COM9`，换 USB 接口后可用 `device list` 核对端口。

```powershell
$pio = "$HOME\.platformio\penv\Scripts\pio.exe"
& $pio device list
& $pio run -e amoled_175c
```

确认端口和备份后，关闭正在占用该串口的程序，再执行烧录和监视。按 Ctrl+C 退出监视。

```powershell
& $pio run -e amoled_175c -t upload --upload-port COM9
& $pio device monitor --port COM9 --baud 115200
```

## 验证结果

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

## 工程结构

- [src/main.cpp](src/main.cpp) 是 PlatformIO 入口，使用 Arduino 框架、CO5300 和 CST9217。完整帧缓冲占用约 424 KiB。
- [pin_config.h](examples/arduino/libraries/board_config/pin_config.h) 提供板级引脚。屏幕使用 QSPI 和 6 列偏移，触控使用 SDA 15、SCL 14、INT 11、RST 2，地址为 `0x5A`。
- 实测使用 PlatformIO Core 6.2.0、Espressif32 9.0.0、Arduino-ESP32 4.0.0、GFX 1.6.4 和 SensorLib 0.3.3。[驱动选择脚本](scripts/select_drivers.py) 只编译当前屏幕需要的 GFX 源文件，避开旧版并口驱动的 GPIO 类型错误。换用其他显示驱动时需同步更新该列表。
- [微雪官方仓库](https://github.com/waveshareteam/ESP32-S3-Touch-AMOLED-1.75C) 的基线为 `c2f5ee1`。[7 个 Arduino 示例](examples/arduino/examples/)和 [5 个 ESP-IDF 示例](examples/esp-idf/)为独立工程。原厂示例的框架版本和用法见 [README_ZH.md](README_ZH.md)。

## 分区和备份

本次实测设备的原镜像在 8–10 MiB 区间为空。为避开已用数据，[分区表](partitions.csv) 把测试用 NVS 放在 `0x800000`，应用放在 `0x810000`，应用上限为 2,031,616 字节。修改应用起始地址时也要修改 `board_upload.offset_address`。

烧录还会写入 `0x0` 的引导程序、`0x8000` 的分区表和 `0xE000` 的启动选择数据。当前只有一个应用分区。其他固件的布局可能不同，不能假设这些位置仍为空。请使用 PlatformIO Upload，单独的 `firmware.bin` 不能从地址零烧录。

本机首次烧录前的完整 32 MiB 镜像及同名 `.sha256` 文件保存在 `backups/`，已用 esptool 与板上原始内容比对。备份可能含设备设置，请单独保管。Git 会忽略此目录、`.pio/` 和 `.tools/`。

### 恢复本机的备份

**仅在需要回退时执行。恢复会覆盖整片 Flash，包括测试程序和备份之后的设置。**
请连接原来那块板，核实端口并退出串口监视器。以下命令使用 esptool 5.4.0，先检查文件再写回，完成后自动复位。

```powershell
$backup = '.\backups\before-test-20261221-181724.bin'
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

本机在 `.tools\cmd\git.exe` 放置了便携版 Git。可在当前 PowerShell 会话加入 PATH 后使用。

```powershell
$env:Path = "$PWD\.tools\cmd;$env:Path"
git status
git log -3 --oneline
git diff upstream/main..main --stat
```

本地开发分支为 `main`，`upstream` 指向微雪官方仓库。未配置个人远程仓库。
