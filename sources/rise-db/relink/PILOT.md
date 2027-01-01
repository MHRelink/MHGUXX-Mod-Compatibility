# 双刀规则接入 / Dual Blades rules pilot

`rise-db` 2.3.0 · [sunbreak-core 0.1.0](https://github.com/MHRelink/MHGUXX-Sunbreak/tree/cb8966500d1292f00737ea03a6179aec02c55ab6) · [协议 / Contract](https://github.com/MHRelink/MHGUXX-Sunbreak/blob/cb8966500d1292f00737ea03a6179aec02c55ab6/docs/pilot.md)

## 范围 / Scope

双刀保留 22 个 Hook 和 13 处补丁，核心没有战斗 Hook。新增的是可选原生服务查询和每场任务的有效规则。保留双刀的个人设置。只在玩家选用核心等级时读取全部十个值，零级不回填。未接入的武器沿用自己的选择。

The weapon retains 22 hooks and 13 patches. The core has no gameplay hooks. The optional native query supplies rules for one hunt. The personal weapon settings remain separate. Explicit levels include zero. Other weapons retain control.

## 本地复验 / Local checks

在此目录下运行，提供完整 SDK 和临时目录。完整工作区可直接使用 work.py 创建的目录。独立检出先创建空的临时目录及下述标记。测试不读玩家存档。

Run here with the full SDK and a disposable directory. Full workspaces can reuse a work.py task. For an independent checkout, create a new scratch directory and marker as shown. Tests use synthetic records.

```bash
run="$(mktemp -d)"
touch "$run/.mhgu-task"
db=01_plugins/rise_dual_blades
tests="$db/验证/v2.3-Relink"
python3 -B "$tests/guest_rules.py" "$run"
gcc -std=c11 -Wall -Wextra -Werror -I"$MHGU_RELINK_SDK/runtime" -I"$db" "$tests/client_test.c" -o "$run/client"
"$run/client" no-export
"$run/client"
```

[客机检查](01_plugins/rise_dual_blades/验证/v2.3-Relink/guest_rules.md)覆盖本地开关、角色切换、出发锁定、受击、技能、狩技与 SP 的链式放行。客户端检查缺少宿主导出、服务消失、结构过短、版本不兼容、角色不符、缺少出发序号、全零和非法等级。

Guest checks cover local settings, hunter changes, snapshots, hit routing, skills and chained Art/SP queries. Client tests cover missing exports, changing providers, short tables, incompatible ABI, wrong slot, missing departure ID, explicit zero and invalid levels.

## 隔离实测 / Isolated runs

Linux + Wine，Windows x64 Relink 1.0-preview，MHGU 1.4.0，任务 636，辅助站位，目标 60 FPS。每场新建测试角色与独立加载表。双刀与核心两端编译和静态检查完成，Android 实机、联机和全部技能倍率待验。

Windows x64 Relink 1.0-preview under Wine on Linux with MHGU 1.4.0, quest 636, assisted placement, 60 FPS target. Each run used a fresh hunter and private load order. Both targets built and passed static checks. Android devices, multiplayer and exhaustive skill scaling remain untested.

| 场景 / Scenario | 结果 / Result |
| --- | --- |
| 单装开启、联动本地关 / Local on vs linked with local off | 11 次输入相对帧一致，两场目标 2940 → 2920，各 15 次掉血采样 / Same relative inputs, same HP endpoints and 15 HP drop samples each |
| 单装关、GU 经典 / Local off vs Classic | 同一组 GU 动作槽 2、1、104、101，保留两个狩技绑定 / Same GU slots and two bound Arts |
| 核心优先、武器优先 / Both orders | 两场疾替猎人体力 100 → 88，狂化 2 / Same HP endpoints with Berserk 2 |
| 本地有狂化，外部全零 / Local Berserk, explicit zero | 曙光动作保留，体力 100 / Moves active, HP stayed at 100 |
| 村里保存四次 / Four town saves | 双份记录均有效，个人技能 0x2c20 不变 / Both records valid, personal mask unchanged |
| 重启后读取实际保存记录 / Relaunch with UI saves | 第 3 次保存为连击 3、合气 0，重启进入相同配置。第 4 次交还本地后恢复 GU / Revision 3 applied Burst 3 and Redirection 0, revision 4 restored local GU |
| 五模块正、逆序 / Five modules in both orders | 两次各 59.9 FPS，目标 2940 → 2913、2914，斩味 200 → 167、165 / Both sampled 59.9 FPS, target and sharpness decreased |

五模块顺序为 `rise-db`、`sunbreak-core`、`rise-hammer` 0.9、`rise-sharpness` 1.1.2、`asong-hp` 1.0.0，另场完全反转。双刀动作和血条可见，大锤初始化并放行双刀，未测试大锤招式。两场掉血采样次数不同，不能据此推断伤害完全一致。唯一短路为斩味条 0x00c4fc9c。对应[绘制代码](../../rise-sharpness/relink/01_plugins/sharpness_hud/runtime/sharp.c#L86-L132)仅在自身节点 0x5201–0x520a 调用跳过。日志未区分具体分支，未发现双方抢写。所有场次正常退出。

The five modules above ran in the listed and reverse order. Dual Blades and the HP bar were visible. Hammer initialized and yielded to Dual Blades. Hammer moves were outside this test. Different HP drop counts preclude a damage parity claim. The only short-circuit came from the sharpness mod’s own HUD node filter. Logs do not distinguish the specific skip branch. No competing writes were reported. All runs exited normally.

加载计划接受两种顺序。对正式登记运行 `compat --enabled --installed` 返回 2，原因是核心仅有开发预留，双刀和大锤的现场版本高于登记的 2.2.0、0.8.9。未为消除提示而改写正式记录。这里只记录抽测结果。

Both load plans succeeded. The installed-profile comparison with the release catalog returned 2. The core has a development reservation only. Dual Blades and Hammer differ from catalog versions 2.2.0 and 0.8.9. Release records remain unchanged. These results cover only the tested combinations.
