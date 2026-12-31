# 边境极之型裁剪源码 / Frontier retained sources

本开发版与正式的 19 风格版共用 `frontier-five` 运行 ID 和 2.0.0 基础版本。两者只能选一套。正式交付记录仍在 [mods/frontier-five](../../mods/frontier-five/)。本目录的 [footprint.json](footprint.json) 和 [hooks.csv](hooks.csv) 只描述裁剪源码。

- 保留 Newtype 风格 10–17，以及极之型大锤 51002、长枪 51003 和狩猎笛 51212。保留 W16、W17 的四件装备。移除爆速斧与霸玉风格。
- 大锤和笛分别使用独立的 `player/mot/fz19_hammer` 与 `player/mot/fz19_horn`。W12 增量不写曙光笛使用的公共动作、判定大小和声音请求三项。共享 ARC 容器仍需核对。
- 沿用原有加载顺序和旧模块互斥设置。旧档中被移除风格与装备的迁移未经验证。测试请用隔离存档。回退时整体换回原包和对应备份。

构建与验证见 [REBUILD.md](REBUILD.md) 和 [验证记录](验证记录.md)。原代码与文档遵循 [MIT](docs/LICENSE)，Relink SDK 保留[木兰宽松许可证 2.0](tools/relink/LICENSE)。需自行提供获授权的本地构建输入，仓库不含游戏资源。

This 11-style development variant shares the runtime ID with the registered 19-style release. Install only one. Its private W12 motion bank avoids the three known Sunbreak Horn writes. Both weapons still share an archive. The release registration and historical evidence remain unchanged. Use isolated saves and restore the previous package and backup together to roll back.
