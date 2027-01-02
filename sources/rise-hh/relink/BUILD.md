# 曙光狩猎笛 / Sunbreak Hunting Horn · v1.0-Relink

`rise-hh` · `1.0.0` · MHGU 1.4.0 · Relink ABI 17 · Windows x64 `horn.dll` · Android ARM64 `librise_hh.so`

[入口 / Entry](01_plugins/rise_hunting_horn/horn.c) · [宿主 / Host](01_plugins/rise_hunting_horn/native.c) · [mod.ini](01_plugins/rise_hunting_horn/mod.ini) · [hooks.csv](hooks.csv) · [资源 / Assets](footprint.json) · [预留 / Plan](../../../reservations/rise-hh.json)

v1.0 沿用既有 W12 岩壁奔跑入口和动作槽。重新生成动作表时从本地 Bank 0 MOT420 读取 73 个根轨采样点，供 394 根据 GU 地面与净空翻越。自然蹬墙和镜头回调见共写与冲突。三维翔虫从本地 Switch 转储构建 acc027 三维模型、纹理和悬浮循环。翼膜反光、近景构图、虫丝和拖尾由宿主实现。私有快照 64 字节，沿用 ABI 17。构建时将本库 sources/rise-db/relink/06_tools/re_efx 中的 scene.h 和 efx.h 放到工作区 06_tools/re_efx。重新运行 --assets 生成私有头文件。无新增 Hook、共享写入或全局 ID。缺少场景接口时回退到原有特效。源码不含游戏素材。

Version 1.0 keeps the original W12 hooks and slots. Regenerate the motion table to obtain 73 root samples from local Bank 0 MOT420 for node 394. Ground and clearance checks use GU terrain. The toolchain builds the acc027 mesh, textures and hover loop from local Switch inputs. A private 64-byte snapshot drives silk, camera fitting, glints and trails on ABI 17. Copy scene.h and efx.h from sources/rise-db/relink/06_tools/re_efx to workspace 06_tools/re_efx before running --assets. Scene services are optional. No new hooks, shared writes or global IDs. No game assets included.

## 开发快照 / Development snapshot

先按[共用构建说明](../../../shared/sunbreak-weapons/BUILD.md)准备隔离工作区，并阅读[共写与冲突](../../../shared/sunbreak-weapons/REVIEW.md)。下列命令在具备本地输入的完整工作区根目录执行。

公会 W12，`RiseHuntingHorn`。注册 26 个函数和 10 个四字节虚表补丁。虚表基址 `+0x174fb80`。`+0x178030` 和 `+0x17885c` 的优先级为 −1。`w12.arc` 改动动作、判定和原生声音请求。`w12_m0.arc` 与 `resident.arc` 仅读。私有特效表 `effect/pel/rise_hh/voice` 从 `0x4c00` 起。保留 `rise_hh_a.bin` 和 `rise_hh_b.bin`。

双端库和配套差分位于 `mix01/runtime_mods/rise-hh` 与 `mix01/mods/RiseHuntingHorn`。末行是宿主模拟。公会训练 30221 复测连续 X、R 演奏、旋律刷新与到期，分开记录物理和音波。持武接法截至 v0.3 跨版累计 434/434，其中 141 组在 v0.3 补齐。v0.4 对向上攀跑增加受阻检查，天花板连续挡住位移时交还原生挂墙。实测三处受阻、登顶和自然跳崖长落地。公开构建脚本直接写出墙面音效选择器名，沿用原值。

Android ARM64 完成构建和离线 ABI 17 验证，未测真机。联机未测。三件混装使用本地操虫棍 2.7.0，见共写与冲突。

```powershell
$hh = '01_plugins/rise_hunting_horn'
$r = .\00_env\work.ps1 -New hhReview
python -B "$hh/source.py" "$r"
if ($LASTEXITCODE) { throw 'W12 source' }
python -B "$hh/build.py" "$r" --assets --android --trim mix01
if ($LASTEXITCODE) { throw 'W12 build' }
python -B "$hh/checks.py" "$r" --pace
```

Follow the [shared setup](../../../shared/sunbreak-weapons/BUILD.md) and [conflict notes](../../../shared/sunbreak-weapons/REVIEW.md) before running these commands from the root of a fully provisioned, isolated workspace.

Guild W12 registers 26 functions and ten four-byte vtable patches at base `+0x174fb80`. The two weight hooks use priority −1. The quest ARC changes motion, hit size and the native sound request bank. The color and melody tables in the other two archives are read-only. Keep both preference files. The public build script uses the original wall sound selector name directly.

Use `mix01/runtime_mods/rise-hh` and `mix01/mods/RiseHuntingHorn`. The last command is a host simulation. In Guild training 30221 check repeated X, R recitals, song refresh and expiry. Cumulative drawn input coverage reached 434/434 across versions through v0.3, including 141 previously missing links. In v0.4 a sustained blocked ascent returns to the native hang. Tested three obstructions, cresting and a natural long cliff landing.

Android ARM64 was built and tested offline against ABI 17. No device run. Multiplayer is untested. See the shared review for the trials with local IG 2.7.0.

## 离线回放 / Offline replay

准备好上述构建输入后，`build.compile_guest(d, replay=True)` 用 [replay.c](01_plugins/rise_hunting_horn/replay.c) 编译 `hh_replay.elf`，供本地测试驱动调用。正常构建仍以 `horn.c` 为入口。请勿把回放文件放进安装包。

With the build inputs ready, `build.compile_guest(d, replay=True)` compiles the offline harness for a local test driver. The runtime build uses `horn.c` and excludes the replay ELF.
