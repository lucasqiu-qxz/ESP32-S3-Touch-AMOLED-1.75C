# 1.75C 桌面交接索引

从本目录开始，按任务只打开下表相应文件。项目根目录是 `ESP32-S3-Touch-AMOLED-1.75C`，主环境为 `amoled_desktop`。默认桌面一页，左上相册、右上我的宠物、左下码表、右下设置。

[裁剪与内存](BUILD.md) · [宠物规则和存档](PIXPET.md) · [可编辑图鉴表](pets.csv) · [实机记录](VERIFY.md) · [四应用内存报告快照](memory.html) · [完整操作手册](../DESKTOP_ZH.md)

**2026-12-23 宠物 v4 交接**　七项改动已在 COM9 四应用固件上验证。纯辅助技能的战报已改为显示状态名，毒伤与直接伤害分开显示。修正版已烧录并读回校验，宠物隔离档和桌面串口测试通过。硬复位后核对正式档和自定义布局，已校时并回到桌面。两应用精简版仅编译。[实机界面](pet-v4-preview.png) · [战斗回合截图](pet-v4-battle.png) · [固件哈希、验证范围及复测步骤](VERIFY.md)

| 入口 | 本次变化 |
| --- | --- |
| 首页名字 | 每只伙伴可独立改名。点名字输入，清空并保存可恢复品种名 |
| 首页伙伴 → 雷达图 | 底部“切换宠物”列出全部已拥有个体。左右滑动切换雷达图、技能、种族值、培养 |
| 个体信息与小窝 | 使用蓝色 ♂ 和粉色 ♀，包括选亲、满额替换和确认 |
| 我的背包 → 图鉴 → 技能 | 按普通、稀有、史诗筛选。共 20 项技能，效果和数值见 [skills.csv](skills.csv) |
| 我的背包 → 抽奖 | 同字号的“蛋铺”和“技能”页签。直接进技能背包或抽中后进背包，返回均保留技能页和品质 |
| 我的背包 → 专注 | 独立计时入口。步数和专注奖励仍在“兑换”领取 |

**当前版本**　默认从屏幕最底部上滑退出。设置中的“退出方式”可以改为点击白条，两个模式互斥。设备实际图标顺序以用户拖动后的布局为准。串口测试用 `Desktop.back()` 和 `order`，避免写死图标位置。

| 任务 | 优先阅读 | 关键约定 |
| --- | --- | --- |
| 增删、排序 | [platformio.ini](../../platformio.ini)、[注册表](../../scripts/desktop_profile.py) | 修改 `custom_apps`，设置常驻。运行时隐藏仍会保留代码和后台任务 |
| 资源与容量 | [打包脚本](../../scripts/desktop_assets.py)、[内存统计](../../scripts/desktop_report.py) | 生成的选择头、图标、字形和报告都在构建目录。以新构建的报告为准 |
| 点击偏移、分页 | [grid.hpp](../../src/desktop/grid.hpp)、[layout.hpp](../../src/desktop/layout.hpp) | 可见槽位与应用索引通过 `layout.at(slot)` 转换。绘制、点击和拖放共用 Grid |
| 触摸、刷新 | [main.cpp](../../src/desktop/main.cpp)、[设置](../../src/desktop/apps/settings.hpp)、[home.hpp](../../src/desktop/home.hpp)、[scanout.hpp](../../src/desktop/scanout.hpp) | 466 × 466。起点 y ≥ 412 由桌面处理。退出方式保存在 `desktop/tapExit` |
| 宠物 | [配置](../../lib/pixpet/rules.hpp)、[状态](../../lib/pixpet/game.hpp)、[拼豆图案](../../lib/pixpet/art.hpp)、[界面](../../lib/pixpet/ui.hpp)、[存档](../../src/desktop/apps/pet.hpp) | v4 每品种最多 6 只，存档 `pixpet/save4`。可迁移 v1–v3，旧键保留。先看 [PIXPET.md](PIXPET.md) |
| 节日蛋池 | [日期](../../src/desktop/calendar.hpp)、[手机页面](../../mobile/index.html)、[图鉴生成](../../scripts/pixpet_table.py) | 每次启动需校准，12 月 25 日孵化可出限定。原生助手仅传当天秒数 |
| 相册与码表 | [相册](../../src/desktop/apps/album.hpp)、[图库](../../src/desktop/gallery.hpp)、[码表](../../src/desktop/apps/speed.hpp)、[行程](../../src/desktop/trip.hpp) | 两者可独立选择，共享 [手机服务](../../src/desktop/phone.hpp)。协议见 [RoundLink](../../mobile/README.md) |
| 回归 | [主机断言](../../tests/desktop.cpp)、[界面导航](../../tests/pixpet_ui.cpp)、[桌面串口](../../scripts/test_desktop.py)、[宠物串口](../../scripts/test_pixpet.py) | 先看 [验证记录](VERIFY.md)，按改动范围选测。串口命令在 [usb.inc](../../src/desktop/usb.inc) |

**排查顺序**　先确认 `AMOLED_APPS` 是否覆盖了配置，再看构建日志的 `Desktop apps`、`memory.json` 的 `ids` 和板上串口 `?` 返回的 `compiled`、`order`。前者表示编译数，后者表示当前可见顺序。

无需通读 `examples/`、`firmware/`、`reverse/`、`.tools/` 或 `.pio/`。保留打包脚本读取的原厂镜像与校验记录。备份、配对信息和个人媒体留在本机。刷写前参阅[分区与备份](../../PLATFORMIO_ZH.md#分区和备份)，应用起始地址为 `0x810000`。
