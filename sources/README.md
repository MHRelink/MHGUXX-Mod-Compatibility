# 源码目录 / Source catalog

在 [团队指南](../docs/team.md#source) 中选择上传授权源码或只登记外部入口。每个运行模块只有一处开发源码。`python tools/team.py list` 显示全部入口，`python tools/team.py list ID` 同时显示构建说明、登记和预留。

Choose an [authorized import or external pointer](../docs/team.md#source). Keep one working source for each runtime ID. Use `python tools/team.py list` for all locations or `python tools/team.py list ID` for the build guide, registration and plan.

## Monster-Ports

以下项目由 [Monster-Ports](https://github.com/MHRelink/MHGUXX-Monster-Ports) 维护。源码修改请向原仓库提 PR。链接跟随开发主线，交付版本见[正式登记](../REPORT.md)。[双端构建说明](https://github.com/MHRelink/MHGUXX-Monster-Ports/blob/main/BUILD.md)列出了所需本地输入及已知限制。

These links follow the development branch. Send code changes to the upstream repository. See the [release inventory](../REPORT.md) for shipped versions and the [build guide](https://github.com/MHRelink/MHGUXX-Monster-Ports/blob/main/BUILD.md) for required local inputs and limitations.

| 模块 / Module | 源码 / Source |
|---|---|
| [anjanath-lab](anjanath-lab/source.json) | [蛮颚龙 / Anjanath](https://github.com/MHRelink/MHGUXX-Monster-Ports/tree/main/ports/anjanath-lab) |
| [azure-rathalos](azure-rathalos/source.json) | [苍火龙 / Azure Rathalos](https://github.com/MHRelink/MHGUXX-Monster-Ports/tree/main/ports/azure-rathalos) |
| [molten-tigrex](molten-tigrex/source.json) | [大轰龙 / Molten Tigrex](https://github.com/MHRelink/MHGUXX-Monster-Ports/tree/main/ports/molten-tigrex) |
| [pink-rathian](pink-rathian/source.json) | [樱火龙 / Pink Rathian](https://github.com/MHRelink/MHGUXX-Monster-Ports/tree/main/ports/pink-rathian) |
| [stygian-zinogre](stygian-zinogre/source.json) | [狱狼龙 / Stygian Zinogre](https://github.com/MHRelink/MHGUXX-Monster-Ports/tree/main/ports/stygian-zinogre) |
| [sunbreak-lunagaron](sunbreak-lunagaron/source.json) | [冰狼龙 / Lunagaron](https://github.com/MHRelink/MHGUXX-Monster-Ports/tree/main/ports/sunbreak-lunagaron) |
| [hunt-collections](hunt-collections/source.json) | [怪猎任务合集 / Hunt Collections](https://github.com/MHRelink/MHGUXX-Monster-Ports/tree/main/menu) |
| [hypnoc-forest](hypnoc-forest/source.json) | [眠鸟三种 / Hypnocatrice trio](https://github.com/MHRelink/MHGUXX-Monster-Ports/tree/main/ports/hypnoc-forest) |
| [mhfz-em140](mhfz-em140/source.json) | [司银龙与辿异种 / Harudomerugu and Zenith](https://github.com/MHRelink/MHGUXX-Monster-Ports/tree/main/ports/mhfz-em140) |

眠鸟三种与司银龙两种形态各自共用一个运行模块。此处按运行模块关联源码，物种与任务仍分别预留。

Each group of forms uses one runtime module. Sources follow that module, while species and quests retain their own reservations.
