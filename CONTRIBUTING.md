# 登记与修改 / Contributing

[让 AI 协助登记或关联源码 / Register with AI](docs/ai-registration.md) · [检查与提交 / Preflight](docs/ai-registration.md#verify)

## 开发和共同维护 / Team development

新项目先读[团队指南](docs/team.md)，预留开发中需要的内容。任何有写权限的成员都可用自己的分支修改本仓库已获授权的代码。保留作者署名，在 PR 中写明影响、实测和未测范围。正式版本的兼容登记按下文维护。

Start with the [team guide](docs/team.md) and reserve planned work. Contributors with write access can edit any authorized in-tree project on their own branches. Preserve credits and document impact, tests and gaps in the PR. Follow the release registration steps below when shipping.

## 新增模块 / New modules

一个 Runtime ID 对应一个 `mods/<id>/` 目录。只跟踪每项功能的当前正式交付版本。在有权限的本地工作树里读取已展开的清单。请勿提交游戏文件、资源正文、存档、原始日志、二进制、密钥或私人路径。

Use one directory per runtime ID. Work from authorized local manifests. Keep `mods/` metadata-only. Place approved code in `sources/` or `shared/`. Keep game files, saves, raw logs, binaries and private paths out of Git.

```sh
python tools/register.py "D:/Relink/runtime_mods/example" --group team --owner your-login
python tools/compat.py --ci --report REPORT.md
python tools/compat.py --patched --report PATCHED.md
python -m unittest discover -s tests
python tools/compat.py --ci --check-report
```

`register.py` 只创建新目录，不覆盖已有登记。可加 `--companion DIR`（含 romfs 的配套目录，可重复）和 `--trace PATH.csv`（GU hook_audit 实采表）。草稿自动读取模块 ID、版本、类型、游戏、API、ABI、已知依赖和冲突 ID 以及资源相对路径。请人工核对声明中的版本约束和变体，补齐运行期行为和证据。更新时直接编辑对应文件并重新生成报告。

The draft command never replaces an existing registration. Optional `--companion` and `--trace` add overlay paths and hook_audit rows. Verify the release, dependency semantics and dynamic behavior before submitting. Update existing files in place.

清单、安装检查和预览共用 Relink 默认值。未写 `kind` 时按 Lua 处理，未写 `api` 时按 1 处理。草稿从 `[dependencies]` 提取必需模块 ID，从 `[conflicts]` 提取互斥 ID。逐项核对版本范围再提交。

Drafts, installed checks and previews use the same defaults of Lua and API 1. Drafts import required IDs from `[dependencies]` and incompatible IDs from `[conflicts]`. Check version constraints before submitting.

## 用本机报告复核差异 / Reviewing an F1 capture

先按 [本机版本对照](README.md#对照本机版本--preview-local-changes) 运行 `--snapshot ... --mods <id> --all`。报告包含本机模组列表，包括未启用的模块。请将原始报告和预览输出留在本机。

1. 先核对版本、加载顺序和批次状态。之前成功的批次可能仍然有效。`notes_incomplete` 表示记录不完整。`host_only` 中的预留缺少对应的登记命名空间。
2. 仅将 `main` 相对偏移与登记表对照。`other_sites` 统计其他地址。`scopes` 反映显式 SDK 过滤器，`manual_review` 保留旧登记中的写入目标、作用范围和条件供人工核实。多次注册同一入口时分别计数。
3. 复查 `not_seen`、虚表、直接写入、ARC 内成员及未导出的内容类型。根据源码或目标版本的实测证据修改登记，再运行原有检查。只做预览时无需改变任何登记。

Check load order, accepted batches and incomplete notes before editing. The preview compares main-relative sites, explicit SDK filters, supported content IDs and logical motion banks. Review write targets, conditional hooks, ownership and unobserved entries against the actual release. A host reservation alone cannot prove successful game registration. Do not commit captures or preview output.

## F1 报告草稿 / Draft from a capture

从已加载模块生成独立草稿。已登记模块沿用原负责人和分组，新模块请明确提供两者。另选 `--installed` 可加入与快照身份匹配的相对资源文件名。

```sh
python tools/register.py --snapshot compatibility.json --id rise-ls --out ../ls-review
python tools/register.py --snapshot compatibility.json --id example --group team --owner your-login --out ../example-review
```

检查 `review.json`、`mods/<id>/mod.json` 和 `mods/<id>/hooks.csv`。保留的旧条目未必适用于本次版本。优先复核版本变化、未见条目、手工写入与过滤范围、失败批次、预留编号和资源归属。再按常规登记流程更新两个元数据文件及两份报告。请勿提交原始快照或本地复核记录。

Use a new output directory. Existing owners and groups are preserved. New modules require both flags. An optional matching `--installed` root adds relative resource names. Review the proposed files alongside `review.json`, especially version drift, unobserved hooks, manual annotations and partial batches. Submit only reviewed metadata and regenerated reports. Keep captures and local review files private. [详细说明 / Details](docs/runtime.md)

## 两个文件 / Two files

### mod.json

参考 [弓箭](mods/4002-Rise-Bow/mod.json)、[大锤](mods/rise-hammer/mod.json) 和 [蛮颚龙](mods/anjanath-lab/mod.json)。

| 字段 / Field | 约定 / Meaning |
|---|---|
| `schema` | 1 |
| `id, name, version, owner` | 保留 mod.ini 中 ID、版本的大小写。负责人不明时写团队待认领，不猜个人身份。Use the actual module identity. |
| `group, kind, game, api` | team 或 rm-api。native、lua 或 wasm。游戏版本字符串及 API 整数。 |
| `abi, exports` | 可选的 Native [最低, 最高]，无上限用 null。必需的独立导出名列表。Only declare mandatory exports. |
| `windows_native` | 可选。具有相同版本和占用的 WASM 移植模块可另登记 Windows x64 DLL 文件名 `entry`、固定 `abi` 整数和必需的 `exports`。见[凍王龍](mods/mhfz-em150/mod.json)。读取安装清单时两个 DLL 入口和 ABI 上下限必须分别相符。没有清单时保留 WASM 身份。 |
| `unified_wasm` | 可选。见[边境六项任务](mods/mhfz-em140/mod.json)。填写合并版的 `name`、独立 `version`、单个 `entry`、`components`（含自身的原运行 ID 和版本映射）及 `conflicts`（覆盖其余组件）。仅适用于同一负责人、同一游戏与 API、无额外挂钩或依赖的 WASM 移植组件。沿用各自的原始登记。Use `--installed` to check the combined release and its exact entry and conflict declarations. |
| `requires, conflicts` | 必需和互斥模块 ID 列表，按精确 ID 判断。版本范围和可选依赖另用 RM-Tools。 |
| `claims` | 自有编号列表。例 `{"type":"item","first":3180,"last":3187}`，末端包含在内。单项可省略 last。引用别人的编号不作占用。类型见 [registry.py](tools/registry.py) 的 KINDS。装备低编号按 `equipment:7` 等类别区分，256 以上含 256 统一使用 equipment。 |
| `original_tables` | 依赖原始长度的表名列表。使用前需核实确实拒绝额外行。 |
| `files, archives` | 资源路径列表，推荐 romfs/nativeNX 开头。archives 将已登记的 ARC 路径映射到实际改动的内部条目。大小写和斜杠归一。不要把整包全量条目当作已修改。 |
| `motion_banks` | 独立 LMT 路径列表。不把运行时临时分配的物理槽当作永久占用。 |
| `port` | 已在 Monster-Ports 预留时填相同模块 ID，自动引入其所有权。不要再次声明相同编号。 |
| `evidence, notes` | evidence 的 hooks、resources、content 各写依据和边界。notes 是可选说明列表。 |

### hooks.csv

以 [弓箭注册表](mods/4002-Rise-Bow/hooks.csv) 为例。每行一项，保留同址不同阶段和优先级。所有地址为 GU 1.4.0 相对 main 的十六进制偏移，不能填 Windows 进程地址。

```csv
offset,kind,phase,priority,size,writes,scope,disabled_by
0x53a0f8,hook,around,10,4,r1|r2,,
```

- `kind` 可取 hook、insn、patch、vtable。入口和指令宽度 4，补丁与虚表填实际字节数。`phase` 使用 before、around、after、replace 或 exclusive。两个 REPLACE 冲突，独占范围与其他入口交叠也会拦截。
- `writes` 用竖线分隔确实改写的 r0 到 r3、result、浮点寄存器或栈偏移。留空表示未知或只读。优先级不等于所有权。
- `scope` 只在代码确实过滤时填 `species:257` 或 `style:59271:r0`。相同角色入参的不同风格可分流。不同物种只对 before/after 降为分范围提示。`disabled_by` 仅登记已证实取消该入口的配置值。
- `hook_audit` 的原始 CSV 中，patch 行 priority 列实际是长度。导入器转换为 size，并检查 guest 地址基址。未装载、被抑制的模块可能没有登记，需另采单独正常加载时的表。

Use hexadecimal GU main-relative offsets. Preserve phase, priority and patch width. Annotate proven writes and filter scopes only. An address alone is insufficient evidence. Capture successful registration separately if load order can suppress a module.

## 互斥登记 / Registering mutually exclusive pairs

1. 至少一方的 `mod.json` 需在 `conflicts` 中指明另一方。仅添加声明仍会触发普通阻断。
2. 对确实不能同开的两个版本，在 [exclusive.json](conflicts/exclusive.json) 中增加一条记录。`versions` 必须精确列出双方 ID 和版本，`evidence` 写复现依据或明确的静态重叠，`action` 写用户应如何选择。每对只列一次，升级后须重新复核。不可用该表处理只需调整顺序或已有共存补丁的组合。
3. 全库扫描将这一对的明细单列。各自与其他模块的冲突、单个模块的错误、强制依赖同时引入互斥双方的情况仍会阻断。PR 检查会拦截将两个已有登记改为互斥的操作，交由维护者复核。不得将冲突逐条追加到 `known.json` 来绕过检查。
4. 生成两份报告，分别检查单开、两种同开顺序和 `# off:` 停用。预览中的 `catalog_exclusions` 来自登记表，独立于宿主实际观测的 `events`。

Declare the other ID in at least one module's `conflicts`. A declaration alone still blocks CI. For a reviewed pair that must never run together, add one entry to `conflicts/exclusive.json` with both exact IDs and versions in `versions`, supporting `evidence` and an actionable `action`. Reassess each update. The PR guard flags exclusions between existing registrations. Single-module failures, other pairs and dependency chains requiring both alternatives remain blocking. Regenerate both reports and test each module alone, both orders together and disabled entries. Preview warnings in `catalog_exclusions` are separate from observed host events.

## Monster-Ports

```sh
python tools/ports.py ../MHGUXX-Monster-Ports
python tools/ports.py ../MHGUXX-Monster-Ports --update
python tools/compat.py --ci --report REPORT.md
```

移植仓库负责原始登记。先合入兼容库工具，再启用移植库的联动检查。移植 PR 用同一版兼容库对比目标分支和候选登记，新增阻断会失败，既有问题留在报告。可在兼容库本地运行以下命令。省略 `--base` 时比较已审快照。

Monster-Ports owns the declarations. Land the compatibility tools before enabling the upstream check. Each port PR compares its base and candidate against the same compatibility revision. Only new blockers fail the delta check. Omit `--base` to compare with the reviewed snapshot.

```sh
python tools/ports_diff.py ../MHGUXX-Monster-Ports --base ../ports-base
python tools/compat.py --patched --report PATCHED.md
```

边境六项任务的交付早于移植库同步。[补充清单](catalog/port-supplements.json)按运行模块记录五份旧登记的物品号和报酬等级差异，`null` 表示新增凍王龍。仅当旧登记精确匹配且本库源码、负责人和既有快照一致时，检查器才采用[已交付的登记](docs/fz-monters/README.md)。看到 `SUPPLEMENT` 时，请核对来源。移植库合入后移除匹配的补充项并复查。请勿用此清单预留开发中的内容。

The [supplements](catalog/port-supplements.json) cover the six released FZ hunts awaiting upstream sync. Each entry identifies an exact predecessor or a new port. Review each `SUPPLEMENT` line and remove the entry once the matching upstream declaration lands. Keep development plans in `reservations/`.

[同步工作流](.github/workflows/ports-sync.yml)每六小时检查公开 main，也可手动运行。仅有登记差异时生成快照与两份报告的补丁。配置本仓库专用 Actions secret `PORTS_SYNC_TOKEN`（仅本仓库 Contents、Pull requests 读写）后会按来源提交创建 PR，交由维护者审核。未配置时在运行页面取补丁。同步不执行移植库代码，不自动合并，不修改人工登记。合并前确认来源仍是最新登记，关闭过期提案。新版本由维护者另行核对正式清单。

The [sync job](.github/workflows/ports-sync.yml) reads public main every six hours or on manual dispatch. It generates a patch for the snapshot and both reports on drift. Set the Actions secret `PORTS_SYNC_TOKEN` with Contents and Pull requests read/write on this repository only to open a PR per source revision. Without it, review the workflow artifact. No port code runs in this job. Review current upstream ownership and close superseded proposals. Releases require separate manual review. No auto-merge.

`team.py list ID` 展示各成员状态和任务地图。退役编号及路径保留，运行检查排除已退役内容。眠鸟主登记退役后，仍在用的同模块成员保留地图 78 和附加路径。司银龙两形态始终一起安装和启停。跨模块自制地图按基础编号解析，缺少启用的提供者时阻断。实际安装文件和 ARC 内容仍需移植库 `check --mods` 及实测。

Use `team.py list ID` for member states and quest maps. Planning retains retired IDs and paths. Runtime checks omit retired content but keep shared maps while siblings remain active. The Hypnocatrice trio shares map 78. Both Harudomerugu forms ship and toggle together. External custom maps require an enabled provider. Verify actual resources with upstream `check --mods` and in-game tests.

## PR 和复核 / Pull requests

正式登记变化时提交 mod.json、hooks.csv、更新后的 REPORT.md 和 PATCHED.md，以及必要的测试。解决阻断后同步移除失效记录。`conflicts/known.json` 逐条绑定规则、模块 ID、版本、目标范围，必须有证据和处置办法。已知冲突在普通检查中仍然失败。PR 删除旧登记或自行增加豁免时，基线检查会要求维护者处理。复核项应附两种加载顺序、对照输入、回调或实际效果和退出结果，注明未测平台。

For release changes submit the two metadata files, both regenerated reports and relevant tests. Known findings are version-specific. The PR guard flags dropped IDs and new acknowledgements. Report both load orders, observed behavior, shutdown and untested platforms. Removing an acknowledgement requires the corresponding conflict to be resolved.

## 补丁报告 / Overlay report

更新登记后同时运行 `python tools/compat.py --patched --report PATCHED.md`。补丁按明确的版本和资源位置匹配。修改相关版本、号段或动作时，先复测并调整生成器与测试。CI 会同时检查原包和补丁两份报告。

Regenerate PATCHED.md with the command above. Recheck the local builder and regression tests whenever a supported version, ID range or animation changes. CI verifies both reports.

<a id="retirement"></a>
## 退役申请 / Retirement

1. 由目标分支登记的 owner 用自己的 GitHub 账号发起 PR，说明停止交付的版本、原因与旧包影响。先开草稿取得 PR 编号。维护者可协助更新该分支。
2. 把 mods/ID 原样移到 retired/ID，新增 retirement.json，填写 id、version、owner、pr（整数）和 reason。将目标分支 conflicts/exclusive.json 和 conflicts/known.json 中直接涉及该 ID 的记录按原顺序分别保存为 exclusive.json 与 known.json，无记录时写空数组。见[示例](retired/dianshu-rm/)。
3. 仅从现行清单移除相关声明。检查源码、依赖、预留、补丁、旧用户警告并重建两份报告。无法单独退役的关联项先协调。退役档案只读，原模块 ID 保留，不自动重新分配。
4. CI 核对 PR 发起人、基线归属、版本、档案和无关冲突。维护者复核旧版证据与回退方案后，按 [团队合并规则](docs/team.md#review) 合并。退役不表示旧版可安全混装。恢复需另行审查，不能直接删除档案。

The registered owner opens a draft PR describing the reason, version and impact on old installations. Move mods/ID intact to retired/ID. Add retirement.json with id, version, owner, integer pr and reason. Preserve matching rows from the base branch in exclusive.json and known.json in original order, using empty arrays where appropriate. See the [example](retired/dianshu-rm/).

Remove only affected active declarations. Review source links, dependents, reservations, overlays and player warnings. Regenerate both reports. CI verifies the PR author, base ownership, version and evidence. Review historical risks and rollback, then follow the [team merge rules](docs/team.md#review). Archives remain read-only and IDs reserved. Restoration requires separate review. Older builds retain their original conflicts.
