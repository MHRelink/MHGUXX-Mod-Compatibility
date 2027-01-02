# 团队开发 / Team development

[AI 登记提示词 / AI prompt](ai-registration.md#prompt) · [从登记到 PR / Registration workflow](ai-registration.md)

使用 Python 3.10+ 标准库，在仓库根目录执行。所有命令默认只操作本地。提交前检查 Git 差异。示例中的模块名、编号、作者和授权说明请换成实际值。

Run these commands from the repository root with Python 3.10+ and its standard library. They operate locally. Review the Git diff before submission. Replace the example IDs, authors and permission statements with real values.

```sh
python tools/team.py plan rise-db
python tools/team.py list
python tools/team.py list anjanath-lab --json
```

`plan ID` 只读检查当前工作树，新 ID 也可用。加 `--json` 供 AI 读取。查看正式版、增量预留、移植归属、源码和构建入口。公共库列出直接使用者。详见[结果说明](ai-registration.md#plan)。

`plan ID` reads this checkout, even for a new ID. Use `--json` for automation. Review releases, plans, ports, source and build locations, or direct consumers for a shared library.

`list` 按运行模块 ID 列出正式登记、Monster-Ports 快照和开发计划。`reserved` 表示仅来自快照。指定 ID 后可查看源码及构建入口、占用范围、Hook、依赖和开发增量。未收录源码的旧登记仍可用。项目入口可能跟随开发分支，核对发布版本请看 [REPORT.md](../REPORT.md)。

`list` groups releases, Monster-Ports records and plans by runtime ID. `reserved` denotes a snapshot-only record. Select an ID for source and build locations, ownership, hooks, dependencies and planned additions. Legacy registrations without sources remain valid. A source pointer can follow ongoing work. See [REPORT.md](../REPORT.md) for releases.

<a id="reserve"></a>
## 1. 开工前预留 / Reserve before development

先从最新 `main` 建分支。检查新任务需要的编号、Hook 和 ARC 条目。命令可分次试查，确认后把全部占用合在一次申请里。

Branch from current `main`. Preview the IDs, hooks and ARC members you need. Combine the intended claims in one request.

```sh
python tools/team.py reserve new-quest --owner your-login --purpose "Forest quest" --claim quest:12000900 --hook "0x100,hook,before" --arc "arc/example.arc#quest/data" --dry-run
python tools/team.py reserve new-quest --owner your-login --purpose "Forest quest" --claim quest:12000900 --hook "0x100,hook,before" --arc "arc/example.arc#quest/data"
python tools/team.py check
```

第二条创建 [`reservations/new-quest.json`](../reservations/) 并拒绝覆盖。提交这个文件，合并后团队才能看到有效预留。一个运行模块一份计划。后续编辑原文件并再次检查。已有 MOD 更新只写新增占用，工具同时保留正式版占用。其他人先合入的预留优先，更新分支并重新检查。

The second command creates `reservations/new-quest.json` without overwriting existing work. Submit it for review. A reservation becomes effective when merged. Edit that file for changes. For updates declare additions only. Existing release ownership remains active. Update your branch and recheck against earlier merges.

| 可重复参数 / Repeatable option | 写法和含义 / Format and meaning |
|---|---|
| `--claim` | `item:60000-60003`、`equipment:7:42`。区间含两端。类型与正式登记一致。Inclusive ranges use release namespaces. |
| `--hook` | `"0x100,hook,before,0,4,r1|r2"`。顺序同 [hooks.csv](../CONTRIBUTING.md#hookscsv)。前三列必填，默认优先级 0、长度 4。First three fields required. Priority defaults to 0 and size to 4. |
| `--file` | `romfs/nativeNX/example/data.bin`。填资源路径，不上传资源。Declare only the resource path. |
| `--arc` | `"arc/example.arc#folder/member"`。自动加入文件列表。Adds the archive to the file list automatically. |
| `--bank` | `player/mot/example.lmt`。逻辑动作资源。Logical motion bank. |

例如试查 `--claim item:3180-3187` 会列出现有占用方。预留会对照正式登记、[Monster-Ports 快照](../catalog/monster-ports.json)和其他计划。重复占号、独占范围重叠、同写入目标、同散文件或同 ARC 条目会阻断。共用地址和可能共用的 ARC 需要复核。`stock-table` 表示某个已登记 MOD 需要原表长度，空闲编号可先预留，正式登记依然受原阻断规则约束。

Try `--claim item:3180-3187` to see current owners. Checks compare releases, the Monster-Ports snapshot and other plans. Duplicate IDs, overlapping exclusive ranges, conflicting writes, loose files or ARC members block creation. Review shared hook sites and archives. A `stock-table` warning allows planning a free ID but still blocks release registration under the existing rules.

移植项目先在 [Monster-Ports](https://github.com/MHRelink/MHGUXX-Monster-Ports) 预留物种、任务、武器或风格，按[同步说明](../CONTRIBUTING.md#monster-ports)更新快照。只为额外占用提交计划，共用运行模块时用实际运行 ID。重复登记和未合并分支之间的冲突无法通过跨仓实时锁定来避免。

Reserve port-owned species, quests, weapons and styles in Monster-Ports and [sync the snapshot](../CONTRIBUTING.md#monster-ports). Plan only additions under the actual runtime ID. Snapshots cannot detect unpublished changes in other repositories or branches.

<a id="source"></a>
## 2. 共享源码 / Share code

首次创建时给以下任一 `source` 命令附加 `--dry-run --json`，先预览目标、公开字段和文件清单。确认后去掉 `--dry-run` 创建。已有项目按文件比对，在原处更新。

Append `--dry-run --json` to any creation command below to preview its destination, public metadata and files. Omit `--dry-run` to create locally. Edit existing projects in place.

### 接收公开源码 / Import authorized code

先完成预留或正式登记。把允许公开和共同修改的文件整理在单独目录。放入源文件、相对路径的构建说明或脚本、必要依赖清单及授权声明。构建说明应列出工具链、SDK、双端命令、本地输入和测试入口。`--author` 可重复使用，`--permission` 填公开可核查的授权依据，保留原有许可声明。

Register or reserve the module first. Prepare a separate directory containing only approved source, build instructions or scripts, dependency manifests and applicable notices. Document the toolchain, SDK, Windows and Android build commands, local inputs and tests. Repeat `--author` for each author and give the actual basis for publication and team edits in `--permission`. Preserve license notices.

```sh
python tools/team.py source new-quest --from ../reviewed-quest --entry src/main.lua --build BUILD.md --author your-login --permission "Author approval recorded in NOTICE"
python tools/team.py check
```

工具先检查整个指定目录，通过后才在 `sources/new-quest/` 建立项目及 `source.json`，不会自动提交。只接收支持的 UTF-8 文本文件，详见 [sources.py](../tools/sources.py)。请在公开前逐项复核内容和授权。禁止上传游戏文件、原版转储、反编译源码、存档、密钥、个人路径、原始日志、运行快照、编译产物或安装包。仅靠文件检查无法判断来源和授权。

The tool checks the selected tree before creating `sources/new-quest/` and `source.json`. It does not commit. See [sources.py](../tools/sources.py) for supported UTF-8 files. Review the contents and rights before publishing. Exclude game data, dumps, decompiled source, saves, keys, local paths, raw logs, runtime captures, binaries and packages. Automated checks cannot establish provenance or permission.

### 保留原仓库 / Link the authoritative repository

```sh
python tools/team.py source new-quest --repo example/team-mods --ref main --visibility private --entry quests/forest/src/main.lua --build quests/forest/BUILD.md
```

这是上面导入命令的另一种选择。外部项目只存 `source.json`。使用 `public` 或 `private`，`--ref` 默认 `main`，也可填标签或提交。仓库名、引用和相对路径将公开，只填写获准披露的信息。工具不会拉取仓库、验证访问权或执行构建。维护者在原仓库修改源码，再将相关 PR 和兼容性变化关联到这里。

Use this instead of importing a second copy. External projects contain only `source.json`. Choose `public` or `private`. The default ref is `main`. Tags and commits also work. Only disclose approved repository names, refs and paths. The tool never fetches code, checks remote access or runs builds. Edit upstream and link the PR to the relevant compatibility changes here.

### 复用公共代码 / Share a library

```sh
python tools/team.py source quest-utils --shared --from ../reviewed-utils --entry src/lib.rs --build BUILD.md --author your-login --permission "Author approval recorded in NOTICE"
```

公共库放在 `shared/quest-utils/`，也可登记外部入口。创建使用者时加 `--uses quest-utils`，已有项目在 `source.json` 中添加 `"uses": ["quest-utils"]`。只登记模块直接使用的库。CI 会检查引用是否存在并列出改动关联的模块。编译时按项目构建说明引入依赖。

The library lives under `shared/quest-utils/` or can point upstream. Declare direct consumers with `--uses quest-utils` or edit their `source.json` to include `"uses": ["quest-utils"]`. CI validates references and lists affected modules. Follow each project's build guide to include its dependencies.

<a id="review"></a>
## 3. 共同维护和交付 / Collaborate and release

1. 任一有写权限的成员可在分支里编辑已共享源码。`owner` 是联系负责人。保留原作者署名和授权，不要求原作者本人提交。使用外部入口时遵循原仓库权限。
2. 在 PR 写明受影响模块、调整前后的写入与占用、旧配置兼容性和验证结果。源码行为变更时更新开发预留。只有正式交付时才按[登记说明](../CONTRIBUTING.md)更新 `mods/<id>/` 和两份报告，并在同一 PR 删除已转正的预留，保留尚在开发的部分。取消计划时同步处理仅由该预留关联的源码，防止失去归属。
3. `python tools/team.py check` 返回 0 表示无预留阻断，1 表示冲突，2 表示输入或登记错误。`--json` 便于工具读取。PR 自动检查还会列出改动源码涉及的模块和没有同步改动登记的模块，请在评审中说明原因。检查基于申报数据，无法推断源码中的全部写入。
4. 在隔离环境验证相关组合，涉及顺序时测试两个方向，记录实测、仅编译及未测项。合并到 `main` 前，需将 PR 分支更新到最新的 `main`，并通过 `registry` 检查。无需另一名成员批准。发现旧冲突或互斥基线变化时保留原有复核规则。

1. Anyone with write access may edit shared code on a branch. Keep original attribution and authorization. `owner` is the contact. External repositories retain their own permissions.
2. Explain affected modules, changed writes and ownership, configuration compatibility and verification in the PR. Update plans during development. On release update [metadata and both reports](../CONTRIBUTING.md) and remove fulfilled reservations in the same PR. Keep outstanding claims. On cancellation also handle sources linked solely to the canceled plan.
3. `python tools/team.py check` returns 0 for no planning blockers, 1 for conflicts and 2 for invalid data. Use `--json` for tooling. PR checks list affected modules and unchanged declarations for review. The checker relies on declared behavior and cannot infer all writes from source.
4. Test relevant combinations in isolation and both load orders where applicable. Distinguish runtime tests, builds and gaps. Before merging into `main`, bring the PR branch up to date with `main` and wait for the `registry` check to pass. Approval from another member is not required. Existing baseline review rules still apply.
