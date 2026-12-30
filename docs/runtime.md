# 用 Relink 报告排查冲突 / Diagnosing a Relink session

## 采样 / Capture

使用带有 [v1 导出功能](https://github.com/MHRelink/MHGUXX-Relink/pull/80) 的 Relink。复现目标动作后，进入 **F1 → 模组 → 运行时模组 → 导出模组兼容性报告**。看到保存成功提示后，复制当前运行时模组根目录下的 `compatibility.json`。自定义过 `MHGU_RUNTIME_MODS_DIR` 时使用该目录。每次成功导出都会替换上一次报告，导出失败可能留下旧报告。

双向测试时，先将第一份另存为 `first.json`。调整顺序、重启，在相同任务、配置和操作阶段再导出 `second.json`。请使用隔离测试环境和存档副本。已知禁止同开的组合请保持互斥，可以用已有报告排查。未能进入游戏时先用 `--installed` 检查。

Use an export-capable Relink build. Reproduce the issue, export from F1 → Mods → Runtime Mods, confirm success and copy the file from the active runtime-mod root. Exports replace previous captures. For a second run, change the order, restart and repeat the same scenario with a test save. Keep known exclusions disabled. If the game cannot start, check installed manifests first.

## 选择命令 / Choose a command

在仓库根目录运行，替换示例路径。Run at the repository root with your own paths.

```sh
python tools/compat.py --installed "D:/Relink/runtime_mods"
python tools/compat.py --snapshot first.json --mods rise-ls --all
python tools/compat.py --diagnose first.json --installed "D:/Relink/runtime_mods" --report session.md
python tools/compat.py --compare-orders first.json second.json --mods rise-ls 4200-HS-Blade --report orders.md
```

| 命令 / Mode | 数据和用途 / Evidence |
|---|---|
| `--installed` | 当前磁盘的顺序、启停和清单，与上次运行可能不同。Current files and next-boot selection. |
| `--snapshot` | 只读预览，一份快照与登记库的差异。Read-only preview without a verdict. |
| `--diagnose` | 本次加载结果、宿主事件、可见重叠和对应版本的登记规则。Current session and version-matched policies. |
| `--compare-orders` | 两次实际加载顺序、注册、返回码和冲突方向。Two independent sessions and their differences. |

诊断与双向对比支持 `--json` 输出完整结构，`--all` 展开终端明细，`--report` 写入新 Markdown 文件。若报告文件已存在，请换名。退出码 1 表示所选范围至少一次出现明确阻断，2 表示输入或写入错误，0 表示没有明确阻断。仅预览时 0 表示读取成功。报告不上传，原始文件包含已安装和停用的模块 ID、版本，分享前先检查。

For diagnostics and comparisons, use `--json` for machine-readable details, `--all` for expanded console output and `--report` for a new Markdown file. Exit 1 indicates a blocker in either selected session, 2 an input or output error, 0 no confirmed blocker. Preview exit 0 means the input was read. Review installed and disabled IDs and versions before sharing any output.

## 如何判断 / Interpret findings

| 等级 / Level | 依据和下一步 / Evidence and next step |
|---|---|
| 阻断 `block` | 加载失败、内容批次拒绝或适配器不可用、宿主拒绝编号、已接受编号重复、互斥同开。先核对 F1 和登记处置建议。Check failures, rejected registrations and incompatible pairs first. |
| 高风险 `risk` | 实际写入争用、替换或补丁冲突、回调报错或被跳过、原包静态阻断。核实生效值、补丁与配置。Verify the affected behavior and any installed overlays. |
| 需复核 `review` | 共享地址、可能有意的短路、待处理批次、采样不完整。复现后重新导出。Shared sites, intentional short circuits or incomplete sampling need context. |
| 登记差异 `change` | 未登记、身份变化、新增或未见条目。核对来源再生成草稿。Review identity and observed additions before drafting. |

- `runtime` 是宿主返回的结果和事件，`stats` 是可选计数，`snapshot` 由本次可见条目推导，`catalog` 来自登记规则。同一故障可以产生多条证据。原包规则无法单凭版本号确定本机是否应用了补丁。
- `state=loaded` 表示模块已加载。内容提交另看 `batch`、`accepted_batches`、`batch_rc`。后续批次失败时，先前成功批次仍可能生效。`notes_incomplete` 表示记录不完整。
- `state=failed` 表示本次已启用但未能加载。互斥检查保留失败方，禁用方不参与。登记版本相符时互斥仍阻断，版本未知或不符时提示复核。失败模块没有顺序，具体原因需查 F1。
- `dianshu-rm` 3.2.0 与 `anjanath-lab` 1.1.0 双方批次均成功、记录完整，且蛮颚龙持有 `3180–3187`、秘传珠持有其余 256 个指定物品时，诊断可将静态物品风险标为本次 `dianshu-yield`。相关预留冲突或拒绝事件仍需处理。锻造配方继续按静态登记核对。
- `claims` 对照 GU 已接受的风格、道具、任务、地图、物种和武器图标。原始快照顶层的 SDK 预留在诊断结果中单列为 `reservations`。例如某模块预留道具 2991 后批次被拒绝，报告仍会保留预留依据，草稿不会据此新增道具归属。逻辑动作库及其风格归属见 `bank_styles`。
- `--mods` 过滤展示范围，保留相关模块的冲突、互斥和重叠。两份报告都要保留原始模块列表。传入两个或更多 ID 时检查所选集合内部的顺序反转，传入一个 ID 时检查它与其他模块的顺序反转。
- `--diagnose --installed` 会核对本次所有已加载模块，从而检查筛选范围外的资源占用方。若磁盘上的模块已经更新，去掉 `--installed` 或重新导出。Use a matching installation for the entire session when adding resource checks.
- 顺序取自本次成功加载的 `order`。失败模块没有顺序。若宿主、计数开关、启用项或版本变化，或者没有观察到顺序反转，`comparable` 为 false。即便为 true，也须核对任务、操作和配置。两个会话中的句柄和注册序号无法直接对应。
- 两次都在启动前设置 `MHGU_RM_HOOK_STATS=1` 才能比较回调异常计数。未开启时仍可比较注册和冲突事件。仅一侧观察到某条记录不能证明另一侧已删除它。

Runtime events, sampled overlaps and static policies have distinct sources. A loaded module can still have rejected batches. Earlier accepted content survives a later rejection. The reader keeps SDK reservations separate from accepted GU IDs. Compare actual load order, never array order or session-local handles. Selecting one ID keeps related counterparts. Multiple selected IDs narrow the reversal check to that set. Different inputs or absent reversals set `comparable` to false. Enable optional hook statistics before both launches to compare anomalous counters. A difference alone cannot establish causality.

Failed modules were enabled at startup and still participate in exclusion checks. Disabled modules do not. An exact match blocks the pair, while unknown or mismatched versions require review. Check F1 for the cause of a load failure. For `dianshu-rm` 3.2.0 and Anjanath 1.1.0, `dianshu-yield` records the observed 256/8 item split only when both accepted batches are complete, the IDs match and no conflicting reservation or rejection is present. Forge recipes remain subject to static checks.

## 生成待审草稿 / Stage a candidate

```sh
python tools/register.py --snapshot first.json --id rise-ls --out ../ls-candidate
python tools/register.py --snapshot first.json --id example --group team --owner your-login --out ../new-candidate
```

选择一个已加载的 ID 和一个新目录。已有登记保留负责人、原有声明、写入目标、配置条件、作用域和未见条目。新登记需指定 `--owner` 和 `--group team` 或 `--group rm-api`。可加 `--installed` 补充身份匹配的相对资源路径，或加 `--json` 将复核记录同时输出到终端。

1. 在 `review.json` 查看版本、批次、未见条目、作用域变化、SDK 预留、非 main 注册和需要人工复核的字段。
2. 复核 `mods/<id>/hooks.csv` 和 `mod.json`。只有 main 相对注册可以进入 Hook 表。新增编号只取 GU 已确认的范围，Monster-Ports 已预留的部分不重复写入。
3. 核对依赖、ABI、资源和 ARC 内部条目，按[贡献说明](../CONTRIBUTING.md)更新登记及两份全库报告。工具不会自动替换正式登记或发布。

Select one loaded ID and a new output directory. For existing entries, the generator preserves manual annotations and unobserved declarations. Review `review.json`, `mods/<id>/mod.json` and `hooks.csv` before applying any change. Only main-relative registrations and accepted GU content can add hooks and ID claims. SDK reservations and Monster-Ports projections stay separate. Confirm dependencies, ABI, resources and archive members manually.
