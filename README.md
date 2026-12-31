# MHGUXX Mod Compatibility · 团队开发与兼容登记

[![Compatibility](https://github.com/MHRelink/MHGUXX-Mod-Compatibility/actions/workflows/compatibility.yml/badge.svg)](https://github.com/MHRelink/MHGUXX-Mod-Compatibility/actions/workflows/compatibility.yml)

**[三组修复 / Fixes](docs/fixes.md) · [补丁后 / Patched](PATCHED.md) · [原包 / Base](REPORT.md) · [登记与修改 / Contributing](CONTRIBUTING.md) · [证据和限制 / Evidence](docs/evidence.md) · [自动检查 / Actions](https://github.com/MHRelink/MHGUXX-Mod-Compatibility/actions)**

这是 MHRelink 团队共同开发 Relink Runtime MOD 和检查兼容性的公开仓库。团队成员可以预留编号、共享经授权的源码、修改其他成员的项目并提交 PR。玩家请按正式版本查看[登记表](REPORT.md)。崛起太刀请用 3.8。`frontier-five` 2.0.0 已内置独立大锤动作库，无需再生成锤补丁。蛮颚龙与秘传珠组合仍需[道具补丁](docs/fixes.md)。

**蛮颚龙 1.1.0 与秘传珠 0.9.21 未打补丁时请勿同开。补丁请用新测试角色，遇道具表错误时退出且不要保存。**

This public repository supports team development, reservations, authorized source sharing and cross-author PRs. See the [release inventory](REPORT.md) for in-house and RM-API versions. Use Rise LS 3.8. Frontier 2.0.0 already isolates its hammer motions. See the [item overlay](docs/fixes.md) for Anjanath and gu-levels.

**Do not combine unpatched Anjanath 1.1.0 and gu-levels 0.9.21. Use a fresh test character for the overlay. If the stock item table warning appears, exit without saving.**

## 团队开发 / Team development

**[团队源码目录和构建说明 / Team sources and build guides](sources/README.md)** · [开发前预留 / Plan a reservation](docs/team.md#reserve)

| 我要做什么 / Task | 入口 / Start here |
|---|---|
| 查已有项目、源码和构建方法 / Find code and build guides | [源码目录 / Sources](sources/) · `python tools/team.py list anjanath-lab` |
| 开工前查重、申请编号、Hook 和资源位置 / Check and reserve IDs, hooks and paths | [预留 / Reservations](reservations/) · [操作示例 / Examples](docs/team.md#reserve) |
| 上传授权源码或关联外部仓库 / Add code or a repository link | [源码登记 / Register sources](docs/team.md#source) · [公共代码 / Shared libraries](shared/) |
| 共同修复、复核和交付 / Collaborate and release | [团队流程 / Workflow](docs/team.md#review) · [AI 协作说明 / Agent guide](AGENTS.md) |

在仓库根目录运行 `python tools/team.py list` 查看所有项目，`python tools/team.py check` 检查预留和源码登记。开发预留在合入 `main` 后对团队生效。正式兼容报告只统计已交付的版本。私有源码留在原仓库，访问权限由原仓库管理。

From the repository root run `python tools/team.py list` to browse projects or `python tools/team.py check` to check proposals and source records. Reservations take effect on merge to `main`. Player reports use released versions only. Private projects retain their own access controls.

## 查自己的组合 / Check a selection

使用 Python 3.10 或更高版本，无第三方依赖。在仓库根目录运行。命令只读检查，除非明确指定报告路径。Use Python 3.10+ from the repository root. No pip packages or game launch are required.

```sh
python tools/compat.py --mods rise-ls 4200-HS-Blade
python tools/compat.py --mods rise-hammer frontier-five --all
python tools/compat.py --patched --mods rise-hammer frontier-five --all
python tools/compat.py --installed "D:/Relink/runtime_mods"
python tools/compat.py --mods rise-sa rise-db cb-combat --json
```

- `--patched` 模拟道具补丁并核对已内置的锤动作库。配合 `--installed` 可检查实际安装声明和锤资源。With --installed, --patched checks installed overlay declarations and the integrated hammer bank. Without a folder it uses registry metadata.
- `--installed` 检查指定目录的 `enabled.txt`、自动启用的未列目录和清单版本。`# off: id` 停用优先。`--enabled` 可以指定另外的顺序文件。若只有一份文本，无法发现未列模块。`--mods` 则按指定 ID 检查登记的版本。
- `--set` 只模拟已登记的配置条件。不会修改用户配置。
- 默认比较全部登记、GU 1.4.0、API 1、Native ABI 17。可传 `--game`、`--api`、`--abi` 和 `--exports`（每行一个宿主导出）。只有已申报的接口能被检查。`--ports` 可直接读取 Monster-Ports 工作树。
- `--all` 展开复核地址和优先级，`--json` 提供完整机器可读结果。`--report PATH.md` 输出 Markdown 摘要。

`--installed` checks actual manifests, including unlisted drop-ins, and honors disabled entries. With a standalone `--enabled` file only listed IDs can be evaluated. `--mods` uses catalog versions. Settings simulate documented conditions without editing your files. Provide a host export list with `--exports` to check declared symbols.

Relink 自动发现以 `_`、`-` 开头的模块。以 `.` 开头的目录及 `shared` 需在启用文件里列出。指定短横线开头的 ID 可写 `--mods=-example --mods qtan`。清单省略 `kind` 或 `api` 时分别使用 `lua` 和 `1`。未知的已启用 ID 会让普通检查返回 2。

IDs starting with `_` or `-` are discovered automatically. Dot-prefixed directories and `shared` need explicit entries. Use `--mods=-example --mods qtan` for a leading dash. Omitted fields default to Lua and API 1. Unknown enabled IDs fail the regular check with exit 2.

## 互斥组合 / Mutually exclusive pairs

**司银龙 0.6.1 与 gu-levels 0.9.21 暂时二选一。** 司银龙新增道具，秘传珠要求原版道具表。此项为静态判定，未在游戏内复现，蛮颚龙补丁未验证该组合。

**Enable either Harudomerugu 0.6.1 or gu-levels 0.9.21.** The former adds items while the latter requires the stock table. This precaution comes from declarations. Neither gameplay nor the Anjanath overlay has been verified for this pair.

**旧版秘传珠兼容版用户**　[退役档案](retired/dianshu-rm/retirement.json)保留了 3.1.0 的登记与[两组互斥证据](retired/dianshu-rm/exclusive.json)。旧包仍不可与蛮颚龙 1.1.0 或 gu-levels 0.9.21 同开。退役模块不再参与现行报告。见[退役流程](CONTRIBUTING.md#retirement)。

**Older installations**　The [archive](retired/dianshu-rm/retirement.json) preserves the [two exclusions](retired/dianshu-rm/exclusive.json). Keep dianshu-rm 3.1.0 disabled alongside Anjanath 1.1.0 or gu-levels 0.9.21. Retired modules are outside current reports. See [retirement](CONTRIBUTING.md#retirement).

全库报告将[已核准的互斥组合](conflicts/exclusive.json)单列，`--json` 的 `exclusive_pairs[].findings` 保留每条记录。实际检查请用 `--installed`、`--enabled` 或 `--mods`。同开互斥模块会返回 1，调整加载顺序或加上 `--patched` 都不会解除互斥。停用时请在 Relink 中关闭模块或写入 `# off: id`，仅从列表删去普通目录的名称仍会自动启用。

Catalog reports list approved exclusions separately and retain all details in `exclusive_pairs[].findings`. Check the active combination with `--installed`, `--enabled` or `--mods`. Selecting both modules returns 1 even with overlays or reversed load order. Disable one in Relink or use `# off: id`. Removing a normal directory name from the order file still allows automatic discovery.

| 退出码 / Exit | 普通检查 / Normal | 团队 CI / CI mode |
|---|---|---|
| 0 | 未命中阻断项，仍须看复核项 / No registered blocker | 无新增阻断，已知项仍展示 / No new blockers |
| 1 | 存在阻断项 / Blocker found | 新增未登记的阻断 / New blocker |
| 2 | 清单、选择或版本不符 / Invalid input or version mismatch | 登记无效、旧豁免或报告过期 / Invalid registry, stale record or report |

**CI 通过不代表所有 MOD 可以同时启用。** 同地址、同 ARC 未必相互覆盖，静态检查也无法看见所有运行时写入。请结合版本、实际启用配置与[验证记录](docs/evidence.md)判断。

A passing workflow does not certify arbitrary combinations. Shared addresses and archives need review. The registry cannot see undeclared runtime behavior. Always check the evidence for the exact versions involved.

## 运行时诊断 / Runtime diagnostics

使用支持 [Relink 报告 v1](https://github.com/MHRelink/MHGUXX-Relink/pull/80) 的版本，在 F1 → 模组 → 运行时模组导出 `compatibility.json`。进入任务并触发要检查的动作后再导出。每次导出会替换上一份文件。下面的命令在本仓库根目录运行，示例路径请换成本机的报告位置。

```sh
python tools/compat.py --diagnose runtime_mods/compatibility.json
python tools/compat.py --diagnose runtime_mods/compatibility.json --mods gu-levels --report diagnosis.md
python tools/compat.py --compare-orders first.json second.json --mods anjanath-lab gu-levels --json
python tools/register.py --snapshot runtime_mods/compatibility.json --id rise-ls --out ../rise-ls-draft
```

- `--diagnose` 同时查看宿主事件、加载和内容批次、登记规则及互斥组合。筛选单个模块时保留关联方。SDK 预留与 GU 已接受内容分别统计。
- `--compare-orders` 用两次启动的真实加载顺序、注册记录和冲突事件做对照。报告中没有顺序的失败模块仍会显示。请在改变顺序前另存第一份报告。
- 上述两个检查命令遇到明确阻断时返回 1，输入或输出错误返回 2，其他情况返回 0。高风险、待复核和登记差异仍需处理。草稿只写入指定的新目录，不会更新正式登记。

Export a local v1 capture from F1 after reproducing the issue. Save the first file before restarting in the opposite order. `--diagnose` combines runtime evidence and catalog rules. `--compare-orders` compares both sessions. Both exit 1 on a blocker, 2 on invalid input or output errors, and 0 otherwise. Review remaining risks even on exit 0. Drafts go into a new directory for manual review. [说明与示例 / Guide and examples](docs/runtime.md)

## 对照本机版本 / Preview local changes

当安装的版本与登记库不一致时，可以先查看差异。使用提供导出功能的 Relink，在 F1 → 模组 → 运行时模组选择 **导出模组兼容性报告**。复现问题后再导出一次，能看到本次运行中已发生的诊断事件。报告存放在当前运行时模组目录下的 `compatibility.json`。没有该菜单时仍能用最后一条命令核对本地清单和相对文件名。

```sh
python tools/compat.py --snapshot runtime_mods/compatibility.json --all
python tools/compat.py --snapshot runtime_mods/compatibility.json --mods rise-db --json
python tools/compat.py --snapshot runtime_mods/compatibility.json --installed runtime_mods
python tools/compat.py --diff-installed runtime_mods
```

- `--snapshot` 读取 v1 报告。`added` 列出登记外的条目，`not_seen` 表示本次未观察到。延迟注册、配置、加载失败都会影响结果。`events` 来自本次运行，`overlaps` 比较涉及所选模块的可见条目。`reservations` 单列 SDK 预留，`claims` 仅对照 GU 可记录的已接受编号。同址共享和主动截断都可能符合设计。
- 搭配 `--installed` 可补充已加载模块的 `romfs` 文件名。ID、版本、类型、游戏或 API 不一致时停止比较，避免混用两次安装。`--diff-installed` 单独使用时按 `enabled.txt` 选择模块，只比较清单和文件名。两种预览都可用 `--mods` 指定模块。
- 预览只输出到终端，退出码 0 表示完成预览，2 表示输入有误。它不判断兼容性，也不会生成补丁、更新登记或上传数据。原有 `--installed` 版本检查、`--patched` 和 CI 行为保持不变。

Use `--snapshot` with a Relink v1 F1 export to compare actual registrations against the catalog. An optional matching `--installed` directory adds relative resource names. Use `--diff-installed` alone for an offline manifest and file comparison. Both previews write only to stdout. Exit 0 means the preview completed, with no compatibility verdict. Treat missing rows as unobserved. Runtime events and possible overlaps are listed separately. Keep captures private and submit only [reviewed metadata](CONTRIBUTING.md).

## 协作方式 / Related projects

- [MHGUXX-Relink](https://github.com/MHRelink/MHGUXX-Relink) 提供宿主和运行时接口。风格路由见 [PR #77](https://github.com/MHRelink/MHGUXX-Relink/pull/77)。接入前先确认目标宿主提供了接口。
- [MHGUXX-Monster-Ports](https://github.com/MHRelink/MHGUXX-Monster-Ports) 继续管理移植项目的物种、任务、武器和风格预留。检查器通过[派生快照](catalog/monster-ports.json)复用这些登记。[联动检查](CONTRIBUTING.md#monster-ports)按运行模块合并物种、跟踪退役和任务地图，定期生成同步提案。
- [MHGUXX-RM-Tools](https://github.com/MHRelink/MHGUXX-RM-Tools) 用于模组制作和依赖检查。本库提供 JSON 输出，本次未修改 Workbench 或游戏。

Relink owns runtime APIs. Monster-Ports remains authoritative for port reservations. [Cross-repository checks](CONTRIBUTING.md#monster-ports) track runtime ownership, retirement and quest maps. This repository consumes a metadata projection and exposes JSON for tooling. Workbench integration is separate.
