# 曙光双刀 · Linux 构建 / Dual Blades on Linux

`rise-db` · MHGU 1.4.0 · Relink Native ABI 17 · Windows x64 + Android ARM64

## 有匹配的私有输入时

在 `gumod` 载入 `source ./linux-env.sh`。也可从团队源码的 `sources/rise-db/relink` 根目录单独构建。需 Python 3.11+、pyelftools、pefile、PATH 内的 `arm-none-eabi-gcc` 和三个环境变量。将 `MHGU_WINDOWS_CC` 指向 MinGW x64 GCC，`MHGU_ANDROID_CLANG` 指向 NDK r27c 的 Linux Clang，`MHGU_RELINK_SDK` 指向包含 `runtime/mod_native.h`、`mod_native_gameplay.h` 和 `mod_native_resources.h` 的 Relink 17 或 18 源码根目录。

在完整工作区用 `run=$(python -B 00_env/work.py --new dualblades)` 创建隔离目录。团队源码独立构建和离线测试时，可以用 `run=$(mktemp -d)` 创建空目录，再用 `touch "$run/.mhgu-task"` 标记该临时目录。设 `inputs` 为下节生成的私有表目录，`resources` 为只读的匹配资源根目录，包含下面四份自备文件。

```text
mods/RiseDualBlades/romfs/nativeNX/arc/player/quest/w11.arc
mods/RiseDualBlades/romfs/nativeNX/arc/rise_db/actions.arc
mods/RiseDualBlades/romfs/nativeNX/arc/rise_db/silk.arc
runtime_mods/rise-db/effects.rgba
```

```bash
db=01_plugins/rise_dual_blades
python -B "$db/build_relink.py" "$run/distdb" --inputs "$inputs" --resources "$resources"
```

构建器默认取本机兼容库 `sources/rise-db/relink` 的共用模板，单独检出时取该源码树本身。用 `--templates` 可明确指定快照根目录。当前双刀目录提供全部武器逻辑。两端嵌入同一份 ARM 逻辑。每次指定新输出目录，验证双端库、清单和说明后才生成候选目录。仅诊断时加 `--trace`。成品应从验收通过且未启用跟踪的同一候选目录打包。

## 完整工作区重建私有输入

本次修改复用 2.2 已裁剪资源，未重做声音、动作或特效。需要原有的 GU、曙光 Switch 16.0.1 转储、配套字体、REasy、wwiser、texwrite、ASTC 解码源码及原工程 Python 依赖。另需本机 C 编译器和 Linux 版 mmh3。先在新的隔离目录运行下列命令，再运行上面的构建命令。

```bash
source ./linux-env.sh
run=$(python -B 00_env/work.py --new dualblades)
db=01_plugins/rise_dual_blades
inputs="$run/inputs"
resources="$PWD/Windows-MHGUXX-Relink"
UV_CACHE_DIR="$PWD/.cache/rise-db-uv" uv pip install --offline --target "$run/deps" mmh3==5.3.2
PYTHONPATH="$run/deps" python -B "$db/prepare_relink.py" "$inputs" --resources "$resources"
```

`.cache/rise-db-uv` 仅用于复用本机 mmh3 离线安装缓存。新环境首次下载依赖时去掉 `--offline`。正式环境只读。脚本从原作重建动作、判定、镜头、HUD 和特效表，校对旧音库请求顺序，检查特效图集、翔虫特效库的条目及顺序与 W11 命中表，动作只容许平移轨道的浮点舍入差异。实际输出沿用输入的四份资源。更改音画或动作时，按完整资源生成和 ARC 差分流程重新制作及验收。私有表、工具缓存、游戏数据及暂存区不随公开源码提交。

## English

Run the build command in the first section from a full workspace or the team’s `sources/rise-db/relink` directory. Supply an isolated empty `run` directory, `inputs` containing the private generated tables, and a read-only `resources` root with the four files listed above. Install Python 3.11+, pyelftools, pefile and Arm GNU `arm-none-eabi-gcc`. Set `MHGU_WINDOWS_CC` to MinGW x64 GCC, `MHGU_ANDROID_CLANG` to NDK r27c Clang for Linux and `MHGU_RELINK_SDK` to the Relink 17 or 18 tree with the native, gameplay and resource headers under `runtime/`.

The builder combines the current Dual Blades sources with the team’s pinned Dual Blades templates. The standalone checkout supplies its own templates. Use `--templates` to select a snapshot explicitly. Both targets embed identical ARM logic. Give each run a new output directory. The builder validates both libraries, the manifest and the bilingual guide before exposing the candidate. Reserve `--trace` for diagnostics. Package the exact verified non-tracing stage.

The second command block regenerates private inputs in the full workspace. It needs the matching 2.2 overlays, GU and Sunbreak Switch 16.0.1 dumps, fonts, REasy, wwiser, texwrite, ASTC decoder source, the original project dependencies, a host C compiler and Linux mmh3. The local `.cache/rise-db-uv` cache supports offline installation of mmh3. Omit `--offline` for the first dependency download on a new machine. The script rebuilds motion, collision, camera, HUD and effects tables, checks sound request mapping and verifies the atlas, wire effect members and their order, and W11 hit data. Only float rounding on W11 translation tracks is tolerated. The candidate keeps all four existing resource files unchanged. For different media or motions, repeat the full resource build and ARC overlay validation. Keep generated tables, tool caches, game files and staging directories private.

## v2.4-Relink 接入测试 / Integration tests

使用 [Relink 源码](https://github.com/MHRelink/MHGUXX-Relink) 的 ABI 18 头文件构建，运行时请求 ABI 17。可选核心 v0.2-Relink 在独立仓库构建。双刀的公共接口声明与替换技目录在构建时确定，无需安装核心即可构建与运行。已有的 2.3 私有表可直接复用。构建器从当前双刀目录读取新版规则、装备和双书适配代码。

For a separate checkout, create a fresh temporary directory with `run=$(mktemp -d)` and mark it for offline tests with `touch "$run/.mhgu-task"`. Build against the Relink ABI 18 headers and request ABI 17 at runtime. Sunbreak Core v0.2-Relink builds separately. The weapon carries the interface declarations and generates its own switch skill catalog. The same 2.3 private tables are reusable. Both builds and standalone play work without the core.

```bash
db=01_plugins/rise_dual_blades
checks="$db/验证/v2.4-Relink"
gcc -std=c11 -Wall -Wextra -Werror -I"$MHGU_RELINK_SDK/runtime" -I"$db" "$checks/client_test.c" -o "$run/db-client"
"$run/db-client"
"$run/db-client" offline
python -B "$checks/guest_rules.py" "$run"
```
