# 边境六项讨伐任务 · FZ Monters 2027.01.01

在 MHGU 1.4.0 的集会酒馆选择「任务柜台 → 旧时代怪物」。启用 `hunt-collections` 1.3.0 和下列三个模块。两种司银龙共用一个模块，三种眠鸟共用一个模块。凍王龍的「雪山冻王」跟随原版任务 11408 开放。

[构建说明](../../shared/fz-monters/README.md) · [安装与换版](../../shared/fz-monters/docs/安装与切换.md) · [登记快照](../../catalog/monster-ports.json) · [兼容报告](../../REPORT.md)

| 任务 | 任务号 | 物种 | 位置 | 素材 ID | 运行模块 |
|---|---:|---:|---|---|---|
| G★1 雪山流银 | 11914001 | 330 | 雪山 8 区 | 23140–23144、23146–23156 | [mhfz-em140 0.8.0](../../sources/mhfz-em140/) |
| G★4 圣域的银刃 | 11914002 | 586 | 圣域 1 区 | 23145、23157–23171 | [mhfz-em140 0.8.0](../../sources/mhfz-em140/) |
| G★1 树海的催眠曲 | 11974001 | 174 | 树海 7 区 | 23200–23229 | [hypnoc-forest 0.4.0](../../sources/hypnoc-forest/) |
| G★2 树海的苍蓝求偶歌 | 11974002 | 430 | 树海 7 区 | 23230–23241 | [hypnoc-forest 0.4.0](../../sources/hypnoc-forest/) |
| G★3 银羽掠过树海 | 11974003 | 686 | 树海 7 区 | 23249–23259 | [hypnoc-forest 0.4.0](../../sources/hypnoc-forest/) |
| G★4 雪山冻王 | 11915001 | 150 | 雪山 8 区 | 23260–23275 | [mhfz-em150 0.1.0](../../sources/mhfz-em150/) |

## 登记补丁

本分支的兼容快照按以下三个补丁应用后的结果生成。原始基线为 Monster-Ports 的 `73e0917bbc25ba66c3320ab9fd31f36c984e8d65`。只改动六份 `port.json`。兼容仓库通过 `port` 引用快照，副形态不另占运行目录。这里的登记不代表 Monster-Ports 主线已经合入。

1. [预留凍王龍](registration/01-reserve-em150.patch) 登记物种 150、图标 19850、任务 11915001、报酬 715001 / 815001 / 915001、16 项素材和 0–4 级报酬表。
2. [补齐五个已有形态](registration/02-existing-materials.patch) 保留司银龙既有 6 个 ID，新增 79 项素材并补齐三种眠鸟的报酬等级。
3. [启用凍王龍](registration/03-activate-em150.patch) 将新登记由 `reserved` 改为 `active`。酒馆现在有 12 条路由，其中 6 条由本套模块提供。

在兼容库根目录执行以下命令可用本地 Monster-Ports 克隆重建候选快照。请使用新目录。无需修改原克隆或推送任何分支。

```bash
git clone --local --no-hardlinks ../MHGUXX-Monster-Ports ../fz-ports-review
git -C ../fz-ports-review switch --detach 73e0917bbc25ba66c3320ab9fd31f36c984e8d65
git -C ../fz-ports-review apply --index "$PWD"/docs/fz-monters/registration/0*.patch
python3 -B ../fz-ports-review/tools/registry.py check --base HEAD
python3 -B tools/ports.py ../fz-ports-review
```

同步新上游快照时先检查这六份登记。另一个仓库尚未合入时，直接覆盖快照会丢失新增号段或凍王龍的关联。

## 掉落与运行范围

[稀有度参照](../../shared/fz-monters/src/shared/gu_profiles.py)按原服材料级别、用途和获取方式匹配 GU 原版材料。[权重计算](../../shared/fz-monters/src/shared/gu_balance.py)分配整数概率，保留每个可获得物品至少 1% 的机会。[掉落生成器](../../shared/fz-monters/src/shared/frontier_loot.py)写入 31 组、183 条记录，涵盖 101 种素材。每组权重之和为 100%。

| RARE 9 素材 | 每次本体剥取 | 指定部位报酬 | 每次基本报酬 |
|---|---:|---:|---:|
| 冻王龙的稀宝玉 | 2% | 破角 4% | 1% |
| 司银龙的激流玉 | 2% | 无 | 1% |
| 眠鸟的豪嘴 | 5% | 破嘴 30% | 1% |

三个战斗模块均提供 WASM 和 Windows x64 原生 ABI 17 两种构建。每个运行目录只安装其中一种。酒馆仍使用原有七处挂钩。兼容工具用 `--installed` 可读取实际后端。没有安装清单时默认按 WASM 计算，不推定已安装的 DLL 或宿主导出。

2027.01.01 的离线测试使用 MHGUXX-Relink 1.1-preview，在 Wine 11 运行原生版、Proton Experimental 运行 WASM 版。两个版本各 6 条任务通过柜台、进场、辅助结算和报酬领取。另进行了 42 次本体剥取、跨版本读档及受控的部位报酬、落物与断尾测试。部位破坏由测试工具模拟。未覆盖全程自然讨伐、任意第三方混装、联机或 Android 真机。凍王龍动作 190–195 因轨道不兼容未移植。

回退时退出游戏并备份存档，将整套四个目录移出加载路径，再恢复原先配套的模块、酒馆表和对应存档。保留个人修改的酒馆路由，勿在旧版直接覆盖保存含新增物品的进度。
