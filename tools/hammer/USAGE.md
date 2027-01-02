# 曙光大锤与极之型五武器兼容工具 / Hammer compatibility builder

## 2.2.1 已内置 / Already integrated

`frontier-five` 2.2.1 已将极之型大锤的 30 招引向 `player\mot\fz19_hammer`。它在 W02 里保留 69 个独立动作，避开公共 LMT 和 hitsize。不要把旧补丁覆盖到 2.2.1 上。下文仅供保留 1.2.0 原包的用户使用。

Frontier 2.2.1 ships its own bank for all 30 hammer moves. Keep its W02 file intact. Use the following read-only command from the repository root to check an installation with both modules enabled. The builder below is for 1.2.0 only.

```sh
python tools/compat.py --patched --installed path/to/runtime_mods
```

## 旧版 1.2.0

此工具仅用于离线游戏。它从本地输入生成极之型五武器的独立兼容副本，保留模块 ID 和版本号。需要 Python 3.12 或更新版本，仅使用标准库。请自行准备以下已展开的文件。

| 参数 | 要求 |
| --- | --- |
| 第一个位置参数 | 标准 W16/W17 版 `frontier-five` 1.2.0，含 mod.ini、mod.wasm 和原始 romfs |
| 第二个位置参数 | 尚不存在的输出目录，放在游戏和输入目录外 |
| --hammer-mod | 现有 `rise-hammer` 0.8.9 Runtime 模块目录，ABI 17 |
| --hammer-assets | 对应 RiseHammer 资源目录，内含 romfs |
| --stock | 自备的 GU 1.4.0 原版目录，内含 romfs/nativeNX/arc/player/quest/w02.arc |

在工具所在目录运行，按实际位置修改路径。命令示例适用于中英文说明。

```powershell
python -B build.py D:/input/frontier-five D:/output/hammer-fz --hammer-mod D:/input/rise-hammer --hammer-assets D:/input/RiseHammer --stock D:/input/GU
```

1. 先退出游戏，备份完整的原版 frontier-five 目录及存档，包括 Relink 扩展存档。保留已安装的曙光大锤和全部对应资源。
2. 输出位于 `D:/output/hammer-fz/runtime_mods/frontier-five/`。仅用兼容副本中的 `mod.wasm` 和 `romfs/nativeNX/arc/player/quest/w02.arc` 覆盖已安装的同版文件。两个文件必须一起更换。不要同时装载两份 frontier-five，原包的其他依赖和互斥条件仍然适用。
3. 在道具箱切换风格后再出发。使用极之型时关闭曙光大锤的风格选择。使用曙光时退出极之型，选择公会底层的曙光。0.8.9 在重启后可能恢复默认关闭状态，遇到这种情况请在本次游戏内重新选择。不要同时强制开启两套大锤动作。
4. 回退前先换回原版装备和原生风格，保存并退出。整套恢复备份的 frontier-five，保留曙光大锤时原有的 W02 冲突会重新出现。新武器仍在使用时切勿单独删除扩展存档。

两个包都保留原版 88 个动作，各新增 188 和 69 个，其中 58 个槽重合。工具保留曙光的 298 槽主表和判定形状，把极之型新增的 69 个片段移到 `player\mot\hm_fz12`。仅重写 WASM 数据段内风格 51002 的动作路由。25 个招式用到 15 个片段，前两个派生按 Relink 1.0-preview 支持的字段顺序编码以保持原有字节数。指令、其他风格和装备 ID 均不变。119 个 ARC 差分成员与本地原版合并后为 288 个。请在本地使用输出，勿再分发游戏或第三方文件。

验证范围为 Windows x64 Relink 1.0-preview 的隔离 60 FPS 任务，覆盖两种加载次序、X/A 起手、攻击窗口、收刀和退出。没有验证全部招式、实际扣血、其他武器、联机或 Android 真机。

## English

For offline play only. This Python 3.12+ standard-library tool creates a local copy of Frontier Five with its original module ID and version. Supply your own expanded inputs. Run the example above from the tool directory and adjust the paths.

| Argument | Required input |
| --- | --- |
| First positional | Original standard W16/W17 frontier-five 1.2.0 with mod.ini, mod.wasm and romfs |
| Second positional | A new output directory outside the game and source folders |
| --hammer-mod | Installed rise-hammer 0.8.9 Runtime module folder, ABI 17 |
| --hammer-assets | Matching RiseHammer directory containing romfs |
| --stock | Your GU 1.4.0 dump containing romfs/nativeNX/arc/player/quest/w02.arc |

1. Exit the game. Back up the full original frontier-five directory and your saves, including Relink's extension data. Keep Rise Hammer and all its matching assets installed.
2. From `D:/output/hammer-fz/runtime_mods/frontier-five/`, copy both `mod.wasm` and `romfs/nativeNX/arc/player/quest/w02.arc` over the corresponding installed files. Replace the pair together. Keep only one active frontier-five. All other prerequisites and exclusions from the original package still apply.
3. Select a style at the item box before departure. For Frontier, turn off the Rise Hammer style first. For Rise, leave Frontier and select the Guild-based Rise style. Version 0.8.9 can revert to its disabled default after restart. Reselect Rise in the current session if needed. Do not force both hammer controllers on together.
4. To revert, switch to native gear and style, save and quit, then restore the complete frontier-five backup. The original W02 conflict returns if Rise Hammer is still installed. Keep the extension save while using added equipment.

Both inputs preserve 88 retail animations. Rise adds 188 clips and Frontier adds 69, with 58 overlapping slots. The tool keeps Rise's 298-slot W02 table and hit shapes and moves all 69 Frontier clips to `player\mot\hm_fz12`. It reroutes only style 51002 in the embedded WASM JSON. Its 25 moves use 15 clips. The first two branches use the ordered field representation accepted by Relink 1.0-preview to preserve the byte count. Instructions, other styles and equipment IDs stay unchanged. Relink merges the 119-member ARC delta with the retail data to produce 288 members. Keep generated copies local. Do not redistribute game or third-party assets.

Validation covers isolated Windows x64 Relink 1.0-preview sessions at 60 FPS, both load orders, X/A openers, attack windows, sheathing and clean exit. Full movesets, damage to targets, other weapon types, multiplayer and Android hardware remain untested.
