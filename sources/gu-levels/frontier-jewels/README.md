# 边境珠子资料导入

这个目录只提供本地数据工具。用 Python 3.10+ 标准库读取已展开的 DAT 0x59 和 PAC 0x0A，生成可筛选的离线资料和待移植表。原始客户端、展开文件、简体对照、查询页和生成结果都保留在公开仓库之外。工具不启动游戏，也不修改 WAT、物品登记或安装包。

| 命令参数 | 未来归属 | 技能编号来源 | 本次本地样本的物品数 |
|---|---|---|---:|
| `hunter` | 猎人装饰珠 | 猎人技能树 | 2,772 |
| `cuff` | 猎人纽扣扩展槽 | 猎人技能树及单独的辿异效果 | 3,323 |
| `palico` | 随从猫扩展槽 | 随从猫技能表 | 456 |

这些数值统计原服物品编号。共用参数、回收品、预留说明和无技能记录均有标记，不能据此判断原服能否取得或装备。两个扩展槽只记录后续归属，未实现装备逻辑。制作素材、数量和费用留待自定义，点数制与等级制仍只维护允许免素材的独立版。

## 从仓库根目录运行

`--plain` 指向含 `mhfdat.bin` 和 `mhfpac.bin` 的本地明文目录。可选 `--names` 接受原名到简体显示名的 UTF-8 JSON 对象。没有对照的名称照抄原文。使用新输出路径，避免覆盖已有资料或手工规划。

```sh
python3 -B sources/gu-levels/frontier-jewels/test_catalog.py
python3 -B sources/gu-levels/frontier-jewels/catalog.py build --plain ../local/plain --out ../local/catalog
python3 -B sources/gu-levels/frontier-jewels/catalog.py verify --plain ../local/plain --library ../local/catalog
python3 -B sources/gu-levels/frontier-jewels/catalog.py plan --library ../local/catalog --out ../local/plans
```

Windows 可用 `py -3 -B`。如果构建时传入简体对照，复核时也需提供同一份文件。`verify` 先核对文件清单和 SHA-256，再在临时目录完整重建并逐文件比较。外部手工计划不属于这份只读资料库。

打开生成目录的 `珠子查询.html`。搜索物品编号、原名、简体名、技能树或发动技能，用空格组合关键词，输入 `@参数号` 找到共用该参数的物品。详情中的发动点数将同一效果的重复项按离零最近的阈值合并显示，完整八组原始值保存在 `skills.json`。

`plan` 单独创建三张可编辑的待移植表，保留前六列原服信息，后八列供人工填写。需要抽取候选时，用 `pick --library 资料目录 --target 类别 --out 新文件.json 物品编号 ...`。命令按原服物品编号保留输入顺序，拒绝重复编号、跨类选择和错误技能表。输出的 GU 编号、孔数、效果、配方和费用均为 `null`。它不会读取手工表、分配编号或发布内容。

## 读取规则

- 主表为 `hunter.json`、`cuff.json`、`palico.json`，以 `item_id` 为键。另有 UTF-8 BOM 分类 CSV、`全珠子.csv` 和 `技能点数.csv`。所有原始偏移均以对应本地明文文件起点为零。名称按 CP932 解码。
- DAT 头 `0x10` 所指计数表的第 4、5 项（从 0 起）分别限定物品和装饰参数范围。物品表头项 `0xFC`，行长 36。行内 `+22` 是装饰参数号，0 表示未关联，`+28` 是子类。类别从物品本身确定，同名或同参数号不合并。子类 1、2、8、9、11 归猎人纽扣，3、4 归随从猫。子类 0 需排除占位和硬币。
- DAT 头 `0xF8` 指向 20 字节装饰参数行。`+0` 为原孔数，`+8` 起为四组无符号技能编号和有符号点数，`+18` 单独引用辿异效果。孔数 0 保持原值。部分物品的名称和实际参数不符，详见 `shared_with` 与 `notes`。未确定用途的标志和数值按原字段保存。
- PAC 头 `0xA20`、`0xD3C`、`0xFB4`、`0xA1C` 分别索引猎人树、随从猫技能、辿异效果和猎人发动名。DAT 头 `0xEC` 指向 34 字节的猎人发动阈值行。随从猫技能不套用猎人阈值。
- `audit/` 记录全部装饰参数槽、共用和无引用参数、天廊石与印、占位及无参数的相关物品。天廊印的特殊字段只按原值保存，不解释为猎人技能。
- `reference/` 单独保存原服四张表的配方行、所引素材和可由物品说明与防具记录交叉核实的精炼来源。数量字节、标志、重复行和空素材位按原样留存。缺行不能推导免素材、可生产性或完整获取方式。工具不会把这些字段写入 GU 配方。

## English

Local-only preparation for future hunter decorations, hunter cuff slots and Palico extension slots. Use the four commands above with your own plaintext resources. Keep all input and generated files outside this public repository. No runtime changes, item allocation or installation are performed.
