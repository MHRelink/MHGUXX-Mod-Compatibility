# 曙光双刀接入 / Dual Blades integration

`rise-db` 2.4.0 · [`sunbreak-core` 0.2.0](https://github.com/MHRelink/MHGUXX-Sunbreak/tree/4bf6e16faf541208c2e7e29e0b3f4d049f731da9) · [双语接口和验证 / Contract and verification](https://github.com/MHRelink/MHGUXX-Sunbreak/blob/4bf6e16faf541208c2e7e29e0b3f4d049f731da9/docs/pilot.md)

## 同一份双刀如何工作 / One weapon build

[原生客户端](01_plugins/rise_dual_blades/sunbreak_client.h) 在游戏线程查找可选的 `sunbreak.rules` 和 `sunbreak.equipment`。所需声明已固定在[公共头文件](01_plugins/rise_dual_blades/sunbreak_api.h)。查询失效则使用双刀设置，结果有效时按角色、武器、修订号和出发号核对装备。未知数据不进入命中结算。核心没有战斗 Hook。沿用双刀原有 22 个 Hook 和 13 处补丁，个人设置、替换技和动作实现仍由双刀维护。

The weapon looks up both optional ABI 1 services on the game thread. Its existing hooks, patches, private preferences and move implementations are shared by standalone and linked play. A missing provider restores personal behavior. An invalid gear snapshot leaves the GU stats in place. The core has no combat hooks.

| 选择 / Selection | 行为 / Behavior |
| --- | --- |
| 单装或恢复独立管理 / Standalone | GU 装备，动作与技能跟随双刀设置 / Local style and skills with GU gear |
| 全部 GU / All GU | GU 装备、动作、狩技与 SP / Native gear, actions, Arts and SP |
| 曙光装备 + GU 风格 / Gear only | 结算时应用攻击、会心、防御与五耐，保留 GU 动作 / Gear stats with GU actions |
| GU 装备 + 曙光风格 / Style only | GU 装备，个人技能，公会双刀启用替换技 / GU stats and personal skills, scrolls for Guild Dual Blades |
| 曙光装备 + 曙光风格 / Both | 十项专属技能按配装取值，零级关闭。出发时锁定 / All ten levels, including zero, frozen on departure |

[碰撞处理](01_plugins/rise_dual_blades/db_gear.inc)只作用于本机双刀，离开时仅恢复仍等于本次写入值的字段。装备数值可用于非公会双刀，曙光动作仍限公会。GU 原技能、属性、异常、战斗斩味和外观保留。其他武器不接管。

The local W11 collision path restores a field only if it still matches the value written for that call. Non-Guild Dual Blades retain their GU moves even when the new gear stats apply. Native skills, elements, ailments, combat sharpness and appearance remain.

## 验证 / Validation

[构建与离线命令](01_plugins/rise_dual_blades/BUILD-LINUX.md) · [客机检查](01_plugins/rise_dual_blades/验证/v2.4-Relink/guest_rules.md) · [原生测试](01_plugins/rise_dual_blades/验证/v2.4-Relink/client_test.c)

2027-01-01，MHGU 1.4.0，Linux/Wine 运行 Windows x64 Relink，隔离存档、离线单人、目标 60 FPS。Windows 和 Android 均以 ABI 17 构建，通过静态检查。无核心、核心单装、两者混装、上表各模式以及非公会双刀分别验证。受控命中时单装与恢复独立管理均为 `mode=0`、`skills=2c20`。同一受击动作的 GU 防御 731 扣 4，切入曙光防御 400 扣 8，离开后 GU 防御均为 731。生产及成功结算的工票从 5 变为 2，再回到 5。取证使用辅助摆位，通关测试在隔离副本中先把目标体力调为 1 再实际命中。测试全解锁后放弃任务、回村、退出试用、改回全部 GU。对照 GU `system` 与双刀偏好文件，字节一致。

Offline solo on Linux/Wine with the Windows x64 executable, isolated saves and a 60 FPS target. Both native builds passed static checks. Tested all rows above and non-Guild Dual Blades. The same incoming hit took 4 HP at 731 defense and 8 HP at 400. GU defense was 731 again after either hit. The smithy charged three tickets and a clear paid three once. Target placement was assisted. The reward test set target HP to 1 before a real hit. Abandonment, trial discard and return to GU preserved the GU system file and weapon preferences.

### 11 模块混装 / Eleven-module mix

`rise-db` → `sunbreak-core` → `free-transmog` 2.1 → `hunter-wardrobe` 3.4 → `rise-hammer` 0.9 → `rise-hh` 0.1 → `rise-ig` 0.1 → `rise-ls` 3.8 → `rise-sa` 2.7 → `cb-combat` 4.1 → `gu-levels` 0.9.28

正反启用顺序下分别检查加载、Hook、原菜单恢复及双刀出发。道具箱与加工店分别打开秘传珠的「纹章装备」和「纹章制作」，在页内先按 X，按一次 B 返回，再到「选择装备」或「生产武器」首行按 X 进入曙光，关闭后再进纹章。早先两例日志正常，实测却在纹章内误开曙光。修复后使用 `1604e8b9` 叠加两项宿主修复，正反序四例按键归属均正确，未写入配装。主动短路发生在所选页面。只测秘传珠点数制允许免素材版。未登记的预留保持退出码 2，使用 `tools/team.py check` 另查预留交叉。未更新正式版清单。

The normal and reversed orders exercised the Dual Blades route. With both host fixes on `1604e8b9`, X stayed with the gu-levels equipment and crafting submenus in both orders. Back returned to the parent in one step. X opened Sunbreak once on the first native command, then both gu-levels pages remained reachable. The original two failures also exited cleanly, so check the active page as well as the log. The tested gu-levels build was the points variant with material bypass. Registration checks still exit 2 on development-only IDs. Review the reservations separately. No release entries were changed.

**宿主条件 / Host requirements**　原版 1.0-preview 在只有核心与双刀时通过菜单回归。Wine 下秘传珠的 WASM 回调需要 [Relink #118](https://github.com/MHRelink/MHGUXX-Relink/pull/118)。曾有一次回村退出先报 0 再报 20，计为失败。加上 [Relink #126](https://github.com/MHRelink/MHGUXX-Relink/pull/126) 后正反序均一次正常退出。团队快照重新构建后，在 bca55020 加两项修复的宿主上再次验证逆序回村和正序命中。

Stock 1.0-preview passed the two-module menu route. The 11-module run needed the WAMR fix above on Wine. One late failure logged code 0 followed by 20. Both orders closed normally with the additional exit change. Rebuilt this snapshot and repeated the reversed village route and forward hit test on bca55020 with both changes. Native Windows, Android hardware, online play, other gu-levels variants and the full move sets of other weapons remain untested.
