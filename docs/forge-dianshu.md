# 外部 Forge 秘传珠包：Anjanath 编号让位 / External Forge jewel pack ID record

更新：2026-12-31（GU 1.4.0，Forge）。本页是外部 Forge 成品的兼容性记录，**不是 Runtime ID 登记**。该包不在 `mods/`、`REPORT.md`、`PATCHED.md` 或本库发布资产中；本库也不托管它的二进制或源码。

## 记录对象 / Recorded build

`MHGU1.4-Forge-秘传珠兼容12-点数制-允许免素材-一匹狼珠2孔-精简版-崛起双珠-纹章分离.zip`

- SHA-256：`73b48c396858062a7da38f26039d6052f2c80091d12779d12d99b8f8cce92ae5`
- 266 件物品、407 条工房配方（原生 242 + 自定义珠子 165）、280 行模组注册表（含 14 个旧珠别名）、562 行装饰品表、39 个文件。
- 来源与构建脚本包 SHA-256：`e5b493b05cd723ba48687dc968d1888e43a5d459b77056decffba3522d7067ec`（未提交到本库）。
- 纹章系统已拆为独立 Forge 包，不依赖本珠子包；本页不涉及纹章的 Runtime 登记。

上述文件是外部构建产物，仅以摘要标识被测对象。仓库没有旧 Forge 珠子包、标签或 Release 可供替换；按本库 `CONTRIBUTING.md`，不得将安装包或二进制提交到 Git。

## 编号调整 / ID relocation

仓库快照中的 `anjanath-lab@1.1.0` 在 Monster-Ports 目录声明素材 `3180–3187`。上游 [MHGUXX-Monster-Ports PR #9](https://github.com/MHRelink/MHGUXX-Monster-Ports/pull/9)（修复提交 `57276706e6ecd42d71f4c91d7d778d2a991fe3cb`）已把其 v1.2 候选素材改到 `3510–3517`，但该候选截至本记录仍标明未发布，兼容库也没有可安装的 v1.2 包。

因此外部 Forge 珠子包自行让出旧段，把原来占用 `3180–3187` 的 8 颗尾部珠整体迁到 `3192–3199`：

| Forge 旧 ID | Forge 新 ID | 物品 |
|---:|---:|---|
| 3180 | 3192 | 穿凰珠【5】 |
| 3181 | 3193 | 极·穿凰珠【5】 |
| 3182 | 3194 | 爆骁珠【5】 |
| 3183 | 3195 | 极·爆骁珠【5】 |
| 3184 | 3196 | 冰原·加护珠【1】 |
| 3185 | 3197 | 要塞珠Ⅲ【3】 |
| 3186 | 3198 | 气刃珠【2】 |
| 3187 | 3199 | 一匹狼珠【2】 |

最终布局：

- Forge 自定义珠主体 `2991–3179`，崛起双珠 `3190–3191`，迁出的尾部 8 颗 `3192–3199`。
- `3180–3187` 留给 `anjanath-lab@1.1.0`；`3188–3189` 留空；`3510–3517` 留给上游 v1.2 候选，均未被该 Forge 包占用。
- 旧版 `dianshu-rm` 的退役记录和 `gu-levels` 的既有互斥关系不因本页改变。Forge 包与 `gu-levels` 仍是同用途珠子提供者，不应同时启用。

## 存档兼容 / Save compatibility

旧 Forge 布局可以由新包自动迁移：

- v1、v2、v3 的独立物品档分别映射到最终 v4；v3→v4 仅把 `3180–3187` 映到 `3192–3199`，其余物品 ID 不变。
- 装备上的珠子引用和配对快照一并迁移；写入 JWI1 v4 与 JLY4 标记。
- 迁移前保留 `*.jwl-v1.bak`、`*.jwl-v2.bak`、`*.jwl-v3.bak`；崩溃后的 pending 恢复和重复加载幂等由离线回归覆盖。
- 回退旧版仍须整套恢复对应模组与同一时点存档。此处记录的是 Forge 档格式，不是 Runtime 存档。

## 验证与边界 / Evidence and limits

作者提供的离线验证（不是本库兼容检查器的输出）：

- 发布校验：3180–3189 在 Forge 物品目录、装饰品表、中文字体文本和配方产品中均为空；3190–3191、3192–3199 完整；尖角硬币内嵌表为原生 29 条。
- 存档迁移：v1→v4、v2→v4、v3→v4、备份恢复、幂等和标记丢失场景通过。
- Forge 玩法回归：一匹狼珠在 3199 以 6000z 制作；库存列表可见；效果 325 在 17 个武器类别生效，独行攻击 +100，同区有猎人时抑制；崛起双珠与独立纹章回归通过。

未验证：

- 没有使用真实 `anjanath-lab@1.1.0` 完整包进行双模组实装、任务、奖励和存档测试（环境中没有该包）；上游 v1.2 候选也没有可安装包。
- 本页只消除 Forge 包与 Anjanath 的**物品编号声明重叠**。Forge 包与 `rise-ls`、`rise-sa`、`rise-hammer`、`cb-combat` 等模块的共享 `arc/village/common_*.arc` 路径及若干共享 hook 仍是独立的实装复核项，不能用本页当作已通过混合运行。
- 本库的 `tools/compat.py` 只检查 Runtime 登记，不模拟 Forge NRO 或 Forge 存档；本页不会改变 `REPORT.md`、`PATCHED.md` 或任何现有冲突结论。

## English

This page records an **external Forge build**, not a Relink Runtime ID. The build is not registered in `mods/`, `REPORT.md`, or `PATCHED.md`, and no binary or package is added to this repository.

The repository's current `anjanath-lab@1.1.0` snapshot claims items `3180–3187`. Upstream Monster-Ports [PR #9](https://github.com/MHRelink/MHGUXX-Monster-Ports/pull/9) merged a candidate that moves Anjanath to `3510–3517`, but that release is still unpublished. The external Forge jewel pack therefore vacated `3180–3187`, moving its eight tail jewels to `3192–3199` (including Lone Wolf from `3187` to `3199`). The final Forge jewel ranges are `2991–3179`, `3190–3191`, and `3192–3199`; `3180–3187` and `3510–3517` are not used by the Forge pack.

Old Forge saves (JWI1 v1/v2/v3) migrate to v4, including equipment decoration references and paired snapshots, with `.jwl-v1/v2/v3.bak` backups. The author's offline tests passed release validation, all three migration sources, Lone Wolf at 3199, the Rise jewels, and the standalone sigil regression. No real Anjanath 1.1.0 package was available for a mixed game test, and no binary v1.2 candidate was available. Shared ARC paths and hooks with other mods remain unverified here. This record does not change any Runtime registration, report, or known conflict.
