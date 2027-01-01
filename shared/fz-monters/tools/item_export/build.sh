#!/usr/bin/env bash
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd)
cd "$here"
inc=${WINE_INCLUDE:-"$HOME/.local/opt/wine-11.0-amd64-wow64/include/wine"}
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
clang --target=i686-w64-mingw32 -std=c17 -O2 -ffreestanding -Werror -Wall -Wextra \
    -idirafter "$inc/windows" -idirafter "$inc/msvcrt" -c export.c -o "$tmp/export.obj"
llvm-dlltool -m i386 -k -d kernel32.def -l "$tmp/k32.lib"
lld-link /machine:x86 /dll /noentry /export:mhf_mod_query_v2 /nodefaultlib /timestamp:0 \
    "/out:$tmp/export.dll" "$tmp/export.obj" "$tmp/k32.lib" "/implib:$tmp/export.lib"
install -m 644 "$tmp/export.dll" mods/fz.item-export/1.1.0/export.dll
