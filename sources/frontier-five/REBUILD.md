# 边境极之型 2.2.1 复编输入

[构建步骤和打包边界](整合复编.md) · [验证范围](验证记录.md)

在源码目录执行 `bash 本地复编.sh`。从源码目录也可运行 `python3 -B 整合发布.py` 或 `python3 -B build.py`。这三个入口都执行完整的单 WASM 发布流程。

## 在兼容仓库中复编

从仓库根目录进入 `sources/frontier-five`。以下示例在 Linux 主机编译一个供 Windows 与安卓共用的 WASM ZIP。Windows 开发者可在 WSL 中运行同一组命令。所有输入和编译产物都放在公开仓库外。将示例环境变量设为各自持有的资源与开发工具路径。

```sh
cd sources/frontier-five
python3 -B build.py --api "$RELINK_ROOT" --repo ../.. \
  --from-release "$PLAYER_200" --assets "$WEAPON_ARCS" \
  --fz "$FZ_ROOT" --dat "$FRONTIER_DAT" --nx "$GU_NATIVE_NX" \
  --converter "$CONVERTER_ROOT" --out "$OUTPUT_DIR"
```

使用 Python 3.10+、LLVM 21、Node.js、支持 Rust 2024 的 Cargo，以及锁定依赖的离线缓存。LLVM 工具未加入 PATH 时传入 `--llvm-bin`。`RELINK_ROOT` 为含 sdk/runtime-mod 的 Relink Git 工作区。`--repo` 指向兼容库工作区，当前正式登记或升级前的 2.0.1 均可校验。输出目录必须尚未创建。运行时只需要根目录的玩家 ZIP，解压后检查 `runtime_mods/frontier-five/mod.ini` 和 `mod.wasm`。

- `WEAPON_ARCS` 包含下列四个 ARC。缺省时使用源码旁的 assets 目录。
- `GU_NATIVE_NX` 是 GU 1.4.0 的 data/romfs/nativeNX，`FRONTIER_DAT` 对应授权的逍遥服 dat 目录。
- `FZ_ROOT` 需要 local/逍遥服 下的 plain 和 decoded 表、assets/frontier/素材编号对照.csv、docs/素材获取.csv，以及已构建的 dist/FZ-Monters-WASM 下的 mhfz-em140 物品清单。构建只读这些输入。转换器工程需含 tools/mhfz-resource 和 crates/mhgu-resource。
- 本地游戏档案、模型原件、编译器、游戏截屏和玩家 ZIP 不在公开仓库中。只用源码复编时玩家 ZIP 内容相同，发行目录不含本地预览图。

## 两种控制器输入

可保留上面的其他参数，只替换输入选项。两种路径都使用本地 `assets/w02.arc`、`assets/w02-private.arc`、`assets/w03.arc`、`assets/w12.arc`。摘要在 `tools/retained.py`。以源码目录为当前目录时，可根据实际位置选择下列一种命令。

```sh
python3 -B build.py --from-release ../边境武器风格_单WASM_2.0.0.zip --out ../build
```

本版使用原 2.0.0 单 WASM 玩家 ZIP。工具校验原包、WASM、13 个资源和八段控制器数据的摘要，重建服务地址和内部引用，再逐字节反向校验重定位。原始 WASM 只作为数据读取。

```sh
python3 -B build.py --packs ../packs --out ../build
```

第二种输入为 `mhgu边境-Newtype-202612300024.7z`。Linux 需要 7z 或 7zz。按 sources.json 只读取指定的 21 个输入。本次未用这条路径。

## 调试已有交付

要单独调试运行时测试，可将源码复制到仓库外并补齐 assets，在工程之外新建临时目录，将玩家 ZIP 展开到它的根目录，把交付里的「开发资料/编译记录」复制为同级的 `audit`。下列命令按改动选择，常规构建已执行相关检查。

```sh
node tests/check_runtime.js ../临时目录
node 辿异司银龙防具/tests/combat.js ../临时目录/runtime_mods/frontier-five
python3 -B tests/check_registry.py ../临时目录 ../MHGUXX-Mod-Compatibility --native ../data/romfs/nativeNX
```

源码中的旧武器专项测试使用独立的游戏数据与模拟环境。完整打包步骤无需玩家存档。交付校验可在发行目录运行 `sha256sum -c SHA256SUMS.txt`。
