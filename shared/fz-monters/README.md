# FZ Monters 2027.01.01-toa.1 · 构建与配重

[六条任务、登记补丁和验证范围](../../docs/fz-monters/README.md) · [眠鸟](../../sources/hypnoc-forest/) · [司银龙](../../sources/mhfz-em140/) · [凍王龍](../../sources/mhfz-em150/)

**整合包已包含凍王龍 0.2.0。** 两种后端均无需再叠加单怪升级。运行时请使用 [MHGUXX-Relink f937972f](https://github.com/a3905579045-alt/MHGUXX-Relink/commit/f937972f7d74fa47bf6d2605a903dc1b1f914beb) 或具备相同原地反应接口的版本。只检查原生 ABI 17 无法确认支持。六条任务、101 种素材和酒馆表保持不变。

## 从仓库重建

需要 Python 3.10+、Pillow、Clang（支持 wasm32）和 wasm-ld。Windows x64 还需要 Bash、lld-link、Wine 的开发头文件和导入库。可用 `CLANG`、`LLD_LINK`、`WINE_SDK` 指定路径。WASM 模拟测试另需 Node.js。不要关闭 Python 断言。

本仓库提供三个模块的 C 控制器、任务、掉落、构建脚本、查询页模板和测试。[输入清单](inputs.json)仅列出本地依赖的相对路径与 SHA-256。准备自己有权使用的 2027.01.01-toa.1 整合工程目录或本地源码 ZIP。所需输入包括已转换的模型和动作、树海、音效、物品样本、任务模板、SDK、原版酒馆和登记工具。本版还需要凍王龍的 12 路猎人曲线和匹配的 Relink SDK 输入。仅有旧版 0.1.0 的工程无法通过摘要校验。请把私有输入和输出放在仓库之外。

在兼容库根目录运行。可将 `--inputs` 的值替换为解压后的工程根目录。输出必须是尚不存在的新目录。

```bash
python3 -B shared/fz-monters/assemble.py --inputs "../FZ Monters/dist/FZ-Monters-Source-2027.01.01-toa.1.zip" --out ../fz-work
cd ../fz-work
python3 -B build.py --win64
python3 -B tools/material_guide.py
python3 -B tests/check_weights.py
python3 -B tools/package.py
```

只构建 WASM 时运行 `python3 -B build.py` 并省略打包命令。运行文件在 `build/runtime_mods`。两版打包命令会独立重建并将结果写到 `dist/`。在本地打开 `docs/掉落查询.html`，或用 `docs/素材获取.csv` 查看 183 条权重。可选的 `python3 -B tests/run.py --dist dist` 会运行离线测试。

[组装脚本](assemble.py)只从本地输入读取清单中的文件并逐项核对。三个控制器、六份登记、构建脚本和测试从当前检出版本取得。脚本恢复原工程 `src/hypnoc`、`src/shiginryu`、`src/toa` 布局，将 JS 测试按模块格式放回 `.cjs` 或 `.mjs`，并把 `.html.in` 模板写到构建工具使用的路径。它不会启动游戏、下载输入或安装模组。

同一工具链下，两份成品的 SHA-256 如下。初次构建使用 Python 3.14.4、Pillow 12.1.1、LLVM 21.1.8 和 Wine 11。

| 版本 | SHA-256 |
|---|---|
| Windows x64 | `cebb8481b5085e1ccb286a8969bce2947c1dd0ac76bfb2b7c57d0e5a39691e6b` |
| WASM | `bf1d3ffd6547a7c3a594da48f53172b5375486d211d38021082a5003b7d73698` |

## 核对 ARC 成员

打包后回到兼容库根目录执行。工具只读本地输入和两个解压版，校验文件摘要后逐项比对六个怪物 ARC 和六个任务 ARC。控制台只打印模块名和计数。

```bash
python3 -B shared/fz-monters/verify_archives.py ../fz-work
```

[冻结轨道测试](../../sources/mhfz-em150/README.md#在组装目录核对)覆盖动作内容和触发分支。升级、回退及旧版本验证见[重建与校验](docs/重建与校验.md)。

## 调整材料

修改 [GU 参照物](src/shared/gu_profiles.py) 和 [配重规则](src/shared/gu_balance.py)。修改后在新的组装目录使用 `tools/gu_reference.py --game` 读取自己的解包数据。用 [物品导出插件](tools/item_export/README.md) 和 `tools/item_export/materials.py` 生成素材选集。构建时按 [掉落表](src/shared/frontier_loot.py) 和 [任务生成器](src/shared/frontier_quest.py) 写入各途径。变更输入或发布版本时，请审阅对应摘要、登记、测试基线和升级指纹。

## 来源

由 a3905579045-alt 维护。三种眠鸟与两种司银龙沿用 Monster-Ports 项目的移植工作，保留 MHGUXX-Monster-Ports 贡献者的署名。酒馆源码仍由 [上游登记入口](../../sources/hunt-collections/source.json) 管理。Relink SDK 及依赖按各自许可使用，见[仓库许可](../../LICENSE)。此仓库不提供客户端文件、原版转储、游戏资源、预编译包、私人存档或运行记录。
