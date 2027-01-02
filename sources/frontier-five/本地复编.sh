#!/usr/bin/env bash
# 打包入口。旧版两个位置参数仍为 2.0.0 输入 ZIP 和新输出目录。
set -euo pipefail
root="$(cd -- "$(dirname -- "$0")" && pwd -P)"
cd "$root"
gu="$(cd ../.. && pwd -P)"
fz="${FZ_ROOT:-$gu/FZ Monters}"
for sdk in "$gu/compat-build-20261231/sdk" "$fz/.work/toa/sdk"; do
    if [[ -x "$sdk/usr/lib/llvm-21/bin/clang" ]]; then
        export PATH="$sdk/usr/lib/llvm-21/bin:$sdk/usr/bin:$PATH"
        break
    fi
done
if [[ -x "$fz/.work/toa-tracks/official/bin/cargo" ]]; then
    export PATH="$fz/.work/toa-tracks/official/bin:$PATH"
fi
if [[ -d "$fz/.work/toa/cargo" ]]; then
    export CARGO_HOME="${CARGO_HOME:-$fz/.work/toa/cargo}"
fi
if [[ -f "$gu/mods/frontier-five/mod.json" ]]; then
    export CARGO_TARGET_DIR="${CARGO_TARGET_DIR:-${XDG_CACHE_HOME:-$HOME/.cache}/frontier-five/target}"
else
    export CARGO_TARGET_DIR="${CARGO_TARGET_DIR:-$root/../.work/haldo/target}"
fi
export PYTHONDONTWRITEBYTECODE=1
exec python3 -B 整合发布.py "$@"
