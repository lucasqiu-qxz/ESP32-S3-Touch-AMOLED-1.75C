# 1.75C AMOLED Desktop & RoundLink

[![Build](https://github.com/lucasqiu-qxz/ESP32-S3-Touch-AMOLED-1.75C/actions/workflows/build.yml/badge.svg?branch=main)](https://github.com/lucasqiu-qxz/ESP32-S3-Touch-AMOLED-1.75C/actions/workflows/build.yml)
[简体中文](README_ZH.md) · [编译与备份](PLATFORMIO_ZH.md) · [桌面操作](docs/DESKTOP_ZH.md) · [RoundLink 1.0.3 APK](mobile/android/RoundLink-1.0.3.apk) · [Issues](https://github.com/lucasqiu-qxz/ESP32-S3-Touch-AMOLED-1.75C/issues)

A touch launcher with 14 apps for the **ESP32-S3-Touch-AMOLED-1.75C**. Swipe between pages, hold an icon to move or hide it, and tap the bottom bar to go home. The RoundLink Android companion sends time, GPS speed, photos and short videos over the board’s own Wi-Fi hotspot.

<p>
  <img src="docs/images/desktop-page1.png" width="190" alt="Launcher">
  <img src="docs/images/desktop-gps.png" width="190" alt="Speedometer with test data">
  <img src="docs/images/desktop-album.png" width="190" alt="Gallery">
  <img src="docs/images/desktop-farm.png" width="190" alt="Farm">
</p>

## Build the firmware

The target board has a 466 × 466 CO5300 panel, CST9217 touch controller, 32 MB flash and 8 MB OPI PSRAM. Check the [schematic](hardware/schematic/) and [pin definitions](examples/arduino/libraries/board_config/pin_config.h) before flashing.

Clone with a recent Git that supports SHA-256 repositories. Open the folder containing [platformio.ini](platformio.ini) in VS Code with PlatformIO, or use Python 3.11 and the CLI.

```sh
git clone https://github.com/lucasqiu-qxz/ESP32-S3-Touch-AMOLED-1.75C.git
cd ESP32-S3-Touch-AMOLED-1.75C
python -m pip install platformio==6.2.0
pio run
```

| Environment | Purpose | Entry point |
| --- | --- | --- |
| `amoled_desktop` (default) | Launcher, 14 apps and phone connectivity | [main.cpp](src/desktop/main.cpp) |
| `amoled_175c` | RGB display and touch coordinate test | [main.cpp](src/main.cpp) |
| `amoled_pomodoro` | Standalone timer and QMI8658 test | [pomodoro.cpp](src/pomodoro.cpp) |

**Back up your board first.** Uploading replaces the bootloader, partition table and application. Follow the [backup and recovery guide](PLATFORMIO_ZH.md#分区和备份), check the port with `pio device list`, then run `pio run -e amoled_desktop -t upload --upload-port COM9` with your actual port. Monitor at 115200 baud. The application image `firmware.bin` belongs at `0x810000`. Writing it at address zero will overwrite the bootloader.

[GitHub Actions](https://github.com/lucasqiu-qxz/ESP32-S3-Touch-AMOLED-1.75C/actions/workflows/build.yml) builds all three environments and provides the separate flash images in the `amoled-firmware` artifact. The Windows job builds a temporary test APK and runs the companion tests. Install the [signed APK in this repository](mobile/android/RoundLink-1.0.3.apk) for everyday use.

## Explore the desktop

| Page | Apps |
| --- | --- |
| 1 | Pomodoro timer, motion viewer, touch test, sketchpad |
| 2 | Calculator, BOOT button counter, stopwatch, settings |
| 3 | Audio, GIF/TIFF player, GPS speedometer, gallery |
| 4 | Farm and step-counting virtual pet |

For Android 10 or newer, tap the top of the speedometer or open phone transfer in the gallery. Scan the code with RoundLink and accept the `DIAL-xxxx` Wi-Fi connection. Keep RoundLink in the foreground for live speed. The gallery supports circular cropping, photo wallpapers and silent clips up to 12 seconds. For media transfer alone, join the hotspot and open the [local web page](http://192.168.4.1/).

## Project resources

- [Desktop guide](docs/DESKTOP_ZH.md) · [App registry](src/desktop/catalog.hpp) · [On-board tests](scripts/test_desktop.py)
- [RoundLink source and local HTTP API](mobile/README.md) · [Build workflow](.github/workflows/build.yml)
- [Standalone board examples](examples/README.md) · [Factory images](firmware/README.md) · [Firmware analysis](reverse/20261031/README.md)

[This repository](https://github.com/lucasqiu-qxz/ESP32-S3-Touch-AMOLED-1.75C) is the single project remote. The Waveshare examples, drivers, schematics and factory images remain available locally. The desktop build uses the bundled drivers and extracts eight icons from the included factory image.

See the [Apache 2.0 license](LICENSE). Third-party libraries, fonts, factory resources and reference images retain their respective notices and terms.
