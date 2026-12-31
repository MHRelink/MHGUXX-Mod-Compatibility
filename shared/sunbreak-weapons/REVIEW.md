# 曙光三武器开发占用 / Sunbreak development ownership

**三份开发源码仍有共写阻断。合并预留并不意味着可以混装。**

**These development sources have overlapping writes. Merging their reservations does not certify a combined install.**

| 模块及源码 / Module and source | GU 公会 / Guild | 函数 / Hooks | 虚表补丁 / Patches | 新预留 / Plan |
| --- | --- | ---: | ---: | --- |
| [rise-ig 0.1.0](../../sources/rise-ig/relink/BUILD.md) | W13 | 24 | 10 | [独立项及共用目标 / Own and shared targets](../../reservations/rise-ig.json) |
| [rise-hh 0.1.0](../../sources/rise-hh/relink/BUILD.md) | W12 | 26 | 10 | [独立项 / Own targets](../../reservations/rise-hh.json) |
| [rise-hammer 0.9](../../sources/rise-hammer/relink/BUILD.md) | W02 | 25 | 8 | [相对 0.8.9 的增量 / Delta over 0.8.9](../../reservations/rise-hammer.json) |

## 两种检查 / Two checks

```sh
python -B tools/team.py check
python -B shared/sunbreak-weapons/review.py
python -B shared/sunbreak-weapons/review.py --json
```

1. 团队预留按目标只申请一次。`rise-ig` 代三线预留下表五处参数及七种语言的菜单成员。笛、锤在各自计划中指向此项，笛另保留七个菜单路径供复核，锤沿用正式登记的路径。任一模块退出或转正前，先把仍在使用的共用项转交给保留方。**不要单独删除操虫棍的计划。**
2. `review.py` 将三份计划在内存中替换为各自 `relink/hooks.csv` 和 `relink/footprint.json` 的实际开发占用。它使用团队的 `check_plans`，保留其余预留、正式登记和 Monster-Ports 快照。返回 1 表示存在阻断，2 表示输入有误。`--json` 展开所有复核和阻断。脚本不写仓库、不读玩家数据。
3. 当前三份源码均沿用既有公会武器、装备和角色槽。局部音效和特效用专用资源表。未发现需要新占用的全局武器、风格、任务、装备或怪物 ID。保留各自的偏好文件。所有偏移均相对 MHGU 1.4.0 的 main。

The plans request each shared target once under `rise-ig`. Transfer live shared targets before retiring that plan or promoting any module. The separate review replaces only these three plans in memory with complete source footprints and runs the unmodified team checker. Exit 1 signals blockers and 2 invalid input. Use `--json` for detailed reviews. No new global content IDs were identified. Private bank selectors are local. Preserve each module's preferences. Offsets are relative to MHGU 1.4.0 main.

## 同址参数 / Conditional argument writes

| 偏移 / Offset | 参数 / Argument | 参与者 / Writers | 生效条件与复核 / Conditions to review |
| --- | --- | --- | --- |
| `+0x28015c` | `s0` | W02, W12, W13 | 位移、动作、调用点和原值 / movement, action, caller and original amount |
| `+0x2a5ce4` | `s0` | W02, W12, W13 | 跑动耐力与当前角色 / sprint cost and current actor |
| `+0x2f0c9c` | `r1` | W02, W12, W13 | 保护期内一次负扣款 / one negative debit within protection |
| `+0x2a2720` | `r1` | W12, W13 | 本风格狩技增长。锤可截断调用 / Hunter Art gain. Hammer can suppress the call |
| `+0x6394b8` | `r2` | W02, W12, W13 | 当前装备箱窗口、列表和行 / active Item Box window, list and row |

完整声明产生 13 对参数共写。这里按三个本机适配器的 `edited_register` 登记下游参数。空白字段仍需查返回值、调用抑制、指针内容及还原时机。武器号不能代替风格过滤范围。狩猎笛在 `+0x178030`、`+0x17885c` 的权重临时处理也与 `gu-levels` 同址，需保留下游写入。

早期受控回放覆盖六种次序。单一生效者的 648 组输入未见重复改参。人为给同一角色叠加两个保护窗口时，六个反例均出现 `−37 → −18 → −9`。实机未确认该重复扣款。每次改动后要复核角色替换、换区、菜单焦点和中断后的下游调用。

The native bridges declare conditional forwarded arguments, giving 13 pairwise write blockers. Return overrides, skipped calls and memory changes through pointers require separate review. W12 also shares the two temporary weight sites with `gu-levels`. Earlier controlled replay covered all six orders. The 648 single-owner cases showed no double edits. Six deliberately overlapping controls produced a second reduction. This remains a synthetic counterexample.

## ARC 与 Frontier / Archives and Frontier

- 七个 `common_<lang>.arc` 的 `GUI/04_lobby/home/item_box/menu_style` 合计有 21 对同成员阻断。前三项 `chS/chT/eng` 使用 `eng` 成员，其余使用各自的语言。早期三组两两对照中，同一语言解码结果一致，类型为 `0x22948394`。继续共用布局生成器。布局更改需同步复核七种语言和加载次序。
- `frontier-five` 1.2.0 与锤共写 `player/mot/w02/w02`。团队基线只登记了 W02 动作重叠。旧 W12 对照也观测到 `player/mot/w12/w12` 重叠。对应武器不要同时启用两套接管。旧锤补丁只适用其指定版本。
- [PR #10](https://github.com/MHRelink/MHGUXX-Mod-Compatibility/pull/10) 的 2.0.0 声明将锤改到 `player/mot/fz19_hammer`，仍需复核 W02 容器。W12 仍声明 `player/mot/w12/w12`。此成员按已知争用处理，笛不申请独占，完整清单保留实际写入。合入前后按实际登记重新运行检查。
- 以 [2624176](https://github.com/MHRelink/MHGUXX-Mod-Compatibility/tree/2624176d7cc7215e723450ca17b4c6f0078091fc) 为基线，完整复核为 13 对参数、21 对菜单、1 对 W02 成员阻断。未收录的成员需要人工核对。没有变更冲突规则、正式记录或玩家报告。

The shared menu accounts for 21 member blockers. Earlier decoded deltas agreed within each language. Keep all seven languages in sync. With Frontier 1.2.0 the registry catches W02, and earlier local comparisons also found W12 overlap. Avoid simultaneous control of the same weapon. PR #10 proposes a private Frontier Hammer bank in 2.0.0. Its W12 member remains contested and is listed in the Horn footprint without a new exclusive claim. Recheck against the merged version. Baseline 2624176 yields 35 blockers in the full review.

## 实测边界 / Validation limits

早期 Windows 60 FPS 隔离运行覆盖两向加载和部分逐招命中。两个混装场次的程序日志写正常退出，系统返回 `0xC0000005`，原因未定。后续正常退出不能排除该问题。三份最终快照未在同一场重跑，Android ARM64 仅构建，联机未测。见各自构建页的分项记录。回退本次登记可整体撤销本次源码、计划和共用工具，保留原正式记录。

Earlier isolated Windows 60 FPS trials covered both loading directions and selected contacts. Two mixed runs reported normal shutdown in game logs while Windows returned `0xC0000005`. The cause is unresolved. No combined run of the three final snapshots, Android device test or multiplayer test was performed. Roll back the source import, tools and plans together, retaining the previous release registration.
