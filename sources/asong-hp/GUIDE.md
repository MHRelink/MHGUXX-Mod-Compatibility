怪物血条 v1.0-Relink / Monster HP Overlay

功能
显示最大生命值超过 500 的大型怪物，按最大生命值降序排列。默认左下角显示中文名、当前和最大生命值，异区文字变暗。在 Runtime Mods 的 asong-hp 设置中可切换英文、同区过滤、百分比、图腾或扁平外观、镜像和扣血方向，调整位置、尺寸和 RGBA 颜色。诊断模式可在无怪物时预览。
部位默认关闭。P1–P8 是游戏槽号，怯为硬直剩余值，破为破坏剩余值，方括号为已破坏次数。特殊形态和新增怪物可能显示未知或沿用基础物种名。

安装
使用支持按平台选库及原生 HUD 的 Relink ABI 17（GU 1.4.0）。Windows x64 与 Android ARM64 共用本包。将 ZIP 解压到当前 Relink 数据根目录，合并 runtime_mods。在 Runtime Mods 中启用 asong-hp，保存并重启。Windows 可用 F1 打开设置，调好后保存。旧版 hp_overlay.ini 不会自动导入。
默认用宿主字体。可将自备中文字体放到 runtime_mods/asong-hp/assets/font.ttf，启用外置字体后保存并重启。卸载时禁用并保存，退出后移除 runtime_mods/asong-hp。

Features
Lists large monsters with max HP above 500 in descending max HP order. The lower-left display shows Chinese names and current/max HP by default. Text dims outside your area. In Runtime Mods, select asong-hp to change language, area filter, percentage, totem or flat style, mirroring, drain direction, layout and RGBA colors. Debug mode previews the bar when no monsters are present.
Optional P1–P8 rows show game slot numbers, remaining stagger and break values, and break counts in brackets. Special forms or added monsters may show an unknown or base species name.

Installation
Requires GU 1.4.0 and Relink ABI 17 with platform library selection and native HUD support. Extract this shared Windows x64 and Android ARM64 ZIP into the active Relink data root, merging runtime_mods. Enable asong-hp in Runtime Mods, save and restart. On Windows, open settings with F1 and save changes. Legacy hp_overlay.ini files are not imported.
The host font is used by default. For a custom CJK font, place your file at runtime_mods/asong-hp/assets/font.ttf, enable Custom font, save and restart. To uninstall, disable and save, then exit and remove runtime_mods/asong-hp.
