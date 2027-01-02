# 边境六项讨伐任务 · FZ Monters 单 WASM 1.2.0

将一个 ZIP 内的 `mhfz-em140/` 1.2.0 和 `hunt-collections/` 1.3.0 放进 `runtime_mods/`，在 MHGU 1.4.0 的集会酒馆选择「任务柜台 → 旧时代怪物」。三个战斗控制器共同使用[一个 WASM 入口](../../shared/fz-monters/src/combat/main.c)。原版酒馆仍独立加载。凍王龍的「雪山冻王」跟随原版任务 11408 开放。

**更新前移出旧 `mhfz-em140/`，并停用 `hypnoc-forest`、`mhfz-em150` 和过渡版 `fz-monters`。** 现有 `frontier-five` 2.2.1 通过可选依赖 `mhfz-em140 >=0.8.0` 识别六项任务包中的司银龙素材。武器和 ZX 配方仍归武器包所有。

六只怪物会自动锁定同区猎人，无需开关键，不影响玩家镜头。新版补齐冻王龙的冰墙与落冰、两种司银龙的银池与刃痕，以及三种眠鸟的睡眠雾。兼容宿主可直接绘制主体。额外的冰晶、雾气和飞溅需要在 Relink 开启 Effekseer Vulkan 后端。详见[特效范围与限制](../../shared/fz-monters/docs/特效还原.md)。

[构建说明](../../shared/fz-monters/README.md) · [安装与换版](../../shared/fz-monters/docs/安装与切换.md) · [登记快照](../../catalog/monster-ports.json) · [兼容报告](../../REPORT.md)

| 任务 | 任务号 | 物种 | 位置 | 素材 ID | 源码与独立版登记 |
|---|---:|---:|---|---|---|
| G★1 雪山流银 | 11914001 | 330 | 雪山 8 区 | 23140–23144、23146–23156 | [mhfz-em140 0.8.0](../../sources/mhfz-em140/) |
| G★4 圣域的银刃 | 11914002 | 586 | 圣域 1 区 | 23145、23157–23171 | [mhfz-em140 0.8.0](../../sources/mhfz-em140/) |
| G★1 树海的催眠曲 | 11974001 | 174 | 树海 7 区 | 23200–23229 | [hypnoc-forest 0.4.0](../../sources/hypnoc-forest/) |
| G★2 树海的苍蓝求偶歌 | 11974002 | 430 | 树海 7 区 | 23230–23241 | [hypnoc-forest 0.4.0](../../sources/hypnoc-forest/) |
| G★3 银羽掠过树海 | 11974003 | 686 | 树海 7 区 | 23249–23259 | [hypnoc-forest 0.4.0](../../sources/hypnoc-forest/) |
| G★4 雪山冻王 | 11915001 | 150 | 雪山 8 区 | 23260–23275 | [mhfz-em150 0.2.0](../../sources/mhfz-em150/) |

凍王龍的[六段受冻动作](../../sources/mhfz-em150/README.md#六段猎人受冻动作)已并入两种整合包，无需单独更新。请使用 [MHGUXX-Relink f937972f](https://github.com/a3905579045-alt/MHGUXX-Relink/commit/f937972f7d74fa47bf6d2605a903dc1b1f914beb) 或具备相同原地反应接口的宿主。旧宿主仅支持抓取轨道时，请继续使用凍王龍 0.1.0。

## 物种、头像与报酬

下表每行对应一个形态。三种眠鸟共用地图 78。两种司银龙共用一个运行模块，标准种沿用物品 23140–23144，辿异种沿用 23145。六项任务所用的 101 个素材编号只登记一次。

| 形态与登记 | 任务头像 | 开放条件跟随的任务 | 专用报酬编号 |
|---|---:|---:|---|
| [司银龙](../../sources/mhfz-em140/ports/mhfz-em140/port.json) | 19841 | 11106 | 714001、814001、914001 |
| [辿异种司银龙](../../sources/mhfz-em140/ports/mhfz-em140-zenith/port.json) | 19842 | 11408 | 714002、814002、914002 |
| [眠鸟](../../sources/hypnoc-forest/ports/hypnoc-forest/port.json) | 19774 | 11106 | 774001、874001、974001 |
| [苍眠鸟](../../sources/hypnoc-forest/ports/mhfz-em078/port.json) | 19778 | 11203 | 774002、874002、974002 |
| [苍白眠鸟](../../sources/hypnoc-forest/ports/mhfz-em082/port.json) | 19782 | 11302 | 774003、874003、974003 |
| [凍王龍](../../sources/mhfz-em150/ports/mhfz-em150/port.json) | 19850 | 11408 | 715001、815001、915001 |

## 资源登记

| 正式模块 | RomFS 文件 | 怪物与任务 ARC | 新增或改动的成员路径 |
|---|---:|---:|---:|
| [三种眠鸟](../../mods/hypnoc-forest/mod.json) | 130 | 6 | 63 |
| [两种司银龙](../../mods/mhfz-em140/mod.json) | 24 | 4 | 50 |
| [凍王龍](../../mods/mhfz-em150/mod.json) | 12 | 2 | 23 |
| 合计 | 166 | 12 | 136 |

[核对工具](../../shared/fz-monters/verify_archives.py)按成员名和类型比较构建输入与两版成品，登记时按同一 ARC 内的路径去重。六条任务都沿用原版报酬表 530034，该表未改动。原样复制的树海文件只登记外层路径。单独退役某个形态后，兼容检查排除它的专用 ARC，预留检查继续保护原编号和成员路径。

## 登记补丁

本分支的兼容快照按以下三个补丁应用后的结果生成。原始基线为 Monster-Ports 的 `73e0917bbc25ba66c3320ab9fd31f36c984e8d65`。只改动六份 `port.json`。兼容仓库通过 `port` 引用快照，副形态不另占运行目录。这里的登记不代表 Monster-Ports 主线已经合入。

1. [预留凍王龍](registration/01-reserve-em150.patch) 登记物种 150、图标 19850、任务 11915001、报酬 715001 / 815001 / 915001、16 项素材和 0–4 级报酬表。
2. [补齐五个已有形态](registration/02-existing-materials.patch) 保留司银龙既有 6 个 ID，新增 79 项素材并补齐三种眠鸟的报酬等级。
3. [启用凍王龍](registration/03-activate-em150.patch) 将新登记由 `reserved` 改为 `active`。2027.01.01-toa.1 整合包的酒馆表有 12 条路由，其中 6 条由本套模块提供。

在兼容库根目录执行以下命令可用本地 Monster-Ports 克隆重建候选快照。请使用新目录。无需修改原克隆或推送任何分支。

```bash
git clone --local --no-hardlinks ../MHGUXX-Monster-Ports ../fz-ports-review
git -C ../fz-ports-review switch --detach 73e0917bbc25ba66c3320ab9fd31f36c984e8d65
git -C ../fz-ports-review apply --index "$PWD"/docs/fz-monters/registration/0*.patch
python3 -B ../fz-ports-review/tools/registry.py check --base HEAD
python3 -B tools/ports.py ../fz-ports-review
```

同步时，兼容工具先核对[旧版登记差异](../../catalog/port-supplements.json)和本库六份正式登记。输出中的 `SUPPLEMENT` 表示该形态仍用本库交付数据补齐。凍王龍在移植库中尚未登记或仅预留时，本库仍检查已交付的 0.2.0。遇到其他负责人、不同编号或未核对的改动会停止。移植库合入一致的登记后，在复核快照时移除对应补充项。这个过程只读取移植库。

## 掉落与运行范围

[稀有度参照](../../shared/fz-monters/src/shared/gu_profiles.py)按原服材料级别、用途和获取方式匹配 GU 原版材料。[权重计算](../../shared/fz-monters/src/shared/gu_balance.py)分配整数概率，保留每个可获得物品至少 1% 的机会。[掉落生成器](../../shared/fz-monters/src/shared/frontier_loot.py)写入 31 组、183 条记录，涵盖 101 种素材。每组权重之和为 100%。

| RARE 9 素材 | 每次本体剥取 | 指定部位报酬 | 每次基本报酬 |
|---|---:|---:|---:|
| 冻王龙的稀宝玉 | 2% | 破角 4% | 1% |
| 司银龙的激流玉 | 2% | 无 | 1% |
| 眠鸟的豪嘴 | 5% | 破嘴 30% | 1% |

### 1.2.0 单 WASM 验证

[合并版登记](../../mods/mhfz-em140/mod.json)使用 `unified_wasm` 引用三个版本固定的独立组件。全库扫描和预留沿用原归属，每项只计一次。运行 `python3 -B tools/compat.py --installed 运行模组目录` 时，工具按版本、后端、入口和互斥声明识别合并版，对 166 条资源路径和 12 个怪物与任务 ARC 中的 136 条成员路径做登记冲突检查。实际文件请另用打包校验与 ARC 核对工具比对。只给 `--mods` 且没有安装清单时按独立版计算。F1 快照按版本和后端识别，提供安装目录时还会核对入口。合并版采样增加的内容需要先确认归属，草稿保留各组件原登记。

本次只更新合并版。三个独立版的登记、任务、素材和 ARC 占用不变。使用 [Relink 4671b272](https://github.com/a3905579045-alt/MHGUXX-Relink/tree/4671b27290944e7595393b7e3caafe2c8776b958) 和 217 项本地输入从本库源码重建，ZIP 与本地交付包逐字节相同。SDK 检查为 0 错误、0 警告。联合 WASM 测试覆盖六只怪物和四个猎人槽位，WAMR 执行了 8,914 次回调。

在 Wine 11 下使用独立存档副本、`hunt-collections` 1.3.0 和 `frontier-five` 2.2.1。两种设置都加载 3 个模块、0 失败，ZX 防具配方启用，正常退出。

| 启用顺序 | 宿主实际顺序 | 本次观察 |
|---|---|---|
| mhfz-em140 → hunt-collections → frontier-five | 同左 | 酒馆显示 6/6 条任务，G★1 到 G★4 分别为 2、1、1、2 条 |
| frontier-five → hunt-collections → mhfz-em140 | hunt-collections → mhfz-em140 → frontier-five | 快速进入 11914002，辿异种司银龙锁定猎人，场景提交成功并开始攻击 |

另在 Linux Vulkan 下以正式战斗包单独进入 11915001，确认冻王龙锁定猎人。未测试其他特效模组同时占用播放端口、原生 Windows、Android 真机、实际联机、锻造或完整结算。

### 历史单 WASM 1.0.0 验证

Wine 11 下使用独立存档副本和 `frontier-five` 2.2.1 测试。两种启用顺序均加载三个模块，怪物与武器登记成功，武器识别外部司银龙素材并启用 ZX 配方。酒馆保留七个原挂钩，四个星级分别显示 2、1、1、2 个任务。

| 启用顺序 | 宿主实际顺序 | 核对内容 |
|---|---|---|
| mhfz-em140 → hunt-collections → frontier-five | 同左 | 六个任务的列表和图标 |
| frontier-five → hunt-collections → mhfz-em140 | hunt-collections → mhfz-em140 → frontier-five | 柜台接取 11915001 并进入猎场 |

另用快速出发逐一进入六个任务，核对控制器启动、三种眠鸟的眠弹命中、两种司银龙和凍王龍的特效与攻击。新旧战斗模块同开时两个顺序都会拒绝加载合并版，停用旧版后恢复。未覆盖完整结算、实际锻造、原生 Windows、Android 真机或联机。

### 历史独立版 0.2.0 离线混装验证

在 Wine 11 下用 Windows x64 宿主、独立游戏目录和存档副本进入「雪山冻王」。按以下两种顺序分别加载四个模块。表中每格覆盖两场自然选招，记录一次深冻恢复与一次提前挣脱。未命中指定冰攻击的进场不计入动作验证。

| 加载顺序 | Windows x64 | WASM |
|---|---|---|
| hunt-collections → hypnoc-forest → mhfz-em140 → mhfz-em150 | 两条分支通过 | 两条分支通过 |
| mhfz-em150 → mhfz-em140 → hypnoc-forest → hunt-collections | 两条分支通过 | 两条分支通过 |

八场均核对了加载顺序、三个战斗模块的内容注册、任务号 11915001 和 187 个运行文件。四个模块全部加载，游戏正常退出。另有八场受控检查覆盖六个攻击行、怒态冷气和摇杆挣脱。两版整合包从本库源码独立重建后，均与测试成品逐字节一致。

与 0.1.0 相比，每版只变更凍王龍目录的控制器、`mod.ini`、`content.json` 和 `frost.bin`。六条任务、101 种素材、酒馆表及其余五只怪物的文件保持不变。旧六怪包使用相同后端升级时，升级工具会备份并替换凍王龍目录，保留个人酒馆登记。

### 历史验证与回退

旧版 2027.01.01（凍王龍 0.1.0）的离线测试使用 MHGUXX-Relink 1.1-preview，在 Wine 11 运行原生版、Proton Experimental 运行 WASM 版。两个版本各 6 条任务通过柜台、进场、辅助结算和报酬领取。另进行了 42 次本体剥取、跨版本读档及受控的部位报酬、落物与断尾测试。部位破坏由测试工具模拟。本版未重复全部任务的结算和跨版本读档测试。未覆盖全程自然讨伐、任意第三方混装、原生 Windows、联机或 Android 真机。

回退时退出游戏并备份存档，将整套四个目录移出加载路径，再恢复原先配套的模块、酒馆表和对应存档。保留个人修改的酒馆路由，勿在旧版直接覆盖保存含新增物品的进度。
