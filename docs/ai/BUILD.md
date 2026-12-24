# 编译裁剪与内存检查

[交接索引](README.md) · [打开四应用报告快照](memory.html) · [实机验证](VERIFY.md)

## 选择应用

1. 用浏览器在本机打开 `docs/ai/memory.html`，或编译后打开 `.pio/build/amoled_desktop/memory.html`。页面可离线使用。上半部显示生成报告时的固件，下半部可勾选应用、预览圆屏布局和估算 PSRAM。取消再勾选可把应用移到末尾。
2. 点“复制配置”，替换 [platformio.ini](../../platformio.ini) 的 `[env:amoled_desktop]` 中唯一一行 `custom_apps`。也可以直接编辑该行。默认值如下。

   ```ini
   custom_apps = album, pet, speed, settings
   ```

3. 在项目根目录执行 `pio run -e amoled_desktop`。核对日志的 `Desktop apps` 及生成的 `memory.html`。镜像与报告都在 `.pio/build/amoled_desktop/`。需要刷写时参考[烧录与备份](../../PLATFORMIO_ZH.md#分区和备份)。日常显示或隐藏可直接用“设置 → 应用管理”，不会释放固件空间。

可以用逗号或空格分隔 ID。顺序决定该组合首次启动的布局。保留 `settings` 才能恢复隐藏的应用。重复、未知 ID、空清单或超过 24 项都会中止构建。单独填 `all` 选择 14 项参考组合，计数器示例需显式选择。

选择 `pet` 时，构建脚本从 [pets.csv](pets.csv)、[节日伙伴](festival_pets.csv)、[经营、心情和喂食数值](BALANCE.md)、[节日清单](festivals.csv) 和 [农历日期](lunar.csv) 等生成 `pixpet_table.hpp`，并将名称加入字体子集。大存档需要 LittleFS，精简版也会链接该库。修改图鉴先看[属性规则](PIXPET.md)和 [v7 存档兼容说明](PIXPET_V7.md#存档与维护)。宠物可和设置单独编译，无需相册、码表、运动或独立番茄钟。未编入相册时可在设置里手动校准日期。

本机已有便携工具链时，可在项目根目录设置 `$env:PLATFORMIO_CORE_DIR="$PWD\.tools\core"`，再用 `& "$HOME\.platformio\penv\Scripts\python.exe" -m platformio run -e amoled_desktop` 构建。发布前按[复测命令](VERIFY.md#按需复测)生成主机表并运行三项 C++17 测试。更新内存快照时从四应用构建目录复制 `memory.html`，核对 `memory.json` 中的 SHA-256 与实际 BIN 一致。

| ID | 应用 | ID | 应用 | ID | 应用 |
| --- | --- | --- | --- | --- | --- |
| `album` | 相册 | `pet` | 我的宠物 | `speed` | 码表 |
| `settings` | 设置 | `focus` | 番茄钟 | `motion` | 运动 |
| `touch` | 触摸 | `sketch` | 画板 | `calc` | 计算器 |
| `buttons` | 按键 | `watch` | 秒表 | `audio` | 声音 |
| `clips` | 动画 | `farm` | 我的农场 | `counter` | 计数器示例 |

临时测试其他组合时，可以在 PowerShell 中覆盖清单并隔离构建目录。下面的命令只编译，结束后恢复原环境变量。

```powershell
$oldApps = $env:AMOLED_APPS
$oldBuild = $env:PLATFORMIO_BUILD_DIR
try {
    $env:AMOLED_APPS = 'pet, settings'
    $env:PLATFORMIO_BUILD_DIR = '.pio/try-pet'
    pio run -e amoled_desktop
    if ($LASTEXITCODE) { throw '构建失败' }
} finally {
    $env:AMOLED_APPS = $oldApps
    $env:PLATFORMIO_BUILD_DIR = $oldBuild
}
```

没有把 `pio` 加到 PATH 时，用 `& "$HOME\.platformio\penv\Scripts\pio.exe"` 代替它。临时构建的报告在 `.pio/try-pet/amoled_desktop/`。环境变量 `AMOLED_APPS` 优先于 ini。每个有序清单使用独立的 NVS 布局键，切回用过的组合会恢复其排序和隐藏状态。亮度、宠物存档和相册数据独立保存。

## 审核内存

| 项目 | 数据来源 | 超限处理 |
| --- | --- | --- |
| BIN | 完整镜像字节数，包含镜像头和填充。与 [app0 分区](../../partitions.csv) 的 2,031,616 B 比较 | 停止构建或上传。不要把 32 MiB 整片容量当应用上限 |
| 静态 RAM | ELF 的 `.dram0.data`、`.dram0.bss`、`.noinit`，上限由板卡配置给出 | 超限失败。运行堆、任务栈和 DMA 另占空间 |
| PSRAM | 画布 + 最多三页缓存 + 解压图标 + 字形 + 各应用常驻缓冲之和 + 最大前台缓冲 | 声明的预算超过 8 MiB 时在编译前拦截。预览沿用原固件字形大小，重新生成时按实际字形数计 |
| 实机 | “设置 → 内存使用”显示当前应用分区、内部堆和 PSRAM 的占用与低水位。串口 `?` 的 `heap_max`、`psram_max` 为最大连续可分配空间 | 观察最少剩余与最大连续块。系统开销、碎片和未声明的申请无法靠静态预算保证 |

每张 RGB565 全屏画布占 434,312 B。相册按一张常驻壁纸、最大 3 MiB 文件及两张前台画布估算。上传前释放旧文件。码表保留 7,200 条行程样本。动画和相册的前台峰值取较大者。网页达到 90% 时显示橙色，超过容量显示红色。可用同目录的 `memory.json` 核对字节数、清单和 SHA-256。

## 新增一个应用

1. 复制 [counter.hpp](../../src/desktop/apps/counter.hpp) 到 `src/desktop/apps/`。改类名，继承 [App](../../src/desktop/app.hpp)，实现 `draw()`。触摸后调用 `invalidate()`。耗时操作分段放入 `tick(now, active)`。后台仍会调用 tick。
2. 在 [desktop_profile.py](../../scripts/desktop_profile.py) 的 `APPS` 加一项。例如文件 `notes.hpp`、类 `NotesApp` 对应 `"notes": App("便签", "notes", "NotesApp", color="cyan", glyph="签"),`。ID 用小写英文字母开头，总长不超过 15，后续可用数字和下划线。标题 1 至 4 字。
3. 按字节声明大块动态内存。离开后还保留的缓冲填 `resident`，只在前台申请且离开即释放的填 `foreground`。例如 `resident=8192, foreground=FRAME`。保留申请失败处理。独立库的中文文本需加入 `font_source()`，专属驱动和资源按需在 [desktop_assets.py](../../scripts/desktop_assets.py) 中启用。
4. 将新 ID 加入清单。构建脚本会生成 `desktop_selection.hpp`、`desktop_features.hpp` 和所选资源。保留生成的 `desk::app_<id>` 命名，构建后将据此检查 ELF 内实际链接的实例。新增应用后至少核对启用和禁用两种清单、末页点击和内存报告。
