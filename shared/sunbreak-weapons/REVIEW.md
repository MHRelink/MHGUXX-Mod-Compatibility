# 曙光三武器开发占用 / Sunbreak development ownership

**三份开发源码仍有共写阻断。合并预留并不意味着可以混装。**

**These development sources have overlapping writes. Merging their reservations does not certify a combined install.**

| 模块及源码 / Module and source | GU 公会 / Guild | 函数 / Hooks | 虚表补丁 / Patches | 新预留 / Plan |
| --- | --- | ---: | ---: | --- |
| [rise-ig 2.7.0](../../sources/rise-ig/relink/BUILD.md) | W13 | 26 | 11 | [独立项及共用目标 / Own and shared targets](../../reservations/rise-ig.json) |
| [rise-hh 1.0.0](../../sources/rise-hh/relink/BUILD.md) | W12 | 26 | 10 | [独立项 / Own targets](../../reservations/rise-hh.json) |
| [rise-hammer 1.0](../../sources/rise-hammer/relink/BUILD.md) | W02 | 25 | 8 | [相对 0.8.9 的增量 / Delta over 0.8.9](../../reservations/rise-hammer.json) |

## W12 1.0.0 自动翻顶与三武器镜头 / Mantling and camera callbacks

W12 收刀冲刺或疾翔接墙，按住 R 朝墙推杆。394 用本地 MOT420 的 73 点根轨，检查墙后支撑、前向和上方净空，短台碰到第二面墙时收步。F30 接走或跑，摇杆回中在 F72 站稳。B 优先蹬离。保留原生藤蔓和旧共享入口，无新增 Hook、资源路径或全局 ID。

Linux 经 Wine 运行 Windows x64 Relink，60 FPS，离线独立副本。203/6 高台与短台、206/8 疾翔登顶、206/10 岩壁均通过。628/2 以地面站位起步，在副本物品袋中准备强走药并实际按 Y 饮用。三向蹬离各做两次，长落下动作均越过 F152，自然转入后段、着地并回待机。验收场没有空中抬高、改写速度、耐力计时或强制切动作。

| 组合 / Builds | 控制武器 / Active | 加载顺序 / Orders | 结果 / Results |
| --- | --- | --- | --- |
| W12 + W02 + W13 | 12 笛 / HH, 6 锤 / Hammer, 6 棍 / IG | 每把 6 种 / Six per weapon | 24 常规场 / regular runs |
| W12 + W02 + W13 | 6 笛 / HH, 6 锤 / Hammer | 每把 6 种 / Six per weapon | 12 动作中关窗 / exits during motion |
| W12 + W02 | 4 笛 / HH, 4 锤 / Hammer | 两种 / Both | 4 常规场、4 动作中关窗 / 4 regular, 4 during motion |

44 场均加载预期模块、正常退出，未报告写入冲突或镜头短路。大锤的 002e79c8 与 00cb1bec 分别是本风格的狩技与私有虫丝处理，棍的 004f7124 限制自动骑乘。三者与镜头入口分开审计。双件有一场在退出行后仍有大锤镜头日志。另有 12 场只记录回调结果的诊断，55,335 次完成均经下游返回。其中两场在退出行后合计记录 12 次镜头回调完成。日志能说明顺序，旧 h751 的唯一成因仍未证实。

三件共享的 +0x21a90、+0x22350 在 ARM 桥提前成功返回时可能漏转发。隔离测试版逐个注入一次提前返回，旧逻辑在两处均触发宿主警告。修复后只在本次没有经过下游时补调，三件同时注入时六次均继续执行。保留其他入口合法的动作接管。故障对照与上表普通构建分开，注入代码未纳入成品。

复核本轮三份构建摘要。提供精确 stage 时 21 对菜单成员解码一致，13 对同址参数继续人工复核。缺少构建或换用旧棍均保持阻断。未修改豁免与检查器。Android ARM64 以离线 ABI 17 仿真检查实际库，注册条目 W12 36、W02 33、W13 37 均与表一致。逐项检查注册回滚、24 个镜头路径以及 480 个模拟参数传递组合，186 组只有一个写入者，294 组原样通过。未测 Android 真机、联机和其他混装，不能外推到其他版本。

W12 uses 73 local root samples and checks the landing surface, overhead space and approach before climbing. A second wall can shorten the step. Hold R toward the wall, release R for a walking exit or return the stick to center to stop. B retains priority. No new hook, resource path or global ID.

Windows x64 under Wine at 60 FPS covered high and short ledges, a wiredash approach and natural long falls in quest 628 area 2. The hunter started on the ground and used a Dash Juice from an isolated pouch. Each direction passed F152 and returned to idle twice without midair intervention. All 44 runs of the uninstrumented builds in the table closed cleanly with no reported write conflict or camera short-circuit. One pair run still logged a Hammer camera event after the exit marker. In 12 separate observation runs, all 55,335 logged callback completions used the guest continuation. Two runs logged a combined 12 completions after the exit line. The original h751 trigger remains uncertain.

A separate fault test reproduced both camera warnings on each original bridge by returning success without a continuation. The fixes resume only missed calls. Six of six continued when tested together. Existing intentional stops for Hammer arts, silk and IG auto-mount remain scoped to their own actions. Exact staged review decodes 21 identical menu pairs and leaves 13 shared writes for review. Missing or mismatched builds still block. Offline ARM64 ABI tests matched all registrations, covered rollback and 24 camera cases, and exercised 480 simulated routes with 186 single writers and 294 unchanged. No Android device, multiplayer or general compatibility claim.

## W12 0.9.0 岩壁奔跑 / Wall running

沿用 W12 动作入口和墙面资源，无新增 Hook、登记目标或共享写入。Linux Wine 下用 Windows x64 三武器混装，只操作笛。任务 206 区 8 正序笛、虫棍、锤左跑 h750，反序右跑 h751–753，均蹬离、空中拔刀、落地回待机，三模块加载且退出码 0。h751 在退出行后报告 rise-hammer 00221a90 AROUND 短路，原序原输入重测两次未复现，归因未定。虫棍登记与实测构建仍不一致，共享项待核对。Android ARM64 仅构建和离线验证。

W12 reuses existing hooks, targets, assets and shared writes. Wine x64, HH controlled only. Left and right runs reached kick, draw and idle in both load orders. One hammer camera short-circuit logged after exit in h751, absent on two identical retries. Compatibility remains open pending this warning, IG build reconciliation and shared ownership review. No Android device run.

## W12 0.8.0 近景翔虫 / Close camera

笛的私有快照扩至 64 字节，宿主修正显示端点，场景虫丝与虫体同帧提交。未新增 Hook、共享写入、内容 ID 或资源路径。Linux 经 Wine 运行 Windows Relink，持笛与 rise-ig 2.1.0、rise-hammer 0.9 正反序隔离加载。两次均加载三件，场景首帧 3024 顶点，两批提交，正常退出。仅覆盖持笛，操虫棍登记版本差异和既有阻断仍须核对。Android 仅编译。

A private W12 snapshot drives the fitted mesh and silk together. No new hooks, shared targets or assets. Both load orders tested under Wine with the horn active. Android build only. Existing registry mismatch and static conflicts remain open.

## W12 0.7.0 三维翔虫 / Wirebug rendering

可选场景接口 rm_native_scene_submit_v1 与 rm_native_scene_atlas_v1 读取笛的私有快照。共享入口、动作判定、内容 ID 和资源路径无新增。Linux 经 Wine 运行 Windows Relink，持笛与 rise-ig 2.1.0、rise-hammer 0.9 正反序隔离加载，两次各加载三个模块，场景首批 2880 顶点，退出码均为 0。仅覆盖持笛流程。登记版本差异与既有共写仍需核对。Android 仅编译。

Optional scene services consume a private W12 snapshot. Two isolated Windows Relink runs under Wine loaded all three modules in opposite orders and exited normally. Only Hunting Horn paths were exercised. Registry differences and shared writes remain open. Android build only.

## W12 0.6.0 开发预留复测 / W12 development retest

私有粒子和音效，沿用原 26 个函数、10 个虚表项、10 个路径。Linux / Wine 运行 Windows Relink 1.0-preview，任务 636，笛 0.6.0、棍 1.9.0 及 2.0.0、锤 0.9 普通版正反序均正常退出，无写入冲突或压制日志。只操作笛。两版棍与库内 1.0.0 不同。使用库内版本号复核时，棍的精确构建摘要仍不匹配，13 项共写保持阻断。只更新 W12 摘要。Android 仅构建。

Private effects and audio only. W12 keeps 26 hooks, 10 vtable patches and 10 paths. Both load orders with IG 1.9.0 and again with IG 2.0.0 and Hammer 0.9 exited normally under Wine in quest 636 without reported writes or suppressions. Only HH was exercised. The registered IG version is 1.0.0. Its build hashes also differ from the ownership record. All 13 shared write blocks remain in effect. Only W12 hashes changed. Android was built only.

## W12 0.5.0 开发预留复测 / W12 development retest

仅调整击乐首尾各六帧的左腕握点插值。无新增 Hook、写入目标或资源成员。Linux / Wine 运行 Windows Relink 1.0-preview，目标 60 fps，隔离任务 636。普通版笛→棍→锤和锤→棍→笛均正常退出，无写入冲突或压制日志。前推 X+A 待机、起步、跑动三条入口各测一次，正序 1,066 次、反序 1,081 次握点采样均符合预期。只操作狩猎笛，未测 Android 真机、联机或村庄菜单。

Only the left wrist mount blend at the two ends of Melodic Slap changed. The hook and resource footprint is unchanged. In isolated quest 636 under Wine, both loading orders exited normally without write or suppression reports. All 2,147 sampled placements matched the transition and original motion curves across idle, starting and running entries. Only W12 was exercised. Android hardware, online play and village menus remain untested.

## W12 0.4.0 开发预留复测 / W12 development retest

本次只更新笛的开发预留与源码，不增加 Hook 或资源成员。按现行笛 0.4.0、棍 0.1.0、锤 0.9 普通包更新精确构建摘要，保留原检查范围。Linux 经 Wine 运行 Windows Relink 1.0-preview，目标 60 FPS，任务 636 隔离副本。笛→棍→锤和锤→棍→笛均加载三件并正常退出。持笛从待机、起步及跑动前推 X+A，击乐 MOT149 分别 750、760 个样本均挂左手，反序有 2 次外读世界矩阵超限，下一有效样本恢复。无写入冲突或压制日志。未重测持锤、持棍或村庄菜单操作，Android 只构建，未联机。

七种语言各自的三份菜单解压后一致，21 对记为信息。只有上述三包在暂存检查时精确匹配，五处共写的 13 对才按既有规则转为人工复核。未提供暂存目录仍保留 34 对阻断。以下旧测试按其当时版本解读。

This update changes the W12 development reservation, implementation and exact build pins only. Tested W12 on Windows Relink under Wine in HH → IG → Hammer and reverse order. All three loaded and exited normally. All 750 and 760 MOT149 samples used the correct wrist. Two external world-matrix outliers in reverse order cleared by the next valid sample. No new claim for active IG/Hammer, menu operation, Android gameplay or multiplayer. Staging confirms 21 identical menu pairs and leaves 13 conditional writes for review. All 34 still block without staged evidence.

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

## 边境 2.0.1 复核 / Frontier 2.0.1

`frontier-five` 2.0.1 将狩猎笛动作移到 `player/mot/fz19_horn`。与曙光笛开发版共用 W12 容器，已无公共动作成员重叠。未指定 `--stage` 的完整复核仍有三份曙光源码彼此的 21 对菜单和 13 对参数阻断。以下 2.0.0 结果保留原基线和测试范围。

The Frontier 2.0.1 horn uses a private motion bank. W12 still needs archive merging. Unstaged review retains 34 blockers between the three Sunbreak development sources. The 2.0.0 results below refer to their original baseline.

## 旧候选复核 / Historical staged builds

在兼容库根目录运行 `python shared/sunbreak-weapons/review.py --stage <隔离数据根目录> --json`。以 08f204a 为基线，省略目录仍阻断 35 对。七种语言逐一解压比对，同语言相同成员的 21 对记为 info。只有三份清单、双端库及 Hook 表全部匹配已测摘要时，下表五处的 13 对才转为 review。四处按当前角色和装备判定，一处核对装备箱、菜单、控件与武器类型。仍需验证游戏内功能。边境 2.0.0 与笛的 W12 保留阻断，退出码为 1。此模式不改变团队通用检查。

Without a stage, 35 pairs remain blocked on baseline 08f204a. Identical decoded menus account for 21 informational pairs. Only the tested manifests, Windows and Android binaries and hook tables qualify the 13 conditional writes for manual review. Frontier 2.0.0 and Horn still share W12. Exit 1 is expected. Six Wine startup and shutdown orders do not establish gameplay or device compatibility.

## 旧版三件混装 / Earlier in-game checks

Relink 1.0-preview，MHGU 1.4.0，Windows x64 经 Wine，目标 60 FPS，软件渲染未锁满帧。三件全开，正序锤、笛、棍，逆序棍、笛、锤。隔离副本使用公会装备和曙光偏好。诊断构建只增加归属采样和改参请求日志。每把武器分别跑任务 636、村庄道具箱及训练任务。训练时用测试控制文件调整站位并指示怪物出招，命中与扣款由游戏结算。

| 当前武器 | 训练任务与顺序 | 位移 / 耐力改参请求 | 菜单行 | 狩技增长 | 普通受击进入扣血入口 |
| --- | --- | --- | --- | --- | --- |
| 锤 | 30217 逆 | 101 / 118 | 1 | 当前锤截断 | 1 |
| 笛 | 30221 正 | 118 / 120 | 1 | 6 次置零 | 1 |
| 棍 | 30241 逆 | 128 / 129 | 1 | 11 次置零 | 3 |

九场诊断均未见其他武器改写五处参数。普通受击三方只有当前武器通过归属检查，未触发减伤改值。保护窗口首笔减半与第二笔透传仅有受控回放证据。大锤的狩技 ID 与增长截断符合当前风格。锤的 636 诊断有一次棍的根运动截断提示，出现在正常退出记录之后，未见于游戏过程中或未加日志的同序复测。保留为退出观察项。未加日志的候选库再跑 636，锤正序、笛棍逆序。共十二场进程均返回 0。未测原生 Windows、Android 真机或联机。

Nine diagnostic runs covered all five sites with only the equipped weapon admitted. The three uninstrumented builds were checked again in quest 636. All twelve processes exited normally. Damage reduction itself was covered in replay only. One post-exit root-motion warning remains under observation. No native Windows, Android device or multiplayer claim.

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

## 历史版本的实测边界 / Earlier validation limits

早期 Windows 60 FPS 隔离运行覆盖两向加载和部分逐招命中。两个混装场次的程序日志写正常退出，系统返回 `0xC0000005`，原因未定。后续正常退出不能排除该问题。三份最终快照未在同一场重跑，Android ARM64 仅构建，联机未测。见各自构建页的分项记录。回退本次登记可整体撤销本次源码、计划和共用工具，保留原正式记录。

Earlier isolated Windows 60 FPS trials covered both loading directions and selected contacts. Two mixed runs reported normal shutdown in game logs while Windows returned `0xC0000005`. The cause is unresolved. No combined run of the three final snapshots, Android device test or multiplayer test was performed. Roll back the source import, tools and plans together, retaining the previous release registration.
