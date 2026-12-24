# 1.75C 桌面交接索引

从本目录开始，按任务只打开下表相应文件。项目根目录是 `ESP32-S3-Touch-AMOLED-1.75C`，主环境为 `amoled_desktop`。默认桌面一页，左上相册、右上我的宠物、左下码表、右下设置。

[裁剪与内存](BUILD.md) · [宠物规则和存档](PIXPET_V7.md) · [可编辑图鉴表](pets.csv) · [实机记录](VERIFY.md) · [四应用内存报告快照](memory.html) · [完整操作手册](../DESKTOP_ZH.md)

**2026-12-24 宠物 v7**　[操作和存档](PIXPET_V7.md) · [实机预览](pet-v7-preview.png) · [编译读取的数值表](BALANCE.md) · [回归结果与复测命令](VERIFY.md)

新增心情倍率、白米饭、饱食衰减、木鱼加薪、四种个体排序和不重复的节日装饰池。COM9 已更新四应用版并独立校验，精简版仅编译。**v7 沿用 `pixpet/save6` 键**，格式号为 `0x50585007`。大档还依赖 LittleFS，升级前备份要包括 NVS 和 spiffs。回退 v6 时需配套旧备份。

**2026-12-24 宠物 v6 历史记录**　[经营和手机拍照测试](PIXPET_V6.md) · [圆屏模拟预览](pet-v6-preview.png) · [限定伙伴](festival_pets.csv) · [限定商品](festivals.csv)。经营、施工升级、好感等级和 17 个独立节日池沿用到 v7。

**2026-12-24 宠物 v5 历史记录**　使用 `pixpet/save5`。先看[兑换码、喂食和经营](PIXPET_V5.md)及[实机截图](pet-v5-preview.png)。包含隐藏款、装饰、战斗演出、摇晃挑战和手机网页拍照餐。图鉴大类左右滑，底部箭头翻页。“经营 → 打工仔”进入木鱼，累计 1000 次解锁老板。[本轮验收](VERIFY.md)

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
| 宠物 | [配置](../../lib/pixpet/rules.hpp)、[状态](../../lib/pixpet/game.hpp)、[拼豆图案](../../lib/pixpet/art.hpp)、[界面](../../lib/pixpet/ui.hpp)、[存档](../../src/desktop/apps/pet.hpp) | 常驻 8 种，限定 52 种，隐藏 2 种。v7 可迁移 v1–v6，先看 [PIXPET_V7.md](PIXPET_V7.md) |
| 喂食和收益 | [数值生成](../../scripts/pixpet_economy.py)、[心情与饱食](../../lib/pixpet/activities.hpp)、[餐盘](../../lib/pixpet/dining.hpp)、[小城](../../lib/pixpet/town.hpp) | 默认数值见 [BALANCE.md](BALANCE.md)，改表后跑[经营模拟](../../tests/economy.cpp)、[心情专项](../../scripts/test_pet_mood.py)和[活动回归](../../scripts/test_activities.py) |
| 节日蛋池 | [日期](../../src/desktop/calendar.hpp)、[手机页面](../../mobile/index.html)、[图鉴生成](../../scripts/pixpet_table.py) | 每次启动需校时，节日前 7 天到后 6 天开放对应独立池。原生助手仅传当天秒数 |
| 相册与码表 | [相册](../../src/desktop/apps/album.hpp)、[图库](../../src/desktop/gallery.hpp)、[码表](../../src/desktop/apps/speed.hpp)、[行程](../../src/desktop/trip.hpp) | 两者可独立选择，共享 [手机服务](../../src/desktop/phone.hpp)。协议见 [RoundLink](../../mobile/README.md) |
| 回归 | [主机断言](../../tests/desktop.cpp)、[界面导航](../../tests/pixpet_ui.cpp)、[桌面串口](../../scripts/test_desktop.py)、[宠物串口](../../scripts/test_pixpet.py) | 先看 [验证记录](VERIFY.md)，按改动范围选测。串口命令在 [usb.inc](../../src/desktop/usb.inc) |

**排查顺序**　先确认 `AMOLED_APPS` 是否覆盖了配置，再看构建日志的 `Desktop apps`、`memory.json` 的 `ids` 和板上串口 `?` 返回的 `compiled`、`order`。前者表示编译数，后者表示当前可见顺序。

无需通读 `examples/`、`firmware/`、`reverse/`、`.tools/` 或 `.pio/`。保留打包脚本读取的原厂镜像与校验记录。备份、配对信息和个人媒体留在本机。刷写前参阅[分区与备份](../../PLATFORMIO_ZH.md#分区和备份)，应用起始地址为 `0x810000`。
