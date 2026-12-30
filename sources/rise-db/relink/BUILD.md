# 曙光双刀 / Sunbreak Dual Blades · v2.2-Relink

`rise-db` · MHGU 1.4.0 · Relink Native ABI 17 · Windows x64 / Android ARM64

[mod.ini](01_plugins/rise_dual_blades/mod.ini) · [构建入口 / Build entry](01_plugins/rise_dual_blades/port.py)

## 中文

清单版本为 `2.2.0`。本版已交付通用包使用当时的 `v2.2-Recomp` 名称。`release.py` 和配套说明保留原名，以便对应实际构建。本次只提供源码。

`port.py` 使用 `dual.c` 和同目录逻辑生成双端模块，复用大锤菜单、HUD 及原生桥接模板，斩斧的符号、内存和平台封装，以及盾斧与翔虫的共用逻辑。`release.py --stage` 从同一份未开启跟踪的 ARM 逻辑编译 `dual.dll` 和 `librise_db.so`，并检查清单、导出与平台。依赖 pefile。将 `MHGU_ARCBARBER` 指向本地 arcBarber 的 `arctool.py`。

可审阅本版运行代码及生成流程。单独克隆无法重建。需要自备 `04_assets/MHGU_romfs/romfs/`、`Windows-MHGUXX-Relink/data/romfs/` 中的字体和公共纹理、《曙光》Switch 16.0.1 资源及配套数据。`port.py --source --assets` 在本机生成动作、攻击、音效、HUD 和场景表。`release.py` 还依赖裁剪后的 `w11.arc`、`actions.arc`、`silk.arc` 及 `effects.rgba`。音画处理还依赖工作区的 `effect_resource_graph`、另行授权的 `texwrite`、原作 Wwise 音库、wwiser 和音频编解码工具。差分使用 arcBarber 1.3。素材索引须使用当前工作区路径。

### 构建环境

在独立的完整工程副本中使用本页命令。相对路径以本目录为根，沿用 `01_plugins/` 和 `06_tools/` 的布局。工作区助手 `00_env/work.ps1` 创建 `02_build/latest/runs/` 下带 `.mhgu-task` 标记的新目录。工作区助手、游戏和 SDK 均需另备。不要在游戏安装目录中运行构建脚本。

- Windows x64 上使用 Python 3.11+、pyelftools、NumPy、SciPy、Pillow、zstandard、`arm-none-eabi-gcc` 和 UCRT64 Clang。编译器须在 `PATH` 中。Android ARM64 使用 `.tools/android-ndk-r27c/`。
- 将 `RELINK_SDK` 指向具有 `runtime/mod_native.h` 和 `runtime/mod_api.h` 的 Relink Native ABI 17 SDK 根目录。两端共用同一套 ARM 逻辑。
- 素材转换需要自备合法的 MHGU 与《曙光》Switch 资源、REasy 及配套类型库、ASTC 解码器和本地格式工具。`gu_lmt`、`mtgu_tex`、`build_effect_assets` 和 mhw-anim-tools 的 Python 模块由工作区提供。公开代码去掉了开发机的绝对路径。

### 完整工作区命令 / Full workspace commands

```powershell
$sdk = (Resolve-Path -LiteralPath $env:RELINK_SDK).Path
$r = .\00_env\work.ps1 -New risedb
$db = '01_plugins/rise_dual_blades'
python -B "$db/port.py" $r $sdk --source --assets
if ($LASTEXITCODE) { throw 'Asset build failed' }
$trimmed = "$r/trimmed/mods/RiseDualBlades"
python -B $env:MHGU_ARCBARBER trim '04_assets/MHGU_romfs/romfs' "$r/RiseDualBlades" --out $trimmed --flat --jobs 2
if ($LASTEXITCODE) { throw 'Overlay trim failed' }
python -B $env:MHGU_ARCBARBER merge '04_assets/MHGU_romfs/romfs' $trimmed --out "$r/regrow" --jobs 2
if ($LASTEXITCODE) { throw 'Overlay merge failed' }
python -B "$db/release.py" $r --stage $sdk
```

## English

The manifest version is `2.2.0`. The delivered universal package used the name `v2.2-Recomp`. `release.py` and its guide retain that label to match the historical build. This update supplies source only.

`port.py` builds from `dual.c` and adjacent implementation files. It uses Hammer menu, HUD and native bridge templates, Switch Axe symbol, memory and platform adapters, and shared Charge Blade and Wirebug logic. `release.py --stage` builds `dual.dll` and `librise_db.so` from a single non-tracing ARM payload and checks the manifest, exports and architectures. It requires pefile. Set `MHGU_ARCBARBER` to the local arcBarber `arctool.py`.

The runtime and generation pipeline are available for review. A clean checkout alone cannot reproduce the build. Supply `04_assets/MHGU_romfs/romfs/`, the font and shared textures from `Windows-MHGUXX-Relink/data/romfs/`, and Sunbreak Switch 16.0.1 resources and matching metadata. `port.py --source --assets` generates local motion, hit, audio, HUD and scene tables. `release.py` also needs the trimmed `w11.arc`, `actions.arc`, `silk.arc` and `effects.rgba`. Media processing also requires the workspace's `effect_resource_graph`, a separately licensed `texwrite`, source Wwise banks, wwiser and audio codecs. Use arcBarber 1.3 for overlay diffs. Asset reports must already use current workspace paths.

### Build environment

Run the commands above in an isolated copy of the full development workspace. Paths are relative to this directory and preserve the original `01_plugins/` and `06_tools/` layout. The external workspace helper `00_env/work.ps1` creates a fresh directory marked with `.mhgu-task` under `02_build/latest/runs/`. Supply the helper, games and SDK separately. Keep builds outside the game installation.

- On Windows x64, use Python 3.11+, pyelftools, NumPy, SciPy, Pillow, zstandard, Arm GNU `arm-none-eabi-gcc` and UCRT64 Clang. Put both compilers on `PATH`. Android ARM64 uses `.tools/android-ndk-r27c/`.
- Set `RELINK_SDK` to a Relink Native ABI 17 SDK root containing `runtime/mod_native.h` and `runtime/mod_api.h`. Both targets use the same ARM logic.
- Asset conversion requires your own authorized MHGU and Sunbreak Switch resources, REasy with matching type definitions, an ASTC decoder and local format tools. Supply `gu_lmt`, `mtgu_tex`, `build_effect_assets` and the mhw-anim-tools Python modules in the workspace. Machine-specific absolute paths have been removed.
