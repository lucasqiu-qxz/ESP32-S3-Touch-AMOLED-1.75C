# 1.75C 圆屏桌面与 RoundLink

[![构建](https://github.com/lucasqiu-qxz/ESP32-S3-Touch-AMOLED-1.75C/actions/workflows/build.yml/badge.svg?branch=main)](https://github.com/lucasqiu-qxz/ESP32-S3-Touch-AMOLED-1.75C/actions/workflows/build.yml)
[English](README.md) · [烧录与备份](PLATFORMIO_ZH.md) · [桌面操作](docs/DESKTOP_ZH.md) · [下载安卓助手 1.0.3](mobile/android/RoundLink-1.0.3.apk) · [反馈问题](https://github.com/lucasqiu-qxz/ESP32-S3-Touch-AMOLED-1.75C/issues)

在 ESP32-S3-Touch-AMOLED-1.75C 上运行的触控桌面。默认只编译**相册、我的宠物、码表、设置**。长按图标可以排序或隐藏，默认从底端上滑回桌面，可在设置中改为点击退出。手机通过圆屏自己的 Wi-Fi 热点传送时间、GPS 速度和照片，连接时无需云端账号。

[开发交接索引](docs/ai/README.md) · [自定义编译裁剪](docs/ai/BUILD.md) · [内存报告快照](docs/ai/memory.html) · [实机验收](docs/ai/VERIFY.md)

[我的宠物 v2](docs/ai/PIXPET.md) 支持电子木鱼、三档蛋池、节日限定、个体培养和闪光培育。[编辑图鉴表](docs/ai/pets.csv)后重新编译即可调整新品种属性。

<p>
  <img src="docs/images/compact/home.png" width="190" alt="四应用桌面">
  <img src="docs/images/compact/room.png" width="190" alt="我的宠物预览">
  <img src="docs/images/desktop-gps.png" width="190" alt="码表回环测试">
  <img src="docs/images/desktop-album.png" width="190" alt="相册投放">
</p>

## 先运行桌面

目标板有 466 × 466 的 CO5300 圆屏、CST9217 触控、32 MB Flash 和 8 MB OPI PSRAM。[原理图](hardware/schematic/)和[引脚定义](examples/arduino/libraries/board_config/pin_config.h)可以用来核对硬件。

用支持 SHA-256 仓库的新版 Git 克隆项目。已安装 VS Code 和 PlatformIO 的用户可直接打开包含 [platformio.ini](platformio.ini) 的根目录并选择 **Build**。命令行构建使用 Python 3.11。

```sh
git clone https://github.com/lucasqiu-qxz/ESP32-S3-Touch-AMOLED-1.75C.git
cd ESP32-S3-Touch-AMOLED-1.75C
python -m pip install platformio==6.2.0
pio run
```

**首次烧录前请[备份 Flash](PLATFORMIO_ZH.md#分区和备份)。** 上传会写入引导程序、分区表和应用。核对串口后在 PlatformIO 选择 **Upload**，再用 115200 波特率打开 **Monitor**。单独的 `firmware.bin` 位于 `0x810000`，不能从地址零烧录。

| 构建环境 | 用途 | 入口 |
| --- | --- | --- |
| `amoled_desktop`（默认） | 单页四应用、手机互联、可选编译清单 | [main.cpp](src/desktop/main.cpp) |
| `amoled_175c` | 红绿蓝三色块与触摸坐标测试 | [main.cpp](src/main.cpp) |
| `amoled_pomodoro` | 独立番茄钟与 QMI8658 测试 | [pomodoro.cpp](src/pomodoro.cpp) |

用 `pio run -e 环境名` 单独编译。[GitHub Actions](https://github.com/lucasqiu-qxz/ESP32-S3-Touch-AMOLED-1.75C/actions/workflows/build.yml) 自动编译这三个环境，成功后可下载 [`amoled-firmware` 分区文件包](PLATFORMIO_ZH.md#自动编译和产物)。安卓任务使用临时签名构建并测试，手机安装请使用本页链接的 APK。

## 自定义桌面

在 [platformio.ini](platformio.ini) 的桌面环境中修改 `custom_apps = album, pet, speed, settings`。编译后用浏览器打开 `.pio/build/amoled_desktop/memory.html`，可以查看容量、勾选应用、预览布局并复制配置。改为 `custom_apps = all` 后重新编译，即可启用下表的 14 项参考组合。

| 初始页 | 应用 | 可以做什么 |
| --- | --- | --- |
| 1 | 番茄钟、运动、触摸、画板 | 后台专注计时，观察倾斜和触点，在屏幕上绘画 |
| 2 | 计算器、按键、秒表、设置 | 四则运算，测试 BOOT 按键，记圈，调整亮度和管理应用 |
| 3 | 声音、动画、码表、相册 | 试听旋律，播放 GIF 和 TIF，查看手机速度和行程，投放媒体 |
| 4 | [我的农场](docs/DESKTOP_ZH.md#我的农场)、[我的宠物](docs/DESKTOP_ZH.md#我的宠物) | 播种收获、即时孵化、步数和专注换币、系统对战与成就 |

## 连接手机

1. 在 Android 10 或更高版本安装 [RoundLink 1.0.3](mobile/android/RoundLink-1.0.3.apk)。打开圆屏的“码表”并点顶部，或进入“相册 → 手机投放”。
2. 用助手扫码并确认加入 `DIAL-xxxx` 热点。需要时可手动填写设备名和密码。请勿公开配对二维码。
3. [码表](docs/DESKTOP_ZH.md#手机-gps-码表)接收手机时间和 GPS 速度，助手需保持在前台。[相册](docs/DESKTOP_ZH.md#相册与桌面壁纸)支持圆形取景、裁边、最长 12 秒无声短片和照片壁纸。仅投放媒体时，也可连接热点后打开 [本地网页](http://192.168.4.1/)。

## 开发与资料

- [新增应用](docs/DESKTOP_ZH.md#添加一个应用) · [应用注册表](scripts/desktop_profile.py) · [板上回归测试](docs/DESKTOP_ZH.md#板上回归)
- [安卓构建与 HTTP 接口](mobile/README.md) · [本地 Git 同步](PLATFORMIO_ZH.md#本地版本管理) · [自动构建配置](.github/workflows/build.yml)
- [独立硬件示例](examples/README.md) · [出厂镜像与恢复](firmware/README_ZH.md) · [原厂镜像分析](reverse/20261031/README.md)

代码、文档和问题反馈统一在 [lucasqiu-qxz/ESP32-S3-Touch-AMOLED-1.75C](https://github.com/lucasqiu-qxz/ESP32-S3-Touch-AMOLED-1.75C) 维护。保留的微雪示例、驱动、原理图和镜像均随本仓库提供。构建桌面会读取其中的驱动和图标。

项目许可证见 [Apache 2.0](LICENSE)。第三方库、字体、原厂资源和参考图保留各自的版权及许可说明。
