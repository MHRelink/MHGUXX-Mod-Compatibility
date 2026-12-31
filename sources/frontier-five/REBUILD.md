# 本地复编 / Local build

在仓库外复制本目录，保留目录结构。使用 Python 3.10+，LLVM 的 clang、ld.lld、llvm-nm、llvm-objcopy、wasm-ld，以及 Linux 的 7z 或 7zz。Windows 可用系统 tar 和 `--llvm-bin` 指定的 LLVM 工具目录。保持 Python 断言开启。

1. 在副本的 `assets/` 放入原 2.0.0 复编工程的 `w02.arc`、`w02-private.arc`、`w03.arc`、`w12.arc`。摘要见 [tools/retained.py](tools/retained.py)。
2. 在独立的 `packs/` 放入 [tools/inputs.py](tools/inputs.py) 指定的 Newtype 7z 原包。构建会核对整包和 [21 个输入](sources.json) 的长度、摘要。仅有相同文件名的旧控制器不能替代。无需爆速斧或霸玉包。
3. 在源码副本下执行以下命令。用实际目录替换相对路径。输出目录必须不存在。仅编译可加 `--check-only`。Windows 和 Android 使用同一个 WASM，需支持 RUG1 与独立动作库的 Relink GU 1.4.0 宿主。

```sh
python3 -B build.py --packs ../packs --out ../build
python3 -B tests/check_assets.py ../build
python3 -B tests/check_sources.py ../build --packs ../packs
node tests/check_runtime.js ../build
python3 -B tests/check_registry.py ../build ../MHGUXX-Mod-Compatibility
```

独立检查可在仓库内的本目录运行。第一行只需指定的 W12 输入及相邻的曙光笛登记。第二行需要 Unicorn 2 和 LLVM。运行时测试需要 Node.js。

```sh
python3 -B tests/check_horn.py ../../../../inputs/w12.arc
python3 -B tests/check_hit.py
python3 -B tests/test_media.py
```

Copy this folder outside the checkout. Supply the four original archives under `assets/` and the pinned Newtype pack under `../packs/`. The build checks all input digests and requires a new output directory. Use the same WASM on Windows and Android hosts supporting Relink GU 1.4.0, RUG1 and private motion banks. Keep assets, binaries and test logs outside the public source tree.
