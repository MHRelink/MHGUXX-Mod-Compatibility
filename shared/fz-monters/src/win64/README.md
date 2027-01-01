# Relink 17 的 Windows x64 战斗控制器

在本机 Wine 11 下，原版 WASM 在启用后立即连续报告三次 `native stack overflow`，宿主随后停用两个战斗模块，快速进场也会被拒绝。已在独立的 Wine 测试环境中复现。Windows 原生版本复用同一份怪物行为、音效、特效和任务表，调用 Relink SDK 公开的原生 V2 怪物接口和帧事件。它不需要替换游戏程序、运行库或存档。

原生版本只用于支持这些接口的 Windows x64 宿主（包括 Wine）。请勿在同一份 `runtime_mods` 下并列安装同一模块的原生版与 WASM 版。构建入口与验证结果见工程根目录说明。
