# free-transmog 2.1 · Relink

[逻辑入口 / Gameplay source](01_plugins/free_transmog/src/lib.rs) · [运行入口 / Runtime adapter](01_plugins/_shared/runtime_batch/runtime.c) · [双端构建 / Windows and Android build](RUNTIME.md)

先用本地 GU 数据图鉴执行 `python 01_plugins/free_transmog/tools/build_catalog.py --atlas <atlas.sqlite>`，生成未随库提供的 `src/catalog_data.rs`。84 个可选模型留在本机。衣橱为独立的可选项目。

Generate the excluded `src/catalog_data.rs` using `python 01_plugins/free_transmog/tools/build_catalog.py --atlas <atlas.sqlite>` with your local GU Atlas. Keep the 84 optional models local. Hunter Wardrobe is an independent optional integration.

本目录对应当前交付的运行模块。使用随附构建脚本前先准备 [外部依赖及专用暂存目录](RUNTIME.md)。本次仅同步源码，未发布安装包，也未重新验证游戏内行为。

This directory tracks the shipped runtime module. Prepare the [required inputs and isolated build directory](RUNTIME.md) before building. This source update publishes no package and adds no new in-game verification.
