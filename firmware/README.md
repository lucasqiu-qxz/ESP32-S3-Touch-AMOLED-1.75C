# 1.75C factory images

[简体中文](README_ZH.md) · [AMOLED desktop](../README.md) · [Backup and recovery](../PLATFORMIO_ZH.md#分区和备份)

These `FactoryOnly` binaries contain the original board demos. For the desktop and RoundLink, build `amoled_desktop` from the [project root](../platformio.ini) or find the `amoled-firmware` artifact in [GitHub Actions](https://github.com/lucasqiu-qxz/ESP32-S3-Touch-AMOLED-1.75C/actions/workflows/build.yml).

| Image | Purpose |
| --- | --- |
| [20261031](ESP32-S3-Touch-AMOLED-1.75C_FactoryOnly_20261031.bin) | Required by the [icon extraction script](../scripts/desktop_assets.py) and [firmware analysis](../reverse/20261031/README.md). Keep this file unchanged. |
| [20260114](ESP32-S3-Touch-AMOLED-1.75C_FactoryOnly_20260114.bin) | Earlier factory demo |

## Restore the factory demo

**Restoring replaces the desktop and partition table.** Back up the entire flash first and check the board model, image and serial port. To recover your own settings and gallery, use a [full backup of the original device](../PLATFORMIO_ZH.md#恢复本机的备份).

Only for a factory restore, run the following in `firmware/` with your actual port in place of `COM9`. A full chip erase is unnecessary.

```sh
python -m pip install esptool==5.4.0
python -m esptool --chip esp32s3 --port COM9 write-flash 0x0 ESP32-S3-Touch-AMOLED-1.75C_FactoryOnly_20261031.bin
```

The merged factory image starts at `0x0`. The desktop application file `firmware.bin` starts at `0x810000`.
