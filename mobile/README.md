# RoundLink 圆屏助手

[圆屏桌面](../README_ZH.md) · [安装 Android APK](android/RoundLink.apk) · [使用步骤与实机截图](../docs/DESKTOP_ZH.md#手机-gps-码表) · [安卓源码](android/Dial.java) · [本地投放页](index.html)

圆屏打开码表并点屏幕顶部，或进入相册点“手机投放”，显示设备二维码。手机首次配对用扫码或手动输入，下一次只需点“一键连接”。系统要求确认时仍要手动允许。仅在应用前台获取定位。测试版 APK 支持 Android 10 起，包名为 `com.roundlink.dial`。APK 使用本机开发密钥，正式发布请另行管理签名和版本号。

[1.0.3 版](android/RoundLink-1.0.3.apk) 新增[圆屏取景和裁边](../docs/DESKTOP_ZH.md#相册与桌面壁纸)，可直接覆盖安装 1.0.2。选择照片或视频后先在手机上预览。单指拖动、双指或滑杆缩放，也能按边或按角裁剪。视频支持播放或拖动进度条检查构图。只有点“确认投放”才发送文件。裁剪使用原有媒体格式，无需升级圆屏固件。

自 [1.0.2](android/RoundLink-1.0.2.apk) 起，助手使用 `/device` 核对圆屏名称，配套固件增加了独立授时。连接后无需等 GPS 即可显示手机本地时间。旧固件仍可接收速度和分钟数，独立授时需同时更新固件。[1.0.1](android/RoundLink-1.0.1.apk) 和 1.0.2 作为历史版本保留，日常安装推荐 1.0.3。

“重新扫码”会取消上一次请求、停止定位并重新打开相机。识别后先检查当前可用的 Wi-Fi。在 Android 11 及以上已连接其他 Wi-Fi 时，助手会请求系统[保存并连接圆屏热点](https://developer.android.com/develop/connectivity/wifi/wifi-save-network-passpoint-config)。请核对热点名再确认，提示无互联网时选择保持连接。系统保存成功后助手会等待网络就绪并核对设备。若 12 秒内没有验证成功，助手会再请求[本地 Wi-Fi 连接](https://developer.android.com/develop/connectivity/wifi/wifi-bootstrap)。Android 10 直接请求本地连接。

如果自动连接失败，可从助手点“打开系统 Wi-Fi”，选择圆屏热点后返回，助手会自动验证。系统已连接热点时也可点“使用已连接的圆屏 Wi-Fi”，无需相机或输入密码。该入口不保存密码。

## 宠物拍照餐

同时编入相册和宠物时，在“我的宠物 → 喂食 → 拍照餐”或“相册 → 手机投放”扫码连接热点，圆屏保持二维码页，在手机浏览器打开 [圆屏助手](http://192.168.4.1/)。用“拍照餐”拍照，或在上方选择静态图，再点“使用上方相册照片”。网页居中裁方、缩到 24 × 24，按需勾选“去除相近底色”。预览满意后点“发送拍照餐”。从喂食页扫码的，发送成功后点圆屏返回会直接选中拍照餐。库存不足时进入“商店 → 日常”购买，60 铜 3 份，每份加 32 饱食、6 好感经验。详见[手机测试](../docs/ai/PIXPET_V6.md#手机拍照喂食)。此功能由浏览器提供，APK 1.0.3 不变。

`POST /meal` 使用固定 Content-Length 576，按行存放 RGB332 字节，0 透明。全透明或长度不符拒收。传输成功返回 `saved`，设备只在 RAM 保留最近一张，重启清除。该接口不写相册，不发送完整照片。相册原有的“发送到圆屏”仍保存普通照片。

## 本地接口

热点使用 `DIAL-xxxx`，每块板生成独立九位密码。为给重连预留空间，热点最多允许三个无线连接。请仅用一台手机发送定位，避免混入另一台手机的行程。请求发往 `http://192.168.4.1`。手机端将网络请求绑定到圆屏 Wi-Fi。没有云端代传或账户。局域网 HTTP 无独立账户鉴权，不要公开配对码。调试版 USB 截屏也可能读取配对码。

| 请求 | 内容 |
| --- | --- |
| `GET /info` | 检查服务版本，响应 `DIAL/1` |
| `GET /device` | 返回本机热点名，扫码连接时与二维码中的设备名核对 |
| `GET /clock?s=<seconds>` | 手机本地午夜后的整数秒数，范围 0–86399。返回 `ok` 或 `ignored`。圆屏独立走时，不改变 GPS 状态和行程 |
| `GET /date?d=YYYYMMDDhhmmss` | 设置本次开机使用的本地日期和时间，范围 2024–2099。打开相册投放网页时自动发送。有效返回 `ok`，无效返回 `ignored`。用于节日蛋池，独立于码表时钟。现有 1.0.3 APK 的 `/clock` 只传当天秒数 |
| `GET /fix?v=<mps>&t=<seconds>&a=<metres>&m=<minutes>` | 速度、单调递增采样时间、水平精度和本地午夜后分钟数。前三个必填，最后的 m 可省略。响应 `ok` 或 `ignored` |
| `GET /ride.csv` | 下载最近 7200 个有效样本。字段为累计有效秒数、km/h、精度米数 |
| `GET /` | 打开照片与视频投放页面 |
| `POST /media` | 二进制帧序列，指定 Content-Length，类型 application/octet-stream。成功返回 `saved`。单次上限 3 MiB |

每帧为 4 字节小端无符号长度和对应的基线 JPEG 字节流。单帧为 466 × 466 照片。2–96 帧为 240 × 240、8 帧/秒无声视频。每帧 JPEG 不超过 512 KiB。原始手机文件不保存在设备中。首次存储需要扫描空分区并初始化，可能稍有等待。当前服务逐一处理请求，传输视频期间会暂停速度发送。投放完可在圆屏相册点照片全屏预览、设为壁纸或删除。

[取景计算](android/RoundCrop.java)按原图比例记录四边，使用圆屏直径表示偏移量。默认 100% 表示居中铺满，最高放大到 600%。“完整显示”将选区对角线缩放到圆屏直径。预览和导出共用[圆形绘制逻辑](android/RoundPreview.java)，圆外填黑。视频的每帧使用相同取景参数，选帧预览不会改变前 12 秒的导出范围。

## 连接排查

助手显示“时间已同步”即可确认通信正常。圆屏显示“等待 GPS”时，检查系统定位与助手的精确定位权限。保持助手在前台，在室外开阔处持续步行。原地晃动无法可靠测试 GPS 速度。定位精度需在 35 米以内，速度低于 1.8 km/h 按静止处理。超过 3.5 秒未收到有效速度时，圆屏速度归零，时间继续走。

圆屏打开码表或相册时，USB 命令 `?` 会输出 `NET` 行。正常情况下 `ip=192.168.4.1 dhcp=1`。字段含义如下。

| 字段 | 含义 |
| --- | --- |
| `sta` / `addressed` | 已关联的设备数 / 能查到 IPv4 地址的设备数 |
| `joins` / `grants` / `leaves` | 本次开启热点后，关联、分配地址、断开事件累计次数 |
| `reason` / `repairs` | 上次断开原因码 / DHCP 自动恢复次数 |
| `checks` / `linked` | 有设备连接期间收到的外部设备查询次数 / 最近 18 秒是否收到过查询。USB 回环请求不计入 |

当全部已关联设备持续 8 秒没有地址且服务空闲，圆屏会重新配置一次 DHCP。手机可使用自动获取 IP，无需填写静态地址。诊断期间保持圆屏在码表、相册或宠物拍照餐二维码页，回桌面会关闭热点。

## 可定制的构建

[GitHub Actions](https://github.com/lucasqiu-qxz/ESP32-S3-Touch-AMOLED-1.75C/actions/workflows/build.yml) 的 RoundLink 任务会用临时密钥编译并验证 APK，运行[通信协议](android/tests/DialProtocolTest.java)、[二维码](android/tests/PairCodeTest.java)和[取景裁剪](android/tests/RoundCropTest.java)测试。自动测试使用生成的示例码，无需设备配对截图。任务结束后不发布临时 APK，仓库中的安装包由本地签名构建维护。

在 Windows 工程根目录设置 `JAVA_HOME` 指向包含 javac 和 keytool 的 JDK 17。下列脚本使用 Android SDK 35 的 aapt2、D8、zipalign、apksigner 和 [ZXing core 3.5.3](https://github.com/zxing/zxing) 扫码库，首次构建从 Google 和 Maven Central 下载并核对文件。使用 SDK 前请确认相应使用条款。无需 Gradle。

```powershell
& "$HOME\.platformio\penv\Scripts\python.exe" mobile\android\build.py
```

- 在 [AndroidManifest.xml](android/AndroidManifest.xml) 改应用名和包名，在 [dial.xml](android/res/drawable/dial.xml) 改图标。修改包名时同步调整 Java 包路径或 Activity 的完整类名。
- [构建脚本](android/build.py) 生成 `mobile/android/RoundLink.apk` 并验证签名。开发密钥与口令在 Git 忽略的 `.tools/android/`。不要发布该目录。若要覆盖安装同一测试包，请妥善保留密钥。
- 扫码解码器的 [Apache 2.0 许可证](android/LICENSE-ZXing.txt) 随 APK 打包。当前扫码使用系统 Camera 兼容接口，手动输入可作为备用方式。
- [网页](index.html)由固件构建脚本嵌入，修改后需重编译并更新圆屏。安卓端可单独更新。
