# 公共代码 / Shared libraries

放置多个项目复用的授权代码、头文件或构建工具。用 [`team.py source --shared`](../docs/team.md#source) 登记。每个使用者在 `sources/<id>/source.json` 的 `uses` 数组列出库名。改动时 CI 列出所有直接使用者，请按影响范围复测。公共代码本身不占用运行模块 ID。

Register reusable code, headers or build helpers with [`team.py source --shared`](../docs/team.md#source). List each library under `uses` in the consuming module's `sources/<id>/source.json`. CI lists the direct consumers of a changed library for regression testing. A library does not claim a runtime ID.

- [FZ Monters](fz-monters/README.md) 供三种眠鸟、两种司银龙和凍王龍共用，包含构建工具、掉落配重、离线查询页模板与 Windows x64 适配器。
