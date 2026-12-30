# 登记与修改 / Contributing

## 新增模块 / New modules

一个 Runtime ID 对应一个 `mods/<id>/` 目录。只跟踪每项功能的当前正式交付版本。在有权限的本地工作树里读取已展开的清单。请勿提交游戏文件、资源正文、存档、原始日志、二进制、密钥或私人路径。

Use one directory per runtime ID. Work from authorized local manifests. Commit only the registration metadata. Keep game files, saves, raw logs, binaries and private paths out of Git.

```sh
python tools/register.py "D:/Relink/runtime_mods/example" --group team --owner your-login
python tools/compat.py --ci --report REPORT.md
python -m unittest discover -s tests
python tools/compat.py --ci --check-report
```

`register.py` 只创建新目录，不覆盖已有登记。可加 `--companion DIR`（含 romfs 的配套目录，可重复）和 `--trace PATH.csv`（GU hook_audit 实采表）。草稿自动读取模块 ID、版本、类型、游戏、API、ABI、已知依赖和冲突 ID 以及资源相对路径。请人工核对声明中的版本约束和变体，补齐运行期行为和证据。更新时直接编辑对应文件并重新生成报告。

The draft command never replaces an existing registration. Optional `--companion` and `--trace` add overlay paths and hook_audit rows. Verify the release, dependency semantics and dynamic behavior before submitting. Update existing files in place.

## 用本机报告复核差异 / Reviewing an F1 capture

先按 [本机版本对照](README.md#对照本机版本--preview-local-changes) 运行 `--snapshot ... --mods <id> --all`。报告包含本机模组列表，包括未启用的模块。请将原始报告和预览输出留在本机。

1. 先核对版本、加载顺序和批次状态。之前成功的批次可能仍然有效。`notes_incomplete` 表示记录不完整。`host_only` 中的预留缺少对应的登记命名空间。
2. 仅将 `main` 相对偏移与登记表对照。`other_sites` 统计其他地址。`scopes` 反映显式 SDK 过滤器，`manual_review` 保留旧登记中的写入目标、作用范围和条件供人工核实。多次注册同一入口时分别计数。
3. 复查 `not_seen`、虚表、直接写入、ARC 内成员及未导出的内容类型。根据源码或目标版本的实测证据修改登记，再运行原有检查。只做预览时无需改变任何登记。

Check load order, accepted batches and incomplete notes before editing. The preview compares main-relative sites, explicit SDK filters, supported content IDs and logical motion banks. Review write targets, conditional hooks, ownership and unobserved entries against the actual release. A host reservation alone cannot prove successful game registration. Do not commit captures or preview output.

## 两个文件 / Two files

### mod.json

参考 [弓箭](mods/4002-Rise-Bow/mod.json)、[大锤](mods/rise-hammer/mod.json) 和 [蛮颚龙](mods/anjanath-lab/mod.json)。

| 字段 / Field | 约定 / Meaning |
|---|---|
| `schema` | 1 |
| `id, name, version, owner` | 保留 mod.ini 中 ID、版本的大小写。负责人不明时写团队待认领，不猜个人身份。Use the actual module identity. |
| `group, kind, game, api` | team 或 rm-api。native、lua 或 wasm。游戏版本字符串及 API 整数。 |
| `abi, exports` | 可选的 Native [最低, 最高]，无上限用 null。必需的独立导出名列表。Only declare mandatory exports. |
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

## Monster-Ports

```sh
python tools/ports.py ../MHGUXX-Monster-Ports
python tools/ports.py ../MHGUXX-Monster-Ports --update
python tools/compat.py --ci --report REPORT.md
```

第一个命令比较本地已授权工作树和快照。第二个只在有差异且需要同步时运行。检查 `catalog/monster-ports.json` 的差异后随 PR 提交。共享运行模块的物种按 runtime_module 合并。CI 不持有其他私有库的访问凭据，不会自动拉取另一个私有库。

Compare against a current authorized checkout and review the projection before committing an update. Cross-repository synchronization is explicit. The CI job needs no token for another private repository.

## PR 和复核 / Pull requests

提交 mod.json、hooks.csv、更新后的 REPORT.md 和必要的测试。解决阻断后同步移除失效记录。`conflicts/known.json` 逐条绑定规则、模块 ID、版本、目标范围，必须有证据和处置办法。已知冲突在普通检查中仍然失败。PR 删除旧登记或自行增加豁免时，基线检查会要求维护者处理。复核项应附两种加载顺序、对照输入、回调或实际效果和退出结果，注明未测平台。

Commit the two metadata files, regenerated report and relevant tests. Known findings are version-specific. The PR guard flags dropped IDs and new acknowledgements. Report both load orders, observed behavior, shutdown and untested platforms. Removing an acknowledgement requires the corresponding conflict to be resolved.

## 补丁报告 / Overlay report

更新登记后同时运行 `python tools/compat.py --patched --report PATCHED.md`。补丁按明确的版本和资源位置匹配。修改相关版本、号段或动作时，先复测并调整生成器与测试。CI 会同时检查原包和补丁两份报告。

Regenerate PATCHED.md with the command above. Recheck the local builder and regression tests whenever a supported version, ID range or animation changes. CI verifies both reports.
