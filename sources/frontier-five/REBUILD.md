# 11 风格 2.0.1 本地复编 / Local build

在公开仓库外复制 `sources/frontier-five` 或展开源码 ZIP，进入包含 `build.py` 的目录。使用 Python 3.10+ 和 LLVM 的 clang、ld.lld、llvm-nm、llvm-objcopy、wasm-ld。可用 `--llvm-bin` 指定工具目录。不要使用 Python 优化模式。Windows 与 Android 使用同一份 WASM。在 Windows 命令行可使用 `py -3 -B build.py --from-release ../边境武器风格_单WASM_2.0.0.zip --llvm-bin ../llvm/bin --out ../build`。以下命令假设兼容库与源码副本位于同一个父目录，输出路径必须尚不存在。

## 选择控制器来源

两种方式都要在副本的 `assets/` 中放入 2.0.0 复编工程的 `w02.arc`、`w02-private.arc`、`w03.arc`、`w12.arc`。摘要见 `tools/retained.py`。请自行提供获授权的输入。公开源码和源码 ZIP 不含游戏资源、编译产物或原包。

**使用完整的 2.0.0 单 WASM 玩家 ZIP**。这是本次交付使用的路径。将原包放在下列相对路径，或替换为实际路径。只读取 ZIP 内的指定数据，核对整包、WASM、13 个资源和 8 个控制器段的 SHA-256。只重链接保留段，核对每个重定位并逐字节回查。输入必须是未改动的玩家 ZIP。

```sh
PLAYER='../边境武器风格_单WASM_2.0.0.zip'
python3 -B build.py --from-release "$PLAYER" --out ../build
python3 -B tests/check_sources.py ../build --from-release "$PLAYER"
```

**使用 Newtype 7z 原包**。将 `mhgu边境-Newtype-202612300024.7z` 放到 `../packs/`。Linux 需 7z 或 7zz，Windows 使用系统 tar。构建器核对整包摘要和 `sources.json` 中的 21 个输入，不需要速爆斧和霸玉原包。若用此方式，执行以下命令代替上面两条 Python 命令。

```sh
python3 -B build.py --packs ../packs --out ../build
python3 -B tests/check_sources.py ../build --packs ../packs
```

构建会校验展开目录和打包结果。`--check-only` 跳过打包。完整构建生成 `runtime_mods/`、`audit/` 和 `边境极之型（11 风格）_2.0.1/`。在交付目录可用 `sha256sum -c SHA256SUMS.txt` 逐项核验。

## 检查资源、登记和回调

运行时模拟需要 Node.js，ARM 桥接需要 Unicorn 2 和 LLVM。登记检查针对具有同版正式登记的兼容库，狩猎笛检查读取曙光笛开发版的资源清单。

```sh
REGISTRY=../MHGUXX-Mod-Compatibility
python3 -B tests/check_assets.py ../build
python3 -B tests/check_horn.py assets/w12.arc --peer "$REGISTRY/sources/rise-hh/relink/footprint.json"
python3 -B tests/check_hit.py
python3 -B tests/test_media.py
node tests/check_runtime.js ../build
python3 -B tests/check_registry.py ../build "$REGISTRY"
```

## 可选的工房与商店回放

需 Unicorn 2、本地 GU 1.4.0 的 `main.elf`、Relink 的 ARM 适配器 `relink-gu` 和授权的 mhgu-mods 测试脚本。下列命令使用前述玩家 ZIP。若改用原始控制器，替换为 `--packs ../packs`。CSV 输出不能已存在。

```sh
python3 -B tests/check_shop.py ../build --from-release "$PLAYER" \
  --gu ../relink-gu --elf ../main.elf --fixtures ../mhgu-mods \
  --report ../shop.csv
```

本次使用 MHRelink/MHGUXX-Relink 的 `88b38bc3509d08c017863709d701ce1d413e6a32`。在 super-wzk/mhgu-mods 的独立副本中，保留 `plugins/` 下的目录层级。取 `0f76432b9c780df37a0de1ccea74eff04a1abcae` 的 `mhgu-sdk-runtime/tests/{gu_replay,verify_equipment_registry,verify_weapon_ids}.py` 和 `great-sword-extreme/tests/{verify_style,verify_menu}.py`，另取 `bb7437a2d53996c14dd3019b97c16293096cff9a` 的 `great-sword-extreme/tests/verify_trade.py`。脚本核验输入版本，换行按 LF 归一化。测试只使用隔离的内存数据，不需要玩家存档。

Copy this source tree outside the checkout. Supply the four original 2.0.0 ARC inputs and either the pinned player ZIP or the Newtype archive. The player ZIP path re-links the eight retained ARM segments and checks all unchanged bytes. The original 7z path checks the 21 archived inputs. Use a new output directory. Keep local inputs, binaries and logs outside the public repository.
