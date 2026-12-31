# 复编说明

在本目录执行构建。源码只接受 `sources.json` 中列出的 Newtype 输入，构建会生成 `frontier-five` 的单 WASM 模组。速爆斧和霸玉的原始压缩包不会被读取。

```sh
python3 -B build.py --packs /path/to/input --out /path/to/new-output
```

需要 LLVM 的 `clang`、`ld.lld`、`llvm-nm`、`llvm-objcopy`、`wasm-ld`，以及 Linux 下可用的 `7z` 或 `7zz`。输出目录必须不存在。`--check-only` 可跳过最终打包。

构建后的静态检查应确认以下范围。

- 8 个来源控制器，36 个内部请求，36 个唯一入口
- 3 个保留的工程风格
- 仅有武器类型 16 和 17 及其装备表
- 没有 `hagyoku`、`accel_axe`、`xr_ax` 或霸玉资源路径

本裁剪版没有为不存在的冲突增加兼容层。与其他模块的组合仍应使用 `MHGUXX-Mod-Compatibility` 的登记扫描复核。
