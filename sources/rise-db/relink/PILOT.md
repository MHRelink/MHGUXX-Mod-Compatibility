# 曙光双刀接入 / Dual Blades integration

## 现行开发预留 / Current development reservation

### 原生菜单与共用技能 / Native menus and shared skills

配套 [核心 PR 16](https://github.com/MHRelink/MHGUXX-Sunbreak/pull/16) 与 [接入说明](https://github.com/MHRelink/MHGUXX-Sunbreak/blob/36297a17ea4b1c39c9f3304ba29b3393414d4e1b/docs/shared-skills.md)。配装构建 2.9.0 和双刀 3.7.0 的开发快照，使用 Relink 51eda017。双刀负责风格、朱苍书输入及偏好保存，核心仅显示替换技。道具箱装备前三行和个人组合四行按 A 直达，Y 再 A 进入 GU。新增 +0x7182f4 AROUND 0 仅响应本机曙光双刀对应命令，其他情况放行。已确认方案出发时锁定，回村切回 GU 后不再接管。

The optional sunbreak.skills ABI 1 shares armor, talisman and jewel points without inheriting DB weapon effects. Each weapon supplies its own stats and owns its triggers. Only W11 takes over combat. The W12 probe is read-only and works without rise-db. Keep sunbreak_api.h and sunbreak_effects.h aligned with the pinned core via tools/weapon_headers.py.

Linux Wine / Windows x64，60 fps，13 场隔离复测。双刀与核心正反序、笛棍混装、无核心和无配装均正常退出。切回公会再出发，斩味恢复 200/200，技能 31 原位仍为 1。147 项等级上限覆盖 14 类武器，不代表全部实战效果。Android ARM64 仅构建。英文游戏界面、秘传珠未验。



狂化奋斗续航（核心 2.5、双刀 3.3）
钢壳的恩惠 3 级以上，喝下 GU 活力剂后，钢壳基础回复从每秒 1 点提升至 2 点。只在原生药效期间生效。体力回复量提升 3 级和苍书狂化修正后，平均每秒回复 1.95 点。狂化 2 级未受击时每秒消耗 2 点。受击会加快消耗，必要时切回朱书重置。活力剂不增加气血吸血量，也不为气血觉醒提供进度。
气血只接受本机可确认的单独结算。每次双刀读取前若有多次命中，只取首个命中已破坏部位的有效失血量。冷却 0.2 秒内的后续命中不会补发。无法拆分的合并结算跳过，狂龙症仍累计可归属的动作值。

Berserk and Strife sustain (core 2.5, DB 3.3)
With Kushala Blessing 3+, a GU Immunizer doubles passive recovery while its native timer is active. Recovery Up 3 and blue Berserk yield 1.95 HP/s against 2 HP/s base drain at Berserk 2. Swap back to red after taking damage to reset faster drain. Immunizer neither boosts Blood Rite nor charges Awakening.
Per DB poll, only the first confirmed local hit on a previously broken part supplies Blood Rite. Hits inside the 0.2 s cooldown are discarded. Ambiguous aggregates remain excluded. Frenzy retains all attributable motion values.

破坏王、气血与气血觉醒（核心 2.3、双刀 3.2）

破坏王使用 GU 的部位判定。1/2/3 级分别按 1.10/1.20/1.30 结算可破坏部位的积蓄，怪物体力伤害不变。前两级需要 Relink 的浮点返回值接口与可归属的命中，特殊怪物和合并命中未完整验证。原生破坏王只经过一次技能查询判定。接入时双刀自行处理体力回复量提升，原生回复强化关闭。
气血只算本机单次确认命中前已破坏的部位。对应部位的破坏表门槛、独立破坏阶段或同步确认的破坏标记可作为依据。普通硬直不算。按实际失血的 3/6/10% 回复，间隔 0.2 秒。先乘回复量提升的 1.1/1.2/1.3，再乘狂化苍书的 0.75。
气血觉醒累计上述修正后、体力上限截断前的吸血。满血也计入，钢壳、药物和普通回复不计，劫血来源见下文。累计 50 点后攻击和属性各加 5/5/15，累计 150 点后改为攻击加 10/20/40、属性加 10/20/30。各档持续 30 秒，升档重计，满档不续。仅元素攻击获得属性加成。任务结束清空。

Partbreaker, Blood Rite and Blood Awakening (core 2.3, DB 3.2)

Partbreaker uses GU's eligibility and a single skill answer. Eligible part damage scales by 1.10/1.20/1.30 without increasing HP damage. Ranks 1–2 need the RM float result API and attributable hits. Special monsters and aggregated hits have limited coverage. DB owns Recovery Up while linked.
Blood Rite requires a confirmed local hit on a previously broken part. Use species thresholds, independent stages or confirmed break flags, never a flinch alone. Recover 3/6/10% of HP lost every 0.2 s at most. Apply Recovery Up and then blue Berserk ×0.75.
Blood Awakening counts modified drain before the HP cap, even at full HP. Potions and passive healing do not count. At 50 HP gain 5/5/15 raw and element. At 150 replace with 10/20/40 raw and 10/20/30 element. Each stage lasts 30 s. Promotion restarts the timer, further drain at stage two does not. Elemental hands only for element. Reset at quest end.

RM ABI 1 · SbBloodSnapshot extends SbDragonSnapshot with SB_BLOOD_TAG and rank 0–3. Short replies retain the earlier fields. The paired client requires Blood Rite, packs rank into bits 11–12 of its private vital word and masks Bloodlust separately. Core +0x6c208 AFTER 40 uses rm_native_call_f32_get/set during the local game.hit.settle scope. No saved skill bits, part HP or equipment writes.

天衣无缝、风绕、粉尘绕与狂龙症【翔】（核心 1.7、双刀 2.8）
天衣无缝从首次确认命中大型怪物起算。保持近身，1 级约 30 秒、2 至 3 级约 15 秒启动。双刀动作耐力消耗减半，减免一次受击伤害，切书回复最多 50 点斩味。3 级免耐力与命中斩味消耗，切书清除五属性异常、毒、裂伤和爆破。因祸得福只在检测到异常解除时刷新 30 秒，不叠层。普通红血与钢壳回复切换时重新计时。远离目标或被击飞会失效。
风绕沿用双刀已有铁虫丝技计时与 20、40 次命中档位。粉尘绕按本机可归属的 75、56、38 次命中蓄满，橙粉 20 秒、蓝粉 10 秒。橙粉受击吹飞时、蓝粉下次命中时向 GU 提交一次伤害。以出发配装攻击力的 30% 或 125% 计算，仍受任务防御影响。多目标按最近命中的一只结算，不模拟范围爆炸或粒子。狂龙症【翔】须配合【蚀】，克服后新增独立第四格翔虫，持续 30、60、90 秒，连续收刀 1、3、3 秒后消失。

Heaven-Sent, Wind Mantle, Powder Mantle and Frenzied Bloodlust (core 1.7, DB 2.8)
Stay near the last confirmed large monster after landing a hit. Heaven-Sent activates in 30/15/15 seconds. It halves DB stamina costs and one incoming hit. Swapping restores up to 50 sharpness. Rank 3 prevents stamina and melee sharpness loss and clears elemental blights, poison, bleed and blast on swap. Coalescence refreshes a single 30s window on observed recovery. Red health and Kushala restart their timers on transition. Distance and knockback cancel it.
Wind Mantle reuses DB Silkbind recovery at 20/40 hits. Powder Mantle needs 75/56/38 attributed hits. Orange lasts 20 seconds and triggers on damaging knockback. Blue lasts 10 seconds and triggers on the next hit. One GU damage request uses 30% or 125% of departure attack before quest defense. Only the last target is considered. No area blast or particle effect. Overcoming Bloodlust opens a fourth independent Wirebug slot for 30/60/90 seconds with Frenzied Bloodlust. Sheathing for 1/3/3 seconds removes it.

SbMantleSnapshot is optional. The weapon consumes confirmed contact counts once via SB_MANTLE_POLL. No new hook. The core suppresses the local melee cost at the existing EDGE_CHANGE scope before checking other savings. DB uses the existing damage callback, clears the low ten elemental blight bits at actor+0x2850 on rank 3 swaps, and grants its own fourth wire timer. A burst sets status+1092 pending and submits damage via +0x9d6f8. No direct enemy HP writes. gu-levels shares damage BEFORE 0 and settlement AFTER 0. Unattributed bursts do not feed the contact counter.

### 生存技能 / Survival skills

双刀配装的生存技能（核心 1.6、双刀 2.7）
钢壳的恩惠 3 级起每秒基础回复 1 点，普通红血、感染及伏魔期间暂停。回复速度只加快普通红血回复。体力回复量提升按 10%、20%、30% 修正，狂化再乘 75%，保留小数。气血（血气）按破坏部位实际失血的 3%、6%、10% 回复，间隔 0.2 秒。只认本机单次明确命中和已确认的破坏阶段，普通怯硬不触发。部分怪物的专用、延迟破坏标记及合并命中可能漏判。
狂龙症【蚀】以首次可归属的大型怪物命中模拟进入战斗。感染每秒扣 1 点，调整攻击、属性、异常、双刀耐力消耗及回避窗口。累计动作值 600 起，后续每次加 100，上限 1000。克服后回复红血，狂化时回满，触发因祸得福，获得 20/25/25 点会心，持续 60/60/90 秒。120 秒未克服则重置，尚未模拟发病惩罚。钢壳 4 级通过 GU 耐暑（16）抵御环境暑热，不免疫火属性攻击。

Survival skills with core 1.6 and DB 2.7
Kushala Blessing 3+ heals 1 base HP/s outside ordinary red recovery, infection and Dereliction. Recovery Speed accelerates ordinary red only. Recovery Up adds 10/20/30% before Berserk’s 0.75 multiplier. Blood Rite heals 3/6/10% of confirmed local damage on broken parts with a 0.2s cooldown. Ambiguous bundles, plain staggers and unverified species-specific breaks give no credit.
Bloodlust starts on the first attributed large monster strike. Infection drains 1 HP/s and affects attack, element, status, DB stamina costs and dodge timing. Overcome at 600 cumulative motion value, rising by 100 per clear up to 1000. This restores red health, fills the Berserk pool, triggers Coalescence and grants 20/25/25 affinity for 60/60/90s. A 120s timeout resets progress. Failed Frenzy penalties and Kushala heat immunity remain unimplemented.

Optional SbVitalSnapshot disables GU tiers 211, 213 and 214 for the linked client. RM game.hit.settle +0x97ddc BEFORE / AFTER 80 reads stage and confirmed motion / loss only. Shares the AFTER point with gu-levels (0). No monster writes. SB_VITAL_POLL drains a per-hunter queue and can signal a clear to Coalescence. The DB client owns temporary healing fractions, red recovery and infection. No save format changes.

[`sunbreak-core` v1.7-Relink](https://github.com/MHRelink/MHGUXX-Sunbreak/blob/3e5ec260e0f49553bcb6cc1167fd1ee9357b6032/docs/planner.md) + `rise-db` v2.8-Relink

沿用六个角色槽方案文件。出发时冻结已确认配装，双刀上报本机所有权后生效。回村先释放快照。无有效记录、其他武器或关闭风格时放行。只读 GU 装备，不改位图、GU 存档或个人双刀技能。使用 `sunbreak.rules` ABI 1，继续不发布绝对数值服务。

- `+0xe0b54` AFTER 40 接管本机原始基础数值，包括双属性类型与属性值，保留先行修改和后续道具增益。
- `+0xe0da0` AFTER 40 抑制装备位图原有效果，按曙光配装提供对应档位。没有原生位的虚拟结果保留。同位第三方加成不能可靠分辨。
- `+0x178030` AROUND 40 标记本机近战消耗范围，原函数返回后调整物理、属性倍率。属性会心复用会心抽值，GU 149 查询仍有效时跳过。后续改写会心可能使预判失效。
- `+0x29cdfc` AFTER 40 为本机曙光双刀返回斩味颜色，与 rise-sharpness 共用原生查询。按双刀和匠计算分段，接管时仅更新任务角色的当前值、上限和颜色。换回 GU 或失去归属时撤销。紫斩只校正属性比例，按扣斩前的颜色结算。
- `+0x2ad288` AROUND 40 只对上述命中的负斩味消耗判定免耗。保留 GU 基础成本，双刀按剩余实际消耗处理鬼人激化。
- `+0x2d6634` AROUND −40 在分段磨刀内部观察 GU 最终回复。仅完成磨刀后触发刚刃打磨。砥石使用高速化在初始化后设置角色磨刀动作的段数，保留更短路线。
- `+0x17885c` AROUND 20 沿用原会心链。本机命中时处理弱点特效、超会心、精神抖擞、钢魂和痛恨。临时会心只在仍为本模块写入值时还原。
- `+0x672b98`、`+0x67443c` AROUND 0 在本机配装生效时显示只读能力值和装备详情，Y 交还 GU。构建试点需要 `--planner` 和私有数据。

曙光双刀 v2.6-Relink 接入配装时，狂化、奋斗沿用双刀已有判定。业铠【修罗】朱书加攻击并减防御，苍书加属性并减五耐。伏魔耗命每秒扣 1 点，最低留 1 点，狂化仍可致死。实际扣满 50、100 点分别升档，切书请求回复 50、100 点后重置，受体力上限和狂化治疗修正限制。朱书增加属性和异常积蓄，苍书增加攻击。动态修正随战斗结算，静态预览不含临时加成。没有独立的噬生虫模型，双刀未追加眩晕效果。

With rise-db v2.6-Relink, planned builds reuse the existing Berserk and Strife checks. Mail of Hellfire trades defense for attack on Red and resistances for element on Blue. Dereliction drains 1 HP/s down to 1 HP. Berserk can still kill. At 50/100 actual HP drained, bonuses increase. Swapping resets the counter and requests 50/100 healing subject to the cap and Berserk. Red boosts element and status, Blue boosts attack. Static previews exclude transient changes. No Qurio models or extra stun on Dual Blades.

Optional SbSwapSnapshot extends the existing status tail. Policy bits 26–29 carry Mail and Dereliction. The local recovery timer at +0x279c is held above the next step only during drain with red HP. The existing collision scope restores defense and resistances only if still owned. No additional hook or persistent field.

[v1.4 开发 PR](https://github.com/MHRelink/MHGUXX-Sunbreak/pull/4) 双刀 2.5 从可选的 SbStatusSnapshot 读取攻势、状态异常必定累积。攻势按实际大型目标的毒、麻痹位生效。精准回避成功后在生成攻击时填补未抽中的异常手。单装时不启用。核心在原有近战输出记录毒来源，新增 `+0xa2388` AFTER 40 核对入队量与阈值，`+0xa2664` AFTER 40 只于原生毒跳后调整本次毒计时（状态块 +23720，4 字节浮点），不改怪物 HP、表或 GU 存档。多人及混合来源不作保证。

Linux/Wine 任务 636，火龙原毒 30 跳、霞皮 Lv3 为 60 跳，每跳 5。训练目标精准回避后看到两手分别毒与爆破，麻痹命中触发攻势。Android ARM64 仅构建。

DB 2.5 consumes the optional status tail on departure. The core uses two AFTER hooks to confirm local poison ownership and repeat a bounded number of whole intervals. GU still applies each tick. No new content IDs or save files.

[v1.3 开发 PR](https://github.com/MHRelink/MHGUXX-Sunbreak/pull/4) 毒、麻痹、睡眠与爆破强化分手计入基础查询。沿用 `+0x178030` AROUND 40，按本次命中已确定的异常位和有效数值应用累积时攻击强化，与种类珠合并调整一次物理倍率。双刀保留动作和鬼人倍率。没有新增入口、内容 ID、怪物写入、存档字段或强制依赖。诊断版的怪物端观察不随包交付。

v1.3 computes Poison, Paralysis, Sleep and Blast Attack per blade. Buildup Boost reuses the melee output and GU status decision, leaving the weapon in charge of motion scaling. No new registration, save fields or dependency.

[v1.2 开发 PR](https://github.com/MHRelink/MHGUXX-Sunbreak/pull/4) 沿用原配装指纹。Linux/Wine 任务 636，刻银灭刃匠 0 为 350、匠 5 为 400。消耗 321→320 的一击按紫斩结算，下一击为白斩。回村切 GU 后同进程再出发，HUD 恢复 200/200。泥＝细切匠 4 为 390。分段磨刀 v0.4 默认三段，Lv1 可能没有额外提速。

The core owns only the current local DB gauge during an active hunt (actor +0x2774/+0x2778 and +0x13f0). Colour queries feed the sharpness HUD. The sharpening action uses byte +7 after initialization. Other clients should leave Handicraft and the purple correction to the core. GU equipment, inventory, save structure and the weapon ABI are unchanged.

### 早期结算 / Earlier settlement tests

[v1.1 开发 PR](https://github.com/MHRelink/MHGUXX-Sunbreak/pull/4) 达人艺、利刃和刚刃打磨不复用满级 GU 映射。Linux/Wine 任务 636，隔离测试角色临时开启 GU 85、89 的位，两项查询均被抑制。分段回复 50→70→90→110 时不触发，磨完至 200 才启动 Lv1 保护，约 30 秒后恢复扣除。正序交付版混装双刀、自由幻化、曙光笛 v0.5、秘传珠点数版、凌光盾斧和分段磨刀，七模块正常加载退出。

v1.1 scopes savings to local melee costs. The sharpening callback runs inside progressive-sharpen so an early stroke cannot grant protection. No changes to the DB client, ABI or save format. Master's Touch uses the same positive-roll prediction as Critical Element. Later peer alterations to affinity remain a limitation.

### 过往验证 / Earlier tests

[v1.0 开发 PR](https://github.com/MHRelink/MHGUXX-Sunbreak/pull/3) 接入属性会心、属性弱特、属痛、破龙、破空、破流、破兽与破小，累计 13/25 种百龙珠。Linux/Wine 任务 636 火龙固定站位，单击实际扣血对照为属性弱特 27→29、属痛至三项叠加 16→19、破龙 12→13。双刀 v2.4、笛 v0.4、自由幻化、秘传珠点数版与核心正反序均正常退出。水栖正例、牙兽和小型仅做受控测试。

v1.0 adds an RM AFTER callback on the melee multiplier outputs. No writes to HP, affinity RNG or GU equipment. Seventeen eligible hits matched the subsequent crit result, including reversed five-mod order. Android build only. Unknown enemy IDs pass through. Ports sharing IDs inherit their categories.

历史记录 / Previous tests

v0.9 在原有基础查询与 host.frame 内计算血量、耐力、部分异常、套装与任务内计时效果。双刀继续处理鬼人激化、连击和奋斗，不重复叠加。25 种可选百龙珠已有 7 种接入，范围见上方源码。Linux/Wine 单人任务 636，风卷套与雷神龙珠切回 GU 后由 334 / 1012 恢复至 115 / 731。龙气活性、死里逃生与天魂组合受击后为攻击 361、龙 52、五耐性 50。

历史对照 v0.8 以 Relink f5de4fab 混装双刀、核心、free-transmog 2.0、rise-hh 0.1 和 gu-levels 0.9.28，按 gu-levels、rise-hh、free-transmog、核心、双刀的顺序加载，结算为 347 / 10% / 1012，龙 55。只验证此配装，不涵盖任意虚拟技能或联机。

The existing files, hooks and rules ABI remain unchanged. Lock committed gear on departure and activate only for the local DB owner. Replace unmodified base answers including both element types, suppress native equipment skills and supply mapped tiers. Keep peer-only skill answers and the affinity chain. Same-bit peers cannot always be distinguished. Return to town releases the snapshot. No changes to GU equipment, save records or private DB talents. Offline tests restored the standalone baseline after switching to GU, and the v0.8 five-mod comparison is retained above. v0.9 uses existing host.frame and query hooks for conditional bonuses and supports seven eligible Rampage jewels. No duplicate handling of Hellion, Burst or Strife. Status and Equipment Info reuse existing hooks for read-only inspection. Y returns control to GU. Build with `--planner` and local inputs.

## 历史预留 / Earlier reservation

`rise-db` v2.4-Relink + [`sunbreak-core` v0.4-Relink](https://github.com/MHRelink/MHGUXX-Sunbreak/tree/08f9aab8dd24ed3c449ad591f9e3d13b148d0ad6) · [接入设计与实测 / Integration and tests](https://github.com/MHRelink/MHGUXX-Sunbreak/blob/08f9aab8dd24ed3c449ad591f9e3d13b148d0ad6/docs/pilot.md)

同一双刀客户端单独工作。联动时由双刀原开关决定，核心只提供 `sunbreak.rules` ABI 1、十项等级和可选书页。选择 GU 风格或换武器后放行。旧的绝对数值服务保持缺席。核心读取当前 GU 装备，换装保留原生确认，外观由原模块管理。SB03 在模块目录按三个角色槽交替写入 loadout 文件，仅从有效 SB02 借用替换技。保留历史路径用于回退。

The existing weapon package retains its own style switch. Core follows local Sunbreak Dual Blades, supplies rules and optional scrolls, and leaves the absolute equipment service absent. GU confirms native item changes. Three per-slot pairs of SB03 loadout files stay under Core. Older paths remain reserved for rollback.

| MHGU 1.4.0 | 范围 / Ownership |
| --- | --- |
| +0xe0b54 AFTER 40 | 本机基础值，保留已被更改的结果 / Unmodified local base answers only |
| +0xe0da0 AFTER 40 | 替换原生发动技能，保留没有 GU 对应位的虚拟真值 / Substitute local tiers, preserve injected results without a native activation bit |
| +0x17885c AROUND 20 | 保留后续调用，弱点特效的临时修正在仍属本次命中时还原，超会心仅替换正物理基础倍率 / Continue chain, conditionally restore per-hit affinity, replace only the stock positive raw critical multiplier |

2027-01-01，Linux/Wine 运行 Windows x64 Relink f5de4fab，目标 60 FPS。按下文 11 项顺序及完全逆序混装，均加载 11、失败 0、单次正常退出。任务 636 辅助摆位，实际命中验证超会心与弱点特效。逆序第一轮只有超会心，重新摆位后复测两项都有。另测工房、读回、原生选装、风格往返，GUI 短路仅在对应操作。相同原生技能位的混用仍需按组合验证。Android ARM64 只完成构建和静态检查。

Windows x64 via Wine, 60 FPS target. Both orders of the eleven modules below loaded and exited cleanly. Assisted positioning with real inputs reached both critical branches, with a repeat for a weak point in reverse order. Separate runs checked crafting, reload, GU equipment confirmation and switching to Guild and back. Shared native bits still require per-build testing. Android ARM64 has build and static checks only.

---

## 历史验证 / Earlier pilot

以下为核心 v0.2-Relink 的历史记录。旧装备库、工票和分开的开关仅适用于该记录。

The catalog, tickets and separate toggles below refer to Core v0.2-Relink only.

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

毅力与裂伤（配装模式）
毅力 Lv.1、2、3 分别要求当前体力至少 80、72、64。每条命首次符合条件的致命直击保留 1 点，切书不刷新。苍书狂化优先，持续掉血不能触发毅力。
裂伤初始累积 15，上限 60。双刀攻击动作加 1，回避加 5，持续奔跑每两秒加 1。下一次有效直击一并结算，随后从零继续累积。保留 GU 的异常解除流程，解除时清空余量并强化回复 60 秒。天衣无缝 Lv.3 切书解除也能触发因祸得福。暂未显示累积条。

Guts and bleeding in planner mode
Guts requires 80/72/64 current HP at levels 1/2/3. The first qualifying lethal hit leaves 1 HP per life. Swapping scrolls does not refresh it. Blue Berserk takes priority and drain cannot trigger Guts.
Bleeding starts at 15 and caps at 60. Add 1 per DB attack action, 5 per evade and 1 per two seconds of running. The next damaging contact consumes the total once. GU handles cures. Clearing removes any balance and boosts recovery for 60 seconds. A Heaven-Sent 3 swap can also trigger Coalescence. No buildup gauge yet.

攻击与属性结算（配装 2.7 和双刀 3.5）
鬼人化【兽】只放大武器攻击的倍率部分，固定攻击单独加入。鬼人化、鬼人强化、奋斗和苍书业铠按本次命中的属性计算，强化的固定值、连击、龙气转换和气血觉醒在倍率后加入。旧核心没有提供分项数据时保留旧算法。建议两包一起更新。

Attack and element (Loadouts 2.7 with Dual Blades 3.5)
Feral applies to the weapon component before flat attack. Demon and Archdemon modes, Strife and blue Mail apply before flat element, Burst, Dragon Conversion and Blood Awakening on the current hand. Older providers retain the previous calculation. Update both modules together.

### 冰狼龙劫血挑战（可选，默认关闭）

另装团队冰狼龙 sunbreak-lunagaron 后，在村内用曙光双刀风格打开道具箱的「选择装备」，按 X 进入配装，按 Y 打开组合，向右切到第 2 页，按 X 后用 A 确认。重复操作可关闭。开关按角色在本次运行中保留，不写入存档。这是用于体验劫血的自定义挑战，只在冰狼龙任务 12000133 生效，其他 GU 怪物不变。

冰狼龙的有效直接攻击施加 20 秒劫血，再次命中刷新。红血优先消耗，暂停自然回复与钢壳回复。已识别的饮药动作按普通药 65%、秘药及远古秘药 45.5% 计算。直接攻击回复按本机实际造成的扣血计算，有红血时吸收 18%（上限 40），否则 9%（上限 15），无需破坏部位。劫血和气血各自间隔 0.2 秒，刻银灭刃的两种吸血均提高 10%，均可累计气血觉醒。天衣无缝 3 有效切书按剩余时间缩短 20%（10 秒间隔，移植暂定值），劫血真正结束时才触发对应的因祸得福。

### Optional Lunagaron Bloodblight challenge (off by default)

Install the team's sunbreak-lunagaron separately. In town with Sunbreak DB style, open Select Equipment at the item box, press X for the planner, Y for sets, then Right for page 2. Press X and confirm with A. Repeat to disable. This custom challenge applies only to quest 12000133, for the current character and session. No save changes. Other GU monsters are unaffected.

Damaging direct hits apply or refresh a 20-second timer. Red health drains first. Passive and Kushala healing pause. Recognized drinking actions restore 65% for regular potions or 45.5% for Max and Ancient Potions. Local damage restores 18% with red health (cap 40) or 9% otherwise (cap 15), even on intact parts. Bloodblight and Blood Rite each have a separate 0.2 s cooldown. Silver Slicers boost both by 10%. Both count toward Blood Awakening. An eligible Heaven-Sent 3 swap shortens the remaining timer by 20% at most once every 10 seconds (provisional port tuning). Coalescence from Bloodblight waits for actual expiry.

## 双刀战斗验收 / Combat verification

适用配装 v2.9-Relink 和双刀 v3.7-Relink。用隔离存档离线验证。怪物扣血、部位耐久、猎人实际回血、气血觉醒计数分开记录。普通关卡与冰狼龙挑战共用同一份双刀实现。

For Loadouts v2.9-Relink and Dual Blades v3.7-Relink, use an isolated offline save. Track monster HP, part durability, actual healing and Blood Awakening credit separately. The optional challenge uses the same weapon code as a normal hunt.

| 场景 / Case | 通过条件 / Expected result |
| --- | --- |
| 睡眠与麻痹 / Sleep and paralysis | 双刀交给 GU 结算全体防御率和状态。以 RM 最终扣血为准。入睡动作与实际唤醒分开检查。GU applies defense and status once. Check the first waking strike separately from hits during the transition. |
| 尾刀与尸体 / Finisher and corpse | 剩 4 点时只按实际扣掉的 4 点算吸血，尸体不提供吸血。Use the final loss of 4 on a 4 HP target. A corpse gives zero. |
| 同帧连击 / Multiple hits | 每个来源只取首次符合条件的本机命中。忽略归属不清、合并或重复结算。Each source takes the first eligible local loss. Ignore ambiguous, aggregate and duplicate settlements. |
| 破坏部位 / Broken parts | 破坏前劫血可吸血。破坏后气血可独立触发。冷却内不补发。Bloodblight can drain on intact parts. Blood Rite can join after the break. Discard hits during each cooldown. |
| 饮药与疾替 / Items and scrolls | 对比原生回复技能开关，核对饮药瞬间的差值。天衣无缝 3 缩短劫血，结束前不因劫血触发因祸得福。Compare HP deltas at the item callback with native healing on and off. A qualifying swap shortens Bloodblight. Its Coalescence trigger waits for expiry. |
| 力尽与切回 / Faint and return | 分别用三套原初预设力尽、回营、再进场。回村改公会双刀，再次出发确认 GU 原生技能和原斩味。Faint and re-enter with each of the three Primordial presets. After returning, choose Guild DB and depart again. Verify native skills and the original sharpness. |

回退时先回村切为公会双刀。需要停用配装时保留个人文件，仅停用 `sunbreak-core`，双刀仍可独立使用。若需回退两包，恢复测试前备份的模块与各自资源，不替换存档、启用列表或其他 MOD。

To roll back, return to town and choose Guild DB. Disable `sunbreak-core` to keep standalone Dual Blades and personal settings. To revert both packages, restore the backed-up modules and their own resources. Preserve saves, enabled order and other mods.
