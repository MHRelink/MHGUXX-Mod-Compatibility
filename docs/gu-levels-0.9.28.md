# gu-levels 0.9.28 兼容候选

本候选针对 `MHGU-Relink-MobileMods` 的 `gu-levels 0.9.27` 三种 WASM 包。检查基准是本仓库当前 `main` 的登记和 `catalog/monster-ports.json`。

## 已确认的冲突

`anjanath-lab 1.1.0` 使用物品号 `3180–3187`。原 `gu-levels 0.9.27` 的八个复合珠也使用这八个号，因此两个登记在同一加载环境中会抢占物品记录。原版 `0.9.21` 登记保留为历史证据，没有被覆盖。

## 兼容处理

- 将八个复合珠按原顺序迁移到 `3501–3508`
- 同步 `secret.json`、`gu_levels_rm.json`、`levels.bin`、`recipes.bin`
- 同步装饰品表、工房 ARC、简繁物品名称和说明
- 同步三个 CSV 目录和字符串标识
- 更新 WASM 内的注册表、目录引用、CRC、工房上限和背包遍历常量
- 旧号不做自动存档迁移。使用新角色或完整备份，并保留回退包

## 可复现构建

`tools/relocate_gu_levels.py` 使用固定输入 ZIP，输出目录必须是新的目录。它不会修改输入包。示例

```sh
python3 tools/relocate_gu_levels.py \
  path/to/MHGU1.4-WASM-秘传珠兼容12-点数制-允许免素材.zip \
  out/MHGU1.4-WASM-秘传珠兼容12-点数制-允许免素材.zip
```

输入包的 SHA-256 必须先从移动项目的 `outputs/gu-levels-0.9.27-测试候选/SHA256.txt` 核对。构建器只处理 `0.9.27` 包格式，遇到其他版本会在结构校验阶段失败。

## 本地候选输出

输出包保存在共享工作区的 `artifacts/gu-levels-0.9.28/`，没有提交到兼容仓库。当前哈希如下

| 制式 | SHA-256 |
| --- | --- |
| 点数制，允许免素材 | `2e31e930b7d48befd6337e737497ad28af2e32abaac8a85a99a301b8d7f1c7f3` |
| 点数制，限制免素材 | `9eeb113e5da30ef829f436fe441592207f3e0999f3f2bf5aa8bf8ea952c46f7c` |
| 等级制，允许免素材 | `76ad0dedf488ea44b32e2abcc88427858b67aa04c9ce42643e286cf96c4dabac` |

## 已执行验证

- 三个 ZIP 均可完整解压，文件数仍为 41
- WASM `wasm-validate` 通过
- `3180–3187` 已从 JSON、CSV 和新包文本引用中清除
- `3501–3508` 的注册、配方、装饰品行和目录引用均存在
- `levels.bin` CRC 与文件内容一致
- `gu_levels_rm.json`、`recipes.bin`、`secret.json` 的嵌入 CRC 已更新
- 两处背包遍历常量已更新为 978 和 3508

WASM 的真实 Android 实机、联机和完整存档往返仍需在目标宿主上复核。预留登记为 `reservations/gu-levels-0.9.28.json`，正式发布前需由维护者把候选登记合并到正式模块记录并保留历史版本。
