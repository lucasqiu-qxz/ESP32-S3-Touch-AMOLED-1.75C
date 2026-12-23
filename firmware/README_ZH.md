# 1.75C 出厂镜像

[English](README.md) · [圆屏桌面](../README_ZH.md) · [备份与恢复](../PLATFORMIO_ZH.md#分区和备份)

这里的 `FactoryOnly` 文件是保留的出厂合并镜像。要安装本项目的圆屏桌面和手机互联功能，请使用根目录的 [PlatformIO 工程](../platformio.ini) 并选择 `amoled_desktop`。自动编译产物在 [GitHub Actions](https://github.com/lucasqiu-qxz/ESP32-S3-Touch-AMOLED-1.75C/actions/workflows/build.yml) 的 `amoled-firmware` 中。

| 出厂镜像 | 用途 |
| --- | --- |
| [20261031](ESP32-S3-Touch-AMOLED-1.75C_FactoryOnly_20261031.bin) | 桌面[提取图标](../scripts/desktop_assets.py)和[固件分析](../reverse/20261031/README.md)的输入，请保留文件名和内容 |
| [20260114](ESP32-S3-Touch-AMOLED-1.75C_FactoryOnly_20260114.bin) | 较早的出厂演示版本 |

## 恢复出厂演示

**以下操作会覆盖桌面和分区表。** 先将整片 Flash 备份到仓库根目录的 `backups/`，并确认板型、镜像和串口。找回自己的设置和相册请使用[原板完整备份](../PLATFORMIO_ZH.md#恢复本机的备份)。

仅在确定恢复出厂演示时，从 `firmware/` 目录执行以下命令。将 `COM9` 换成实际端口。无需先擦除整片 Flash。

```sh
python -m pip install esptool==5.4.0
python -m esptool --chip esp32s3 --port COM9 write-flash 0x0 ESP32-S3-Touch-AMOLED-1.75C_FactoryOnly_20261031.bin
```

这里的 `0x0` 适用于出厂合并镜像。桌面的 `firmware.bin` 仅包含应用，起始地址为 `0x810000`。
