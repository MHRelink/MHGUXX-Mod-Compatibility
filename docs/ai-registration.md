# 让 AI 登记 MOD 和关联源码 / Register a MOD and its source with AI

<a id="prompt"></a>
## 给成员的提示词 / Copy into your AI assistant

把下面一段交给能访问项目文件的 AI。填方括号，删去不适用的选项。私有路径只在本地提供。

> 请在 https://github.com/MHRelink/MHGUXX-Mod-Compatibility 按最新 main 的 AGENTS.md 和 docs/ai-registration.md 办理 [开发预留 / 首次正式登记 / 更新正式版 / 只补源码]。项目或展开的模块目录为 [位置]，负责人 [账号]。源码选择 [导入已审目录 / 仅关联 GitHub 仓库和提交 / 仅登记兼容信息]。可公开范围和授权依据为 [说明]。先查已有登记、预留、关联源码和待合并改动，对照实际版本与构建输入。缺少关键证据或公开授权时请指出具体缺口，继续能做的本地检查。请 [仅准备本地改动 / 推送独立分支并提 PR]，不自动合并。回报登记、源码、检查结果和未测项。

Replace brackets and keep local paths private. Give this to an assistant with project access.

> Follow AGENTS.md and docs/ai-registration.md on the latest main of https://github.com/MHRelink/MHGUXX-Mod-Compatibility to [reserve / register a release / update a release / add source only]. Project or unpacked module [location], owner [login]. Source [import reviewed directory / link GitHub repo and revision / metadata only]. Approved scope and permission basis [details]. Check records, plans, source and open changes against the actual build. Identify missing evidence or permissions and continue independent local checks. [Prepare locally / push a separate branch and open a PR]. Do not merge. Report changes, source, checks and test gaps.

<a id="plan"></a>
## 1. 查当前状态 / Inspect current state

AI 从最新 `main` 建独立分支，保留本地改动。读 [AGENTS.md](../AGENTS.md)、[团队指南](team.md) 和 [登记规则](../CONTRIBUTING.md)。在库根目录用 Python 3.10+。以下以虚构的 `forest-demo` 为例，全部示例值按实际情况替换。运行 ID 取自 `mod.ini` 的 `[mod]`，保留大小写。开发中尚无清单时先确认拟用 ID。

Branch from current `main` without disturbing local work. Read the three guides above. Use Python 3.10+ from the repository root. Replace all examples with actual values, including the exact runtime ID from `mod.ini` or the confirmed planned ID.

```sh
python tools/team.py plan forest-demo --json
# 已知模块再查详情 / Existing IDs only
python tools/team.py list forest-demo --json
```

`plan` 只读，查看登记、预留、源码状态及复核建议。新 ID 在 `list` 中可能报 `unknown module`。核对拼写、[退役档案](../retired/)、[Monster-Ports](../CONTRIBUTING.md#monster-ports) 的运行 ID 和[未合并 PR](https://github.com/MHRelink/MHGUXX-Mod-Compatibility/pulls)，再查相关模块实际源码。退役 ID 保留，移植库已占的编号沿用快照。查不到源码时标明未核实项。

Use the read-only `plan` for registration, reservations, source status and suggested checks. For a new ID, `list` may report `unknown module`. Check spelling, retirements, port runtime IDs, open PRs and related implementations. Keep retired IDs reserved and reuse snapshot claims. Record gaps when source is unavailable.

### 怎么看结果 / Read the result

- `release`、`reservation`、`source` 独立判断。三者可以同时存在。空值表示当前工作树未发现该记录。仅有 `ports` 或预留不代表正式交付。ID 以短横线开头时写 `python tools/team.py plan --json -- -example`。
- `related` 按模块列出复核原因。`block:*` 先解决，互斥组合不要同开。`review:*` 和 `info:*` 对照实际分支和写入。`requires` 是依赖，`dependent` 是使用方。`plan:*` 来自开发预留，`port:*` 涉及仅在移植快照中的项目。公共库看 `shared_library.consumers`。
- 修改登记后重跑 `plan`。例如用 `python tools/compat.py --mods rise-db rise-sa --all` 展开正式版重叠。确认可同开后，按[运行时诊断](runtime.md)分别采集 A→B、B→A 再用 `--compare-orders` 对比。退出码 0 只表示计划生成成功，未检测到关联也要核对未申报的行为。

Release, reservation and source are independent. A port snapshot or plan does not establish a release. In `related`, resolve blockers before testing, check reviews and declared scopes, and distinguish dependencies from consumers. Planning and snapshot-only overlaps are marked `plan:` and `port:`. Recheck after edits. Inspect eligible pairs with `compat.py --mods ... --all` and compare isolated captures in both orders. Never co-enable exclusive pairs. A successful plan is not a compatibility verdict.

<a id="register"></a>
## 2. 按任务选一条 / Pick one task

| 任务 / Task | 操作 / Action |
|---|---|
| 开发预留 / Plan | 按[预留示例](team.md#reserve)先用 `--dry-run`，查清重叠后再去掉该参数。已有 `reservations/ID.json` 就原地改，只写新增占用。合入后生效。Preview additions, resolve overlaps and create or edit one plan. Keep releases and reports unchanged. |
| 首次正式登记 / First release | 下面命令从已展开的正式模块生成 `mods/forest-demo/` 草稿。目录名与 ID 须一致，分组选 `team` 或 `rm-api`。Use the unpacked release directory named after its ID. Check the group and review both files. |
| 更新正式版 / Update | 在现有 `mods/ID/` 核对差异并原地更新。保留仍适用的证据和声明。Edit the existing record in place, retaining valid evidence. |
| 只补源码 / Source only | 已有登记或预留时直接到[第 3 步](#source)，说明登记不变的原因。Go to step 3 and explain why metadata stays unchanged. |

```sh
python tools/register.py ../runtime_mods/forest-demo --group team --owner example-login
```

已归属 Monster-Ports 的项目在生成草稿后，先在 `mod.json` 填与运行 ID 相同的 `port`，再关联源码。移植登记的占用不要重复填入。For linked ports set `port` to the runtime ID before adding source. Do not duplicate snapshot ownership.

首次和更新均按[字段说明](../CONTRIBUTING.md#modjson)复核 `mod.json` 与 [hooks.csv](../CONTRIBUTING.md#hookscsv)。对照当前正式版、变体和实际构建源码，补齐依赖、互斥、ID、ARC 内成员、动作库、Hook 阶段、写入范围、过滤条件与证据。可用 [F1 草稿](runtime.md)交叉核对，未观察到的入口仍需查证。在同一 PR 中移除已转正的预留部分，保留后续计划。

For both release paths, verify the exact version, variant and build source. Check dependencies, exclusions, IDs, ARC members, motion banks, hook phases, writes, scopes and evidence. Cross-check an F1 draft if available. Investigate unobserved entries. Remove only fulfilled claims from the plan in this PR.

<a id="source"></a>
## 3. 关联一处源码 / Choose one source location

`sources/ID/source.json` 用相同运行 ID 关联项目。先核实入口、构建说明和实际交付版本的对应关系。开发分支可能领先正式版，在 PR 说明差异。以下命令二选一。先用 `--dry-run --json` 核对目标目录 `target`、公开字段 `record` 和逐文件清单 `files`，确认后去掉 `--dry-run` 再执行，在本地创建。无法确认授权时只处理获准公开的登记信息，不编造授权或仓库地址。

Match by runtime ID. Check the entry point and build guide against the shipped revision. Flag development drift in the PR. Choose one preview below. Review its destination, public fields and files, then rerun without `--dry-run` to create locally. Without verified permission, limit work to approved metadata.

**导入授权源码 / Import approved source**

```sh
python tools/team.py source forest-demo --from ../reviewed-forest --entry src/main.lua --build BUILD.md --author example-login --permission "Author grant in NOTICE" --dry-run --json
```

- `--from` 会导入整个目录。先在库外逐文件整理经授权公开和团队修改的 UTF-8 文本，保留作者、许可、依赖与必要构建输入。构建说明列出 SDK、工具链、双端步骤、需自行准备的输入和测试方法。授权文字须与真实依据相符。
- 排除游戏资源、反编译代码、个人配置和路径、密钥、存档、二进制、安装包、日志、原始采集和 `review.json`。不自行放入 `source.json`。参考[文件规则](../tools/sources.py)和[导入示例](../sources/accel-axe-official/)。
- `--from` imports the entire directory. Stage reviewed UTF-8 files outside the repository. Verify publication and editing rights, credits, license, dependencies and build instructions for both platforms. Exclude game data, decompiled code, personal data, secrets, saves, binaries, packages, logs, raw captures and review files. The tool creates `source.json`.

**外部仓库 / Link upstream**

```sh
python tools/team.py source forest-demo --repo example/team-mods --ref v1.0 --visibility public --entry forest/src/main.lua --build forest/BUILD.md --dry-run --json
```

仅生成 `source.json`，入口和构建路径相对外部仓库根目录。优先固定正式提交或标签，核对该引用下文件可用。私库换成 `--visibility private`，**仓库名、引用和路径仍会公开**。工具不验证访问权。未获披露授权时不写指针。

Only the pointer is created. Verify both repository-relative paths at the release commit or tag. Even with `--visibility private`, the repo name, ref and paths become public. Obtain disclosure rights first. Access is not checked by the tool.

- **已有源码 / Existing project**　按文件比对、合并，更新入口和构建说明。外链项目在原库修改，在这里核对 `ref`、`entry` 和 `build`。Merge reviewed changes in place. Edit linked code upstream and update its pointer here. Creation commands refuse existing IDs.
- **共用库 / Shared code**　按[团队指南](team.md#source)先用 `--shared` 登记到 `shared/NAME/`，模块用 `--uses NAME` 或在现有 `source.json` 的 `uses` 数组声明，复测直接使用方。Register the library first, declare direct consumers and retest them.

<a id="verify"></a>
## 4. 检查、提交和回报 / Verify and hand off

仅正式登记变化时重建两份报告。Regenerate both reports for release changes.

```sh
python tools/compat.py --ci --report REPORT.md
python tools/compat.py --patched --report PATCHED.md
```

所有路径都做以下检查。Run these checks for every path.

```sh
python tools/team.py check
python -m unittest discover -s tests
python tools/compat.py --ci --check-report
git status --short
git diff --check
```

1. 逐条处理阻断和复核项。检查失败时修复实际差异后重跑，保留冲突证据。涉及共享行为时在隔离环境混装验证两个加载顺序，记录平台、实际效果、退出情况和未测项。CI 通过不能代替实测。
2. 用 `git add -- 路径` 逐项暂存已审文件，用 `git diff --cached` 复读。用 `python tools/team.py check --base 完整基线提交号` 核对影响范围（40 位 SHA，未跟踪文件不会计入）。
3. 将预览文件清单与 `git diff --cached --name-only` 对照，检查是否有文件被忽略。确认公开范围和提交授权后才推送独立分支，按 [PR 模板](../.github/pull_request_template.md) 提交至 `main`。说明版本、占用变化、授权、证据、未测项和回退方法。
4. 回报文件、源码及构建入口、检查结果和 PR 链接或本地状态。权限不足时保留本地成果，明确缺少的权限。区分已准备、已提交 PR 和已合并。

Resolve blockers, review warnings and rerun failed checks without dropping evidence. Test shared behavior in isolation in both load orders. Record platforms, effects, shutdown and gaps separately from CI. Stage only reviewed paths and compare the staged diff to the preview for omissions. Run `team.py check --base` with the full 40-character base SHA after staging. Impact analysis skips untracked files. Push only when authorized, using a separate branch and the PR template. Report version, changed claims, source and build paths, rights, checks, gaps, rollback and the PR link or local status. Identify missing permissions. Distinguish local work, an open PR and a merge.

### 如何上传 / Publishing example

下面以有组织仓库写权限的成员首次登记为例。在自己的工作分支上，确认 `origin` 指向组织仓库。先逐项审核下列目录中的文件，把填写好的 PR 说明放在库外的 `../registration-pr.md`。只补源码时只暂存审核过的源码路径。无推送权限时保留本地差异，或使用已获授权的 fork。

This example assumes write access and a first release on your own branch. Verify the remote. Review each file and prepare the PR description outside the checkout. For source-only work, stage only reviewed source paths. Without push access keep a local diff or use an authorized fork.

```sh
git branch --show-current
git remote get-url origin
git add -- mods/forest-demo sources/forest-demo REPORT.md PATCHED.md
git diff --cached --check
git diff --cached
```

确认暂存范围和上面的检查结果后，**仅在获准提交和推送时**执行。示例分支名需与当前分支一致。After review and authorization, substitute your actual branch name.

```sh
git commit -m "Register forest-demo and its source"
git push -u origin HEAD:refs/heads/register/forest-demo
gh pr create --repo MHRelink/MHGUXX-Mod-Compatibility --base main --head register/forest-demo --title "Register forest-demo and its source" --body-file ../registration-pr.md
```

检查 `registry` 结果。已有同一任务的 PR 时更新自己的原分支，避免重复开单。Check the registry job and reuse an existing branch and PR for the same task.
