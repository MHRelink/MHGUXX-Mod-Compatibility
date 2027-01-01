# 逍遥服离线导出插件

已有结果时，直接打开工程内的 `local/逍遥服/decoded/物品查询.html` 或 `物品名称表_简体.txt`。在 HTML 中搜索 `12826`、`GU 23260`、`冻王龙的冰鳞`、`11915001` 都可定位对应物品或任务。TXT 和 JSON 均为 UTF-8，CSV 带 UTF-8 BOM，Excel 或 LibreOffice 可按原列打开。

按「GU 稀有度」选择 RARE 4 至 9，可以配合任务筛选。绿色区域显示整合包的单次抽取权重，橙色区域显示原服对应等级的记录。稀有度所用的原版参照物和编号列在每项素材下。可对照本地构建生成的 `docs/稀有度与权重.md`查看同一稀有度在不同途径中的取样方法。

## 从本机启动器提取

插件 `fz.item-export 1.1.0` 使用 32 位 v2 启动器的 `mhf.dat-redirect` 资源服务和 `mhf.launch.v1` 启动生命周期。脚本只复制启动器和插件，使用临时 Wine 前缀并通过 Bubblewrap 关闭外部网络。读取完成后插件向宿主返回 6，在进入游戏前取消启动。全程无需登录。已有 `item-export` 目录时插件返回 71，脚本也要求选择新输出目录。

从组装后的本地工程根目录运行。仓库只含插件源码，首次使用请先编译。

```bash
bash tools/item_export/build.sh
bash tools/item_export/run.sh "$HOME/Downloads/Monster Hunter Frontier Online 逍遥服" "$HOME/逍遥服导出-新副本"
```

编译需要 Clang、llvm-dlltool、lld-link 和 Wine 开发头文件。运行需要支持 WoW64 的 Wine、Bubblewrap、Python 3.10 以上和本地 `mhfz-resource` 示例工具 `dump_decoded`。环境变量 `WINE_INCLUDE`、`WINE_SDK` 和 `DUMP_DECODED` 可分别指定路径。默认读取 `local/逍遥服/bin/dump_decoded`，该本地工具与完整导出均未装入源码 ZIP。脚本会核对已测试的启动器 SHA-256。OpenCC 用于简体转换和重新生成 GU 素材对照。

`mhfdat.bin` 和 `mhfpac.bin` 是必要输入。可用时也会保存 `mhfemd.bin` 与 `mhfsdt.bin`。插件输出在 `original/`，解包结果在 `plain/`，表格、查询页和数据库在 `decoded/`。

## 校验与重建

```bash
python3 -B tools/item_export/decode_dat.py --verify-only
python3 -B tests/check_export.py --client "$HOME/Downloads/Monster Hunter Frontier Online 逍遥服"
(cd local/逍遥服 && sha256sum -c SHA256SUMS)
```

`tests/check_export.py --root 新输出目录` 可针对新副本检查。此测试锁定当前客户端的物品、掉落、装备、PAC、GU 对照和数据库行数，并将构建使用的 101 条素材原始记录、掉落表和 EMD、SDT 与插件导出逐项比对。提供 `--client` 时还会核对凍王龍的 `dat/emmodel/em150.pac`。重新生成明文时，指定一个不存在的目录。程序仅使用两对 JSON 还原内容，再核对 SHA-256。

```bash
python3 -B tools/item_export/decode_dat.py --out local/逍遥服/decoded --rebuild /tmp/fz-restored
cmp /tmp/fz-restored/mhfdat.bin local/逍遥服/plain/mhfdat.bin
cmp /tmp/fz-restored/mhfpac.bin local/逍遥服/plain/mhfpac.bin
```

已有原始资源和明文时，可复制目录到新位置，按以下顺序重新生成各表。若不需要简体视图，可省略 `simplify_names.py`。最后一行仅在安装了 `playwright-core` 和 Chrome 时使用，可通过 `FZ_CHROME` 指定浏览器。

```bash
python3 -B tools/item_export/decode_dat.py
python3 -B tools/item_export/simplify_names.py
python3 -B tools/item_export/scan_pac_text.py
python3 -B tools/item_export/catalog.py --client "$HOME/Downloads/Monster Hunter Frontier Online 逍遥服"
node tests/check_catalog.cjs
```

要对比本次验收的输出，进入导出根目录运行 `sha256sum -c /path/to/verification/export-files.sha256`。完整工程内的这份校验清单只含相对路径和摘要。更换 OpenCC、SQLite 或生成页面的版本后，部分可读输出的字节可能变化。

上述命令默认更新 `local/逍遥服`。独立输出请指定 `decode_dat.py --dat 文件 --pac 文件 --out 目录`、`simplify_names.py --input 文件 --output 文件`、`scan_pac_text.py --input 文件 --text 文件 --json 文件` 和 `catalog.py --root 导出根目录 --client 客户端目录`。完整路径参数可通过各脚本的 `--help` 查看。

## 已验证的数据布局

| 文件 | 主要结构 | 当前版本统计 |
|---|---|---|
| DAT 0x59 | 物品记录、名称、消息、获取提示依次由头部 0xfc、0x100、0x12c、0xa40 指向。数量见 counts + 8，记录步长 36，说明索引为物品号加 24 | 16,701 个物品槽、142 条怪物说明 |
| DAT 装备 | 防具五部位、近战和远程按组单独编号，步长分别为 72、52、60。保留 122 个池外文本地址 | 90,521 个装备槽 |
| DAT 配方 | 0x34、0x38 是防具和武器生产，0x3c、0x40 是武器强化，0x4c 是防具等级表 | 6,034 条生产、21,789 条武器强化、49,277 条直接用料、68,725 条防具关联、4,855 张共享等级表、73,446 行等级用料 |
| DAT 掉落 | 0x120、0x124 分别指向剥取或拾取表、部位或捕获表。普通目录为 0x138、0x128，辿异目录为 0xac8、0xacc | 1,361 组剥取或拾取表、1,687 组部位或捕获表。177 个普通目录槽、28 个辿异目录槽，共 4,982 个非零索引 |
| PAC 0x0A | 称号、系统提示、通知、动作帮助、发型、委托、对话与资料页 | 423 条称号、607 条系统提示、181 条通知、100 条动作帮助、153 个发型、69 个委托槽、3,536 条对话、138 组壁纸及条件 |
| PAC UI | 界面文本指针与空槽保留原始顺序 | 1,378 张表、31,643 个槽，其中 29,538 个为非空文本 |

- 数据按 CP932 严格解码。DAT 和 PAC 主文本池分别有 140,886 和 29,054 条非空文本。每份 `*_sections.json` 保留原始头部及分区，未知字段以十六进制表示。PAC 的 `*_pointer_runs.csv` 与 `*_all_strings_heuristic.*` 是候选结果，后者的 34,895 项可能包含二进制误识别。
- 10 个特殊武器编号 30001–30010 未查到可信装备名，保留空值。32 条防具等级记录的用料高字节非零，查看 `raw_word` 与 `high_byte` 时请保留原数值。没有做技能或装饰品专项导出。
- 普通 G 级取槽 7，辿异种四星取槽 3。部位编号 128 对应捕获。六只怪物的目标表在 `target_loot.json` 中。原服掉落与 GU 的本体、断尾、落物、部位及基本报酬分别显示。网页只引用内嵌数据和同目录本地文件。
- 以 `materials.py --input 导出根目录/decoded --output 新目录` 可重建 `assets/frontier` 中的三个素材文件。其校验锁定当前 DAT。GU 获取方式由 `python3 -B tools/material_guide.py` 从已构建任务读取，查询页在生成时嵌入 `docs/素材获取.csv` 的内容。

## SQLite 查询

打开 `decoded/逍遥服物品与文本.sqlite3`。三个视图 `items`、`drops` 和 `material_uses` 分别提供原始物品与 GU 对照、18,588 条掉落明细和 672,463 条生产强化用料。六只目标怪物的相关子集另存为 `selected_drops` 和 `selected_uses`。

`items.rarity_index` 为原服数值，`items.gu_rare` 为 GU 显示稀有度，未移植的行保留空值。`gu_drops` 单独收录 101 种素材的 183 条记录。每个任务的每种获取方式单独抽取。按任务及途径分组后应有 31 组，调整前后每组各为 100%。`weight` 为成品权重，`prior` 为调整前权重，`prior_origin` 指明来自原服还是旧整合包。`ref_name` 是稀有度参照物，`benchmark` 和 `ref_weight` 是该途径的权重样本。主素材可能换用更符合该途径的同稀有度样本。

```sql
SELECT fz_id, name, simple_name, gu_id, gu_name FROM items WHERE fz_id = 12826;
SELECT quest_id, route, name, rarity, weight, prior, prior_origin, ref_name, benchmark, ref_weight
FROM gu_drops WHERE fz_id = 12836 ORDER BY quest_id, route;
SELECT quest_id, route, SUM(prior), SUM(weight)
FROM gu_drops GROUP BY quest_id, route HAVING SUM(weight) != 100 OR SUM(prior) != 100;
SELECT category, point, table_id, fz_id, name, weight, quantity
FROM drops WHERE species = 150 AND slot = 7 ORDER BY table_id, fz_id;
SELECT "group", equipment_id, equipment_name, category, quantity_low, high_byte, level
FROM material_uses WHERE item_id = 12826;
```

原始来源清单保存在本机。请勿将启动器、完整导出、存档或私人路径上传到登记仓库。
